#pragma once
#include "coop_trace_ring.h"
#include <array>
#include <cmath>
#include <sstream>
#include <string>

namespace coop_trace {

struct Milestones {
    unsigned bits{};
    unsigned actor{}, lease{}, mode{}, shot_count{}, prior_actions{};
    unsigned last_acquisition_error{}, last_order_error{}, last_shot_error{};
    unsigned orders{}, queued{}, blocked{}, draws{}, reloads{};
    bool had_gameplay{};
    uint64_t played_witness{};
    float x{}, z{}, distance{};
    bool had_input{}, had_position{}, was_moving{};

    enum Flag : unsigned {
        Possessed=1u<<0, Moved=1u<<1, Aim=1u<<2, Ready=1u<<3, Fire=1u<<4,
        PersonalShot=1u<<5, NativeShot=1u<<6, Melee=1u<<7, Qte=1u<<8,
        Verdict=1u<<9, NativeEnd=1u<<10, Released=1u<<11, Interrupted=1u<<12,
        Order=1u<<13, ShotQueued=1u<<14, ShotBlocked=1u<<15, Draw=1u<<16, Reload=1u<<17,
        Follow=1u<<18, Sprint=1u<<19, Cheer=1u<<20, Charge=1u<<21
    };

    void observe(const Event& event) {
        const auto& v=event.value;
        if(event.kind==Input) {
            const bool controlled=v[0]==2;
            if(controlled) {
                bits|=Possessed;
                actor=v[1];
                if(lease!=v[7]) { had_position=false; played_witness=0; }
                lease=v[7];
                if(v[6]&1) bits|=Aim;
                if(v[6]&4) bits|=Ready;
                if((v[6]&3)==3 && !(prior_actions&2)) bits|=Fire;
                if(had_input && v[10]>shot_count) bits|=PersonalShot;
            } else if(mode==2) bits|=Released;
            mode=v[0]; shot_count=v[10]; had_input=true; prior_actions=v[6];
            if(v[5]) last_acquisition_error=v[5];
            if(v[8]) last_order_error=v[8];
            if(v[9]) last_shot_error=v[9];
        } else if(event.kind==Gameplay) {
            if(had_gameplay && v[11]==2) {
                if(v[2]>orders) bits|=Order;
                if(v[4]>queued) bits|=ShotQueued;
                if(v[5]>blocked) bits|=ShotBlocked;
                if(v[6]>draws) bits|=Draw;
                if(v[7]>reloads) bits|=Reload;
            }
            if(v[8]) bits|=Follow;
            if(v[9]&1) bits|=Sprint;
            if(v[9]&2) bits|=Cheer;
            if(v[9]&4) bits|=Charge;
            orders=v[2]; queued=v[4]; blocked=v[5]; draws=v[6]; reloads=v[7];
            had_gameplay=true;
        } else if(event.kind==Position && v[0] && v[0]==actor && v[1]==lease) {
            float next_x{},next_z{};
            std::memcpy(&next_x,v+3,sizeof next_x);
            std::memcpy(&next_z,v+4,sizeof next_z);
            if(!std::isfinite(next_x)||!std::isfinite(next_z)) return;
            const bool moving=(v[2]&8)!=0;
            if(moving && was_moving && had_position) {
                const float step=std::hypot(next_x-x,next_z-z);
                if(step<100) distance+=step;
            }
            x=next_x; z=next_z; had_position=true; was_moving=moving;
            if(distance>=.1f) bits|=Moved;
        } else if(event.kind==Shot && actor && actor==v[1] && !v[4]) {
            bits|=NativeShot;
        } else if(event.kind==Witness && actor && (actor==v[1] || actor==v[2])) {
            bits|=Melee;
            const uint64_t generation=uint64_t(v[6])|(uint64_t(v[7])<<32);
            if(v[0]==2) played_witness=generation;
            if(v[0]==4 && generation && generation==played_witness) bits|=NativeEnd;
        } else if(event.kind==Prompt && v[0]) {
            if(!v[1] && v[2]) bits|=Qte;
            if(v[1]>=1 && v[1]<=5) bits|=Verdict;
            if(v[1]==6) bits|=Interrupted;
        }
    }
};

struct Tape {
    static constexpr unsigned Prefix=96, Recent=416;
    struct Entry { unsigned channel{}; Event event{}; };
    std::array<Entry,Prefix+Recent> entries{};
    uint64_t count{};
    unsigned overwritten{}, contention{}, tick{}, battle{}, network{};
    uint64_t started{}, last_event{};
    Milestones milestones{};
    Event agreement{};
    unsigned agreement_samples{},shared_samples{};
    void emit_agreement(std::ostream& out)const{
        if(!agreement_samples){out<<"null";return;}
        const auto& v=agreement.value;
        out<<"{\"tick\":"<<agreement.tick<<",\"observations\":"<<agreement_samples
           <<",\"paired_observations\":"<<shared_samples
           <<",\"active_slots\":"<<v[0]<<",\"offers\":"<<v[1]<<",\"acknowledged\":"<<v[2]
           <<",\"build\":"<<v[3]<<",\"cohort\":"<<v[4]<<",\"possessing\":"<<v[5]
           <<",\"received\":"<<v[6]<<",\"admitted\":"<<v[7]<<",\"unattributed\":"<<v[8]
           <<",\"malformed\":"<<v[9]<<",\"incompatible\":"<<v[10]<<",\"input_digest\":"<<v[11]<<"}";
    }

