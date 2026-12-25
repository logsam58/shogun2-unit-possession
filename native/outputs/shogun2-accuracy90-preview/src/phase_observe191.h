#pragma once
#include "phase_trace191.h"

// Observer for existing Testing reader callbacks. No game call, permission,
// command rewrite, timing decision or networking originates here. Samples of
// the staging bank and lead counters are instantaneous, not send receipts.
namespace witness191 {
using namespace phase191::diagnostic;
using phase191::U32;
using phase191::U64;
static bool land(const coop_route::Battle& b,unsigned& local,unsigned& phase) noexcept {
    if(!b || field<unsigned char>(b.environment,0x28254) ||
       field<uintptr_t>(b.environment,0x28248)!=b.session ||
       field<uintptr_t>(b.session,0x596d0)!=b.environment ||
       field<uintptr_t>(b.environment,8)!=b.common) return false;
    const auto mode=field<uintptr_t>(b.common,0xb4);
    phase=mode?field<unsigned>(mode,0x14):0;
    if(phase<5 || phase>8)return false;
    const auto system=field<uintptr_t>(b.session,0x2be50);
    if(!system)return false;
    const auto connection=field<unsigned>(system,0);
    const auto roster=b.session+coop_native_route::roster_offset;
    if(field<unsigned>(roster,0x7c0)!=2)return false;
    local=UINT_MAX;
    bool army=false;
    for(unsigned n=0;n<2;++n){
        const auto row=roster+n*0xf8;
        if((field<unsigned char>(row,0xf5)&0x16)!=6)return false;
        if(field<unsigned>(row,8)==connection){
            if(local!=UINT_MAX)return false;
            local=n;
        }
        const auto capacity=field<unsigned>(row,0x98),count=field<unsigned>(row,0x9c);
        const auto held=field<uintptr_t>(row,0xa0);
        if(count>capacity || capacity>4096 || (count && (!held || count>(UINTPTR_MAX-held)/0x68)))
            return false;
        for(unsigned j=0;j<count;++j){
            const auto record=held+j*0x68;
            if(field<uintptr_t>(record,0x64))return false;
            army|=field<uintptr_t>(record,0x60)!=0;
        }
    }
    return army && local<2;
}
static void reader(const coop_route::Battle& b,unsigned now) noexcept {
    if(!recorder.on())return;
    __try {
        const auto stamp=timestamp();
        const auto& g=network181::group;
        unsigned local{},phase{};
        if(!network181::epoch || g.mask!=3 || !g.ready() || !network181::qte_signature ||
           network181::audit.different || !land(b,local,phase)){
            recorder.end();return;
        }
        recorder.announce({network181::epoch,now,local,g.digest,g.build});
        const auto system=field<uintptr_t>(b.session,0x2be50);
        const auto scheduler=field<uintptr_t>(system,0x6c);
        const auto queue=field<uintptr_t>(b.environment,0x28048);
        // E, S and M are the supported battle provider, MP system and
        // scheduler. A missing backlink is an unknown observation, never 0 ms.
        const bool valid=scheduler && field<uintptr_t>(scheduler,0x30)==b.session;
        recorder.mark(Reader,{phase,queue?field<unsigned>(queue+4,QUEUE_CAPACITY):UINT_MAX,
            field<unsigned>(b.session,0x58eec),field<unsigned>(b.session,0xdd8),
            valid?field<unsigned>(scheduler,0x18dc):UINT_MAX,
            valid?field<unsigned>(scheduler,0x18e0):UINT_MAX,
            valid?field<unsigned>(scheduler,0x1a80):UINT_MAX},stamp);
    }__except(EXCEPTION_EXECUTE_HANDLER){recorder.mark(Fault,{2});recorder.end();}
}
static void records(unsigned slot,unsigned ordinal,const unsigned char* bytes,unsigned size,
                    bool writing=false) noexcept {
    if(!recorder.on() || !recorder.sample())return;
    __try {
        if(!bytes || !size || size>coop181::wire_bytes)return;
        recorder.packet(writing?Queue:Packet,{slot,ordinal,size},bytes,size);
        for(unsigned offset=0;offset<size;){
            if(size-offset<7){recorder.mark(Fault,{3,ordinal,offset});return;}
            const auto* p=bytes+offset;
            const auto length=coop181::length(p);
            if(length<7 || length>size-offset){recorder.mark(Fault,{4,ordinal,offset});return;}
            const auto key=coop181::key(p);
            Data metadata{slot,ordinal,offset,length,key};
            if(key==coop181::descriptor){
                coop181::Action a{};
                if(coop181::parse(p,length,a)){
                    metadata[5]=unsigned(a.kind);metadata[6]=a.tick;
                    metadata[7]=a.serial;metadata[8]=a.lease;metadata[9]=a.nonce;
                }
            }
            recorder.packet(writing?RtsQueue:Record,metadata,p,length);
            offset+=length;
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){recorder.mark(Fault,{5});}
}
// Once per observed native tick, even while the player remains in overhead.
// A missing or already-drained BCQ does not mean that no inputs were made.
static void window(const network181::Snapshot& view) noexcept {
    if(!recorder.on())return;
    __try {
        const auto here=recorder.sample();
        if(!here || here.epoch!=view.epoch || here.cohort!=view.digest || here.tick!=view.tick ||
           !view.battle || !(coop_native_route::current_battle()==view.battle))return;
        static Scope last{};
        if(here.same(last) && here.tick==last.tick)return;
        last=here;
        const auto q=field<uintptr_t>(view.battle.environment,0x28048);
        if(!q)return;
        const auto n=field<unsigned>(q+4,QUEUE_CAPACITY);
        records(here.seat,0,reinterpret_cast<const unsigned char*>(q+4),n,true);
    }__except(EXCEPTION_EXECUTE_HANDLER){recorder.mark(Fault,{6});}
}
static void action(Type type,const coop181::Action& a,unsigned used=0,unsigned n=0,
                   const unsigned char* bytes=nullptr) noexcept {
    if(!recorder.on())return;
    const Data info{a.slot,unsigned(a.kind),a.tick,a.serial,a.lease,a.unit,a.actor,used,n,a.nonce};
    if(bytes)recorder.packet(type,info,bytes,n);
    else recorder.mark(type,info);
}
static void travel() noexcept {
    if(!recorder.on() || !recorder.sample())return;
    for(unsigned i=0;i<2;++i){
        const auto& q=network181::travel189.by_seat[i];
        const auto& actor=network181::active.players[i];
        if(actor.person || q.count)recorder.mark(Travel,{i,q.count,q.count?q.steps[0].tick:0u,
            q.last_sample,q.applied_tick,actor.controls,actor.flags,actor.lease.actor,
            actor.lease.unit,U32(actor.lease.mounted())});
    }
}
} // namespace witness191
