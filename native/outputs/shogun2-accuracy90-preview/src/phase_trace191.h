#pragma once
#include "phase_gate191.h"
#include <windows.h>
#include <bcrypt.h>
#include <atomic>
#include <cstddef>
#include <cstring>
#include <string>

// Private Testing only. The producer writes to anonymous paging storage.
// An explicitly run local reader may preserve a copy. No background collector,
// command payload, user ID, cursor position, text or pointer leaves the game.
// Separate, non-wrapping reservations keep silent queue misses observable.
namespace phase191 {
namespace diagnostic {
constexpr U32 magic=0x54393150u; // P19T
constexpr U32 inputs=32768, stages=98304;
enum Type: U32 {
    Raw=1, Window, Poll, Begin, Reader, Fault, Append, Backpressure, Packet,
    Record, Accepted, Travel, Intent, Integrated, EntryRejected, End, Focus,
    Unpacked, ReaderEnd, PoseQueue, Attempt, Refused, Queue, RtsQueue,
    Controller, MotionContext, KeySample
};
enum Button: U32 {
    Forward=1,Back,Left,Right,Sprint,Secondary,Primary,Enter,Leave,Halt,Escape,
    Modifier,Alternate,TurnLeft,TurnRight,Pause
};
using Data=std::array<U32,10>;
struct Header {
    U32 signature,schema,header_bytes,event_bytes,inputs_max,stages_max,decision,pid;
    U64 frequency,opened;
    volatile LONG input_count,stage_count,overruns,faults;
    char engine[64],adapter[64];
    U32 reserved[16];
};
struct Event {
    volatile LONG sequence;
    U32 type,epoch,tick,seat,cohort,build,thread;
    U64 qpc;
    Data data;
    Digest digest;
};
struct Store {
    Header header;
    Event ledger[inputs],log[stages];
};
static_assert(sizeof(Header)==256 && sizeof(Event)==112 &&
              offsetof(Header,engine)==64 && offsetof(Event,data)==40 &&
              sizeof(Store)==256+112*(inputs+stages),"diagnostic ABI");
inline U64 timestamp() noexcept {
    LARGE_INTEGER counter{};
    return QueryPerformanceCounter(&counter) ? U64(counter.QuadPart) : 0;
}
inline bool hex(const std::string& value) noexcept {
    if (value.size()!=64) return false;
    for (char c:value) if (!(c>='0'&&c<='9') && !(c>='a'&&c<='f')) return false;
    return true;
}
struct Scope {
    U32 epoch{},tick{},seat{},cohort{},build{};
    explicit operator bool() const {return epoch && seat<2 && cohort && build;}
    bool same(const Scope& b) const {
        return epoch==b.epoch && seat==b.seat && cohort==b.cohort && build==b.build;
    }
};
inline U32 binding(WPARAM key) noexcept {
    switch(key) {
        case 'W':return Forward;case 'S':return Back;
        case 'A':return Left;case 'D':return Right;
        case VK_LSHIFT:case VK_RSHIFT:case VK_SHIFT:return Sprint;
        case VK_CONTROL:case VK_LCONTROL:case VK_RCONTROL:return Modifier;
        case VK_MENU:case VK_LMENU:case VK_RMENU:return Alternate;
        case VK_F9:return Enter;case VK_F10:return Leave;
        case VK_BACK:return Halt;case VK_ESCAPE:return Escape;
        case VK_SPACE:case VK_PAUSE:return Pause;
        default:return 0;
    }
}
class Recorder {
    std::atomic<Store*> store_{};
    // The named section needs a live handle as well as a mapped view.
    HANDLE mapping_{};
    BCRYPT_ALG_HANDLE provider_{};
    SRWLOCK location_=SRWLOCK_INIT;
    Scope current_{};
    DWORD heartbeat_{};
    // Only the adapter worker writes the last poll. Only the native batch
    // reader publishes scope. The window, unpack and movement callbacks
    // take short read-only snapshots. No lock spans a game call.
    Scope previous_{};
    Data levels_{};
    bool focus_{};
    bool hash(const unsigned char* bytes,U32 count,Digest& digest) const noexcept {
        BCRYPT_HASH_HANDLE h{};
        unsigned char object[1024]{};
        if(!provider_ || !bytes || !count || count>6141 ||
           BCryptCreateHash(provider_,&h,object,sizeof object,nullptr,0,0)<0) return false;
        const bool ok=BCryptHashData(h,const_cast<unsigned char*>(bytes),count,0)>=0 &&
                      BCryptFinishHash(h,digest.data(),ULONG(digest.size()),0)>=0;
        BCryptDestroyHash(h);
        return ok;
    }
    void publish(const Scope& scope,Type type,const Data& data,U64 qpc,
                 const unsigned char* bytes=nullptr,U32 count=0) noexcept {
        auto* memory=store_.load();
        if (!memory || !scope) return;
        auto& h=memory->header;
        const bool independent=type==Raw || type==Window || type==Controller || type==KeySample;
        const auto ticket=InterlockedIncrement(independent?&h.input_count:&h.stage_count);
        if(ticket<=0 || U32(ticket)>(independent?inputs:stages)){
            InterlockedIncrement(&h.overruns);
            return;
        }
        auto& event=(independent?memory->ledger:memory->log)[ticket-1];
        event.type=type;
        event.epoch=scope.epoch;event.tick=scope.tick;event.seat=scope.seat;
        event.cohort=scope.cohort;event.build=scope.build;
        event.thread=GetCurrentThreadId();event.qpc=qpc;event.data=data;
        if(!qpc || type==Fault || ((bytes || count) && !hash(bytes,count,event.digest)))
            InterlockedIncrement(&h.faults);
        // A reader treats any ticket without this final publication as a gap.
        InterlockedExchange(&event.sequence,ticket);
    }
public:
    bool on() const noexcept {return store_.load()!=nullptr;}
    Gate open(Request opt,const std::string& engine,const std::string& adapter) noexcept {
        const auto decision=installed_gate(opt);
        if (decision==Gate::Original || on() || !hex(engine) || !hex(adapter)) return decision;
        LARGE_INTEGER frequency{};
        const auto start=timestamp();
        if (!start || !QueryPerformanceFrequency(&frequency) || frequency.QuadPart<=0) return decision;
        wchar_t name[96]{};
        swprintf_s(name,L"Local\\Shogun2Testing191-%lu",GetCurrentProcessId());
        HANDLE h=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,
                                    0,sizeof(Store),name);
        if(!h) return decision;
        auto* memory=GetLastError()==ERROR_ALREADY_EXISTS?nullptr:
            static_cast<Store*>(MapViewOfFile(h,FILE_MAP_WRITE,0,0,sizeof(Store)));
        if(!memory){CloseHandle(h);return decision;}
        if(BCryptOpenAlgorithmProvider(&provider_,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0){
            UnmapViewOfFile(memory);
            CloseHandle(h);
            return decision;
        }
        // The process owns this one bounded view and provider for its lifetime.
        // No unmap races with a late hook, even during a battle transition.
        auto& header=memory->header;
        header.schema=version;header.header_bytes=sizeof(Header);header.event_bytes=sizeof(Event);
        header.inputs_max=inputs;header.stages_max=stages;header.decision=U32(decision);
        header.pid=GetCurrentProcessId();header.frequency=U64(frequency.QuadPart);header.opened=start;
        std::memcpy(header.engine,engine.data(),64);std::memcpy(header.adapter,adapter.data(),64);
        MemoryBarrier();
        header.signature=magic;
        mapping_=h;
        store_.store(memory);
        return decision;
    }
    Gate configure(const std::string& engine,const std::string& adapter) noexcept {
#ifdef S2UP_TESTING191
        wchar_t choice[16]{};
        const DWORD n=GetEnvironmentVariableW(L"S2UP_PHASE191",choice,16);
        if(n && n<16) return open(request(choice),engine,adapter);
#else
        (void)engine;(void)adapter;
#endif
        return Gate::Original;
    }
    Scope sample() noexcept {
        if(!on())return {};
        AcquireSRWLockShared(&location_);
        auto scope=current_;
        const auto when=heartbeat_;
        ReleaseSRWLockShared(&location_);
        return scope && GetTickCount()-when<=750?scope:Scope{};
    }
    void announce(Scope next) noexcept {
        if(!on())return;
        const auto now=GetTickCount();
        AcquireSRWLockExclusive(&location_);
        const auto prior=current_;
        const bool change=!prior.same(next) || next.tick<prior.tick || now-heartbeat_>750;
        current_=next;heartbeat_=now;
        ReleaseSRWLockExclusive(&location_);
        if(change){
            if(prior)publish(prior,End,{},timestamp());
            if(next)publish(next,Begin,{},timestamp());
        }
    }
    void end() noexcept {announce({});}
    void mark(Type type,const Data& data={},U64 qpc=0) noexcept {
        if(!on())return;
        const auto when=qpc?qpc:timestamp();
        publish(sample(),type,data,when);
    }
    void packet(Type type,const Data& data,const unsigned char* bytes,U32 n) noexcept {
        if(!on())return;
        const auto when=timestamp();
        publish(sample(),type,data,when,bytes,n);
    }
    void poll(bool focus,const Data& data) noexcept {
        const auto scope=sample();
        if(!scope){previous_={};return;}
        const bool changed=!scope.same(previous_) || scope.tick<previous_.tick;
        if(changed || focus!=focus_)publish(scope,Focus,{U32(focus)},timestamp());
        if(focus && (changed || !focus_ || data!=levels_))publish(scope,Poll,data,timestamp());
        focus_=focus;levels_=data;previous_=scope;
    }
    // The native keyboard supplies levels after polling. Keep a separate
    // channel even if the same transition also arrived via WM_INPUT.
    void keyboard(const unsigned char* keys,U64 before) noexcept {
        const auto scope=sample();
        if(!scope || !keys || !before)return;
        static thread_local Scope prior{};
        static thread_local U32 last{};
        // Same order as binding for WASD, then Shift, F9, F10 and Backspace.
        constexpr unsigned scans[]{0x11,0x1f,0x1e,0x20,0x2a,0x36,0x43,0x44,0x0e};
        U32 mask=0;
        for(unsigned i=0;i<9;++i)if(keys[scans[i]]&0x80)mask|=1u<<i;
        if(!prior.same(scope) || last!=mask){
            const auto after=timestamp();
            publish(scope,KeySample,{mask,U32(after),U32(after>>32)},before);
        }
        prior=scope;
        last=mask;
    }
    template<class Frame>
    void pad(const Frame& frame,U32 context,U64 before) noexcept {
        const auto scope=sample();
        if(!scope || !before)return;
        U32 x{},y{},lt{},rt{};
        std::memcpy(&x,&frame.left_stick.x,4);std::memcpy(&y,&frame.left_stick.y,4);
        std::memcpy(&lt,&frame.left_trigger,4);std::memcpy(&rt,&frame.right_trigger,4);
        publish(scope,Controller,{context,U32(frame.sequence),U32(frame.sequence>>32),
            U32(frame.buttons),x,y,lt,rt,U32(frame.sample_us),U32(frame.sample_us>>32)},before);
    }
    void input(HWND window,UINT msg,WPARAM w,LPARAM l,U64 when) noexcept {
        const auto scope=sample();
        if(!scope || !window || GetForegroundWindow()!=window)return;
        const auto edge=[&](Type type,U32 button,bool down,U32 repeat=0u){
            if(button)publish(scope,type,{button,U32(down),repeat},when);
        };
        switch(msg){
            case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:case WM_LBUTTONUP:
                edge(Window,Primary,msg!=WM_LBUTTONUP);break;
            case WM_RBUTTONDOWN:case WM_RBUTTONDBLCLK:case WM_RBUTTONUP:
                edge(Window,Secondary,msg!=WM_RBUTTONUP);break;
            case WM_KEYUP:case WM_SYSKEYUP:case WM_KEYDOWN:case WM_SYSKEYDOWN:
                edge(Window,binding(w),msg==WM_KEYDOWN||msg==WM_SYSKEYDOWN,
                     U32((U32(l)>>30)&1));break;
            case WM_INPUT: {
                if(GET_RAWINPUT_CODE_WPARAM(w)!=RIM_INPUT)break;
                // Read an existing foreground delivery only. Registering a
                // device here would override the game's routing and is forbidden.
                RAWINPUT raw{};UINT size=sizeof raw;
                const UINT got=GetRawInputData(reinterpret_cast<HRAWINPUT>(l),RID_INPUT,&raw,&size,sizeof(RAWINPUTHEADER));
                if(got==UINT(-1) || got<sizeof(RAWINPUTHEADER)){
                    publish(scope,Fault,{1},when);break;
                }
                if(raw.header.dwType==RIM_TYPEKEYBOARD && got>=sizeof(RAWINPUTHEADER)+sizeof(RAWKEYBOARD)){
                    edge(Raw,binding(raw.data.keyboard.VKey),!(raw.data.keyboard.Flags&RI_KEY_BREAK));
                }else if(raw.header.dwType==RIM_TYPEMOUSE && got>=sizeof(RAWINPUTHEADER)+sizeof(RAWMOUSE)){
                    const auto flags=raw.data.mouse.usButtonFlags;
                    if(flags&RI_MOUSE_LEFT_BUTTON_DOWN)edge(Raw,Primary,true);
                    if(flags&RI_MOUSE_LEFT_BUTTON_UP)edge(Raw,Primary,false);
                    if(flags&RI_MOUSE_RIGHT_BUTTON_DOWN)edge(Raw,Secondary,true);
                    if(flags&RI_MOUSE_RIGHT_BUTTON_UP)edge(Raw,Secondary,false);
                }
                break;
            }
            default:break;
        }
    }
};
static Recorder recorder;
} // namespace diagnostic
} // namespace phase191