    void add(unsigned channel,const Event& event,uint64_t now) {
        if(event.network!=network && event.kind!=Prompt) return;
        const auto slot=count<Prefix ? unsigned(count) : Prefix+unsigned((count-Prefix)%Recent);
        entries[slot]={channel,event};
        ++count; last_event=now;
        if(channel==0 && event.tick>tick) tick=event.tick;
        if(!channel && event.kind==Agreement){
            agreement=event;++agreement_samples;
            const auto& v=event.value;
            if(v[0] && (v[0]&(v[0]-1)) && v[0]==v[1] && v[0]==v[2] && v[4])++shared_samples;
        }
        milestones.observe(event);
    }

    void emit_events(std::ostream& out) const {
        const uint64_t head=count<Prefix ? count : Prefix;
        const uint64_t tail=count>Prefix+Recent ? count-Recent : head;
        auto emit=[&](const Entry& entry) {
            const auto& e=entry.event;
            out<<"["<<entry.channel<<","<<e.sequence<<","<<e.tick<<","<<e.kind<<","<<e.network;
            for(auto value:e.value) out<<","<<value;
            out<<"]";
        };
        out<<"[";
        for(uint64_t i=0;i<head;++i) { if(i) out<<","; emit(entries[unsigned(i)]); }
        for(uint64_t i=tail;i<count;++i) { if(i) out<<","; emit(entries[Prefix+unsigned((i-Prefix)%Recent)]); }
        out<<"]";
    }
};

struct Phase {
    unsigned battle{}, network{};
    bool active{};
};

class Handoff {
    struct Source {
        HANDLE handle{};
        Channel* channel{};
        LONG cursor{}, drops{};

        bool connect() {
            if(channel) return true;
            wchar_t name[96]{};
            swprintf_s(name,L"Local\\Shogun2CoopTrace1-%lu-Melee",GetCurrentProcessId());
            handle=OpenFileMappingW(FILE_MAP_READ|FILE_MAP_WRITE,FALSE,name);
            if(!handle) return false;
            channel=static_cast<Channel*>(MapViewOfFile(handle,FILE_MAP_READ|FILE_MAP_WRITE,0,0,sizeof(Channel)));
            if(channel && channel->magic==Magic && channel->pid==GetCurrentProcessId() &&
               channel->version==1 && channel->bytes==sizeof(Channel) &&
               channel->event_bytes==sizeof(Event) && channel->capacity==Capacity) return true;
            if(channel) UnmapViewOfFile(channel);
            CloseHandle(handle);
            channel=nullptr; handle=nullptr;
            return false;
        }

        void align() {
            if(channel) { cursor=channel->published; drops=channel->dropped; }
        }

        void begin() {
            if(channel) {
                align();
                const auto tick=GetTickCount();
                InterlockedExchange(&channel->heartbeat,LONG(tick ? tick : 1));
            }
        }

        void stop() { if(channel) InterlockedExchange(&channel->heartbeat,0); }

        void read(Tape& tape,unsigned index,uint64_t now) {
            if(!channel) return;
            const LONG latest=channel->published;
            if(latest<cursor) { align(); return; }
            if(latest-cursor>LONG(Capacity)) {
                tape.overwritten+=unsigned(latest-cursor-LONG(Capacity));
                cursor=latest-LONG(Capacity);
            }
            while(cursor<latest) {
                const LONG expected=cursor+1;
                const auto& slot=channel->events[unsigned(cursor)%Capacity];
                if(static_cast<const volatile LONG&>(slot.sequence)!=expected) break;
                MemoryBarrier();
                Event value{};
                std::memcpy(&value,&slot,sizeof value);
                MemoryBarrier();
                if(static_cast<const volatile LONG&>(slot.sequence)!=expected) break;
                tape.add(index,value,now);
                cursor=expected;
            }
            const LONG lost=channel->dropped;
            if(lost>drops) tape.contention+=unsigned(lost-drops);
            drops=lost;
        }

        void close() {
            stop();
            if(handle) { UnmapViewOfFile(channel); CloseHandle(handle); }
            channel=nullptr; handle=nullptr;
        }
    };

    struct SoloReference {
        DWORD marker{0x314f4c53};
        char adapter[65]{};
        char engine[65]{};
        unsigned milestone_bits{};
    };

    static constexpr DWORD SaveInterval=5000;
    HANDLE ready_event_{}, stop_event_{}, worker_{};
    volatile LONG phase_{};
    uintptr_t environment_{};
    unsigned next_battle_{}, network_{}, tick_{};
    Source channels_[2]{};
    Tape tape_{};
    SoloReference reference_{};
    bool have_reference_{};
    char engine_[65]{}, adapter_[65]{};
    std::wstring folder_;
    uint64_t next_save_{}, process_start_{};
    bool folder_initialized_{};
    unsigned prior_coop_bits_{};
    bool prior_coop_{};

    static bool is_directory(const std::wstring& path) {
        const auto attrs=GetFileAttributesW(path.c_str());
        return attrs!=INVALID_FILE_ATTRIBUTES && (attrs&FILE_ATTRIBUTE_DIRECTORY)!=0;
    }

    static std::wstring default_folder() {
        const std::wstring existing=L"D:\\Shogun2Deck\\diagnostics";
        std::wstring root;
        if(is_directory(existing)) root=existing;
        else {
            wchar_t path[32768]{};
            const auto size=GetEnvironmentVariableW(L"LOCALAPPDATA",path,DWORD(std::size(path)));
            if(!size || size>=std::size(path)) return {};
            root=path;
        }
        root+=L"\\Unit Possession Testing";
        if(!CreateDirectoryW(root.c_str(),nullptr) && !is_directory(root)) return {};
        return root;
    }

    static void copy_hash(char (&to)[65],const std::string& from) {
        if(from.size()==64 && from.find_first_not_of("0123456789abcdef")==std::string::npos)
            std::memcpy(to,from.data(),64);
    }

    static bool save_file(const std::wstring& file,const void* data,DWORD bytes) {
        const auto temp=file+L".pending";
        HANDLE h=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(h==INVALID_HANDLE_VALUE) return false;
        DWORD size{};
        const bool stored=WriteFile(h,data,bytes,&size,nullptr) && size==bytes && FlushFileBuffers(h);
        CloseHandle(h);
        if(stored && MoveFileExW(temp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) return true;
        DeleteFileW(temp.c_str());
        return false;
    }

    void load_reference() {
        const auto name=folder_+L"\\.solo-reference.bin";
        HANDLE h=CreateFileW(name.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(h==INVALID_HANDLE_VALUE) return;
        DWORD size{};
        SoloReference value{};
        if(ReadFile(h,&value,sizeof value,&size,nullptr) && size==sizeof value &&
           value.marker==reference_.marker && adapter_[0] && engine_[0] &&
           !std::memcmp(value.adapter,adapter_,sizeof adapter_) && !std::memcmp(value.engine,engine_,sizeof engine_)) {
            reference_=value;
            have_reference_=true;
        }
        CloseHandle(h);
    }

    static void emit_milestones(std::ostream& out,unsigned bits,unsigned tested=~0u) {
        const char* keys[]{"possessed","movement_observed","aim_input","aim_ready","fire_input","personal_projectile",
            "native_projectile_command","native_melee","qte_prompt","qte_verdict","played_witness_removed",
            "released_to_rts","qte_interrupted","unit_order_queued","personal_shot_queued","personal_shot_blocked",
            "bow_draw_started","reload_started","follow_me_active","sprint_input","cheer_animation","charge_locked"};
        out<<"{";
        bool first=true;
        for(unsigned i=0;i<std::size(keys);++i) {
            if(!(tested&(1u<<i))) continue;
            if(!first) out<<",";
            first=false;
            out<<"\""<<keys[i]<<"\":"<<((bits&(1u<<i))?"true":"false");
        }
        out<<"}";
    }

    void save(uint64_t now,const char* state) {
        if(folder_.empty() || !tape_.battle) return;
        if(!tape_.network) {
            if(!std::strcmp(state,"in_battle") || !(tape_.milestones.bits&Milestones::Possessed)) return;
            std::memcpy(reference_.adapter,adapter_,sizeof adapter_);
            std::memcpy(reference_.engine,engine_,sizeof engine_);
            reference_.milestone_bits=tape_.milestones.bits;
            have_reference_=true;
            save_file(folder_+L"\\.solo-reference.bin",&reference_,sizeof reference_);
            return;
        }
        std::ostringstream out;
        out<<"{\n\"format\":\"shogun2-testing-codex-handoff\",\"schema\":2,"
           <<"\n\"instructions\":\"Compare this handoff with the other player's. Align batch events by battle tick and ordinal. "
             "Align witnesses by both actor IDs and the native tick. Local generations are not cross-client IDs. "
             "False milestones may be unexercised. A native projectile command does not prove a personal shot.\","
           <<"\n\"engine_disk_sha256\":\""<<engine_<<"\",\"loaded_adapter_backing_sha256\":\""<<adapter_<<"\","
           <<"\n\"game_pid\":"<<GetCurrentProcessId()<<",\"game_start_filetime\":"<<process_start_<<",\"battle_index\":"<<tape_.battle<<",\"last_battle_tick\":"<<tape_.tick
           <<",\"capture_state\":\""<<state<<"\",\"elapsed_ms\":"<<now-tape_.started
           <<",\"ms_since_last_game_event\":"<<now-(tape_.last_event ? tape_.last_event : tape_.started)
           <<",\"observed_events\":"<<tape_.count<<",\"ring_overwrites\":"<<tape_.overwritten
           <<",\"ring_contention\":"<<tape_.contention<<","
           <<"\n\"last_errors\":{\"acquisition\":"<<tape_.milestones.last_acquisition_error
           <<",\"orders\":"<<tape_.milestones.last_order_error<<",\"shot\":"<<tape_.milestones.last_shot_error<<"},"
           <<"\n\"multiplayer_milestones\":";
        emit_milestones(out,tape_.milestones.bits);
        out<<",\"shared_commands\":";
        tape_.emit_agreement(out);
        out<<",\"solo_reference\":";
        if(have_reference_) emit_milestones(out,reference_.milestone_bits); else out<<"null";
        out<<",\"multiplayer_seen_of_solo_milestones\":";
        if(have_reference_) emit_milestones(out,tape_.milestones.bits,reference_.milestone_bits); else out<<"null";
        out<<",\"previous_coop_battle\":";
        if(prior_coop_) emit_milestones(out,prior_coop_bits_); else out<<"null";
        out<<",\n\"event_schema\":{\"prefix\":[\"channel_0_adapter_1_melee\",\"local_sequence\",\"tick\",\"kind\",\"network\"],"
              "\"1_batch\":[\"ordinal\",\"sender_slot\",\"length\",\"digest\",\"actor\",\"held_at_copy\"],"
              "\"2_input\":[\"mode\",\"actor\",\"unit\",\"possession_posts\",\"camera_acquisitions\",\"acquisition_error\",\"actions\",\"lease\",\"order_error\",\"shot_error\",\"shots_spawned\",\"aim_pose\"],"
              "\"3_shot\":[\"phase\",\"actor\",\"unit\",\"projectile\",\"personal_ticket\",\"ammo\",\"shots_spawned\",\"shot_error\"],"
              "\"4_witness\":[\"phase\",\"actor1\",\"actor2\",\"unit1\",\"unit2\",\"outcome\",\"generation_lo\",\"generation_hi\",\"playing\",\"native_return\",\"battle_tick\"],"
              "\"5_prompt\":[\"serial\",\"result\",\"active\",\"phase\",\"player\",\"opponent\"],"
              "\"6_position\":[\"actor\",\"lease\",\"actions\",\"x_float_bits\",\"z_float_bits\"],"
              "\"7_gameplay\":[\"actor\",\"lease\",\"orders_sent\",\"last_order\",\"shots_queued\",\"shots_blocked\",\"draws_started\",\"reloads_started\",\"follow\",\"sprint_1_cheer_2_charge_4\",\"weapon_phase\",\"mode\"],"
              "\"8_movement_order\":[\"actor\",\"lease\",\"input_mask\",\"result_0_queued_1_invalid_ground_2_queue_rejected\",\"task_present\",\"orders_sent_before_attempt\"],"
              "\"9_agreement\":[\"active_slots\",\"offers\",\"acknowledged\",\"build\",\"cohort\",\"possessing\",\"received\",\"admitted\",\"unattributed\",\"malformed\",\"incompatible\",\"input_digest\"],"
              "\"10_participant\":[\"slot\",\"actor\",\"unit\",\"lease\",\"mounted\",\"mount\",\"x_bits\",\"z_bits\",\"fatigue\",\"reload_bits\",\"shot_serial\",\"melee_link\"]},"
              "\n\"events\":";
        tape_.emit_events(out);
        out<<"\n}\n";
        const auto text=out.str();
        if(text.size()<=128*1024)
            save_file(folder_+L"\\Codex-handoff.json",text.data(),DWORD(text.size()));
    }

    void refresh_capture(uint64_t now) {
        for(auto& source:channels_) if(source.channel)
            InterlockedExchange(&source.channel->heartbeat,LONG(DWORD(now) ? DWORD(now) : 1));
    }

    void finish(uint64_t now,const char* state) {
        for(auto& source:channels_) source.stop();
        if(!tape_.battle) return;
        for(unsigned i=0;i<2;++i) channels_[i].read(tape_,i,now);
        save(now,state);
        if(tape_.network) { prior_coop_bits_=tape_.milestones.bits; prior_coop_=true; }
        tape_.battle=0;
    }

    void poll() {
        const auto now=GetTickCount64();
        const unsigned packed=unsigned(InterlockedCompareExchange(&phase_,0,0));
        const Phase phase{packed>>2,(packed>>1)&1,(packed&1)!=0};
        if(!phase.active || (tape_.battle && tape_.battle!=phase.battle)) finish(now,"left_battle");
        if(!phase.active) return;
        if(!tape_.battle) {
            if(!folder_initialized_) {
                if(folder_.empty()) folder_=default_folder();
                if(folder_.empty()) return;
                load_reference();
                folder_initialized_=true;
            }
            tape_.count=0; tape_.overwritten=0; tape_.contention=0; tape_.tick=0; tape_.last_event=0;
            tape_.started=now; tape_.milestones={};
            tape_.battle=phase.battle; tape_.network=phase.network;
            channels_[0].begin();
            if(channels_[1].connect()) channels_[1].begin();
            next_save_=now+1000;
        }
        if(!channels_[1].channel && channels_[1].connect()) channels_[1].begin();
        refresh_capture(now);
        for(unsigned i=0;i<2;++i) channels_[i].read(tape_,i,now);
        if(tape_.network && now>=next_save_) {
            save(now,"in_battle");
            next_save_=now+SaveInterval;
        }
    }

    static DWORD WINAPI run(void* arg) {
        auto& self=*static_cast<Handoff*>(arg);
        HANDLE guard=CreateMutexW(nullptr,FALSE,L"Local\\Shogun2TestingCodexHandoff2");
        if(!guard) return 0;
        const auto claim=WaitForSingleObject(guard,0);
        if(claim!=WAIT_OBJECT_0 && claim!=WAIT_ABANDONED) { CloseHandle(guard); return 0; }
        const HANDLE waits[]{self.stop_event_,self.ready_event_};
        try {
            for(;;) {
                const auto ready=WaitForMultipleObjects(2,waits,FALSE,750);
                if(ready==WAIT_OBJECT_0) break;
                if(ready!=WAIT_OBJECT_0+1 && ready!=WAIT_TIMEOUT) break;
                self.poll();
            }
            self.finish(GetTickCount64(),"game_stopping");
        } catch(...) {}
        for(auto& channel:self.channels_) channel.close();
        ReleaseMutex(guard);
        CloseHandle(guard);
        return 0;
    }

public:
#ifdef S2UP_COOP_TRACE_FIXTURE
    void fixture_folder(const std::wstring& path) { folder_=path; }
#endif
    void start(Writer& adapter,const std::string& engine,const std::string& binary) {
        if(worker_ || !adapter.view()) return;
        copy_hash(engine_,engine); copy_hash(adapter_,binary);
        channels_[0].channel=adapter.view();
        ready_event_=CreateEventW(nullptr,FALSE,FALSE,nullptr);
        stop_event_=CreateEventW(nullptr,TRUE,FALSE,nullptr);
        FILETIME created{}, exited{}, kernel{}, user{};
        if(GetProcessTimes(GetCurrentProcess(),&created,&exited,&kernel,&user))
            process_start_=(uint64_t(created.dwHighDateTime)<<32)|created.dwLowDateTime;
        if(ready_event_ && stop_event_) worker_=CreateThread(nullptr,0,run,this,0,nullptr);
        if(worker_) SetThreadPriority(worker_,THREAD_PRIORITY_BELOW_NORMAL);
        else {
            if(ready_event_) CloseHandle(ready_event_);
            if(stop_event_) CloseHandle(stop_event_);
            ready_event_=nullptr; stop_event_=nullptr;
        }
    }

    void scene(uintptr_t environment,unsigned tick,unsigned network) {
        if(!worker_) return;
        if(environment && environment==environment_ && network==network_ && tick>=tick_) { tick_=tick; return; }
        if(!environment && !environment_) return;
        environment_=environment; tick_=tick; network_=network;
        if(environment) ++next_battle_;
        InterlockedExchange(&phase_,LONG(next_battle_<<2 | (network&1)<<1 | unsigned(environment!=0)));
        SetEvent(ready_event_);
    }

    void close() {
        if(!worker_) return;
        SetEvent(stop_event_);
        if(WaitForSingleObject(worker_,1500)!=WAIT_OBJECT_0) return;
        CloseHandle(worker_); CloseHandle(stop_event_); CloseHandle(ready_event_);
        worker_=nullptr; stop_event_=nullptr; ready_event_=nullptr;
    }
};
}
