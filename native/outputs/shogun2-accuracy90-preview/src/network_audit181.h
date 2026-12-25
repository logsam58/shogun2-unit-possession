#pragma once
// Diagnostics on the command thread are numeric, bounded and read only.
// No pointer, connection key or platform identity appears in these rows.
namespace network181 {
struct Audit {
    unsigned received{},admitted{},unattributed{},malformed{},different{},digest{2166136261u};
    void accept(const Action& a){
        ++admitted;
        digest=mix(digest,group.tick);
        for(unsigned i=0;i<header_words+a.count;++i)digest=mix(digest,a.word(i));
    }
    coop_trace::Event sample()const{
        coop_trace::Event e{};
        e.kind=coop_trace::Agreement;e.tick=group.tick;e.network=1;
        auto& v=e.value;
        v[0]=group.mask;v[3]=group.build;v[4]=group.digest;
        v[6]=received;v[7]=admitted;v[8]=unattributed;
        v[9]=malformed;v[10]=different;v[11]=digest;
        for(unsigned i=0;i<seats;++i){
            const unsigned bit=1u<<i;
            if(!(group.mask&bit))continue;
            if(group.peers[i].nonce)v[1]|=bit;
            if(group.digest && group.peers[i].ack==group.digest)v[2]|=bit;
            if(active.players[i].person && group.ready())v[5]|=bit;
        }
        return e;
    }
    // A sample is taken at the command boundary on both peers, before
    // the native step. Never sample the render camera or use a pointer as
    // evidence. A failed read cannot affect command acceptance or simulation.
    static bool participant(unsigned seat,coop_trace::Event& e){
        const auto& row=active.players[seat];
        const auto body=row.locomotion;
        if(!row.person || !body || !row.formation)return false;
        __try{
            if(field<uintptr_t>(body,0x28)!=active.battle || field<uintptr_t>(body,0x214)!=row.formation ||
               field<unsigned>(row.formation,4)!=row.lease.unit ||
               field<unsigned>(row.person,0x1c8)!=row.lease.actor ||
               field<unsigned>(body,0x1c8)!=(row.lease.mounted()?row.lease.mount:row.lease.actor))return false;
            e.kind=coop_trace::Participant;e.tick=active.tick;e.network=1;
            auto& v=e.value;
            v[0]=seat;v[1]=row.lease.actor;v[2]=row.lease.unit;v[3]=row.lease.generation;
            v[4]=row.lease.mounted();v[5]=row.lease.mount;
            v[6]=field<unsigned>(body,0x48);v[7]=field<unsigned>(body,0x50);
            v[8]=field<unsigned>(body,0x39c);v[9]=field<unsigned>(row.person,0x390);
            v[10]=row.shot_serial;v[11]=field<uintptr_t>(body,0x688)?1:0;
            return true;
        }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    }
    void trace()const{
        if(!coop_adapter_trace.on())return;
        const auto current=sample();
        static coop_trace::Event previous{};
        if(current.tick%10!=0 && previous.kind && previous.tick<=current.tick &&
           !std::memcmp(previous.value,current.value,6*sizeof(unsigned)))return;
        previous=current;
        coop_adapter_trace.write(current);
        if(group.ready())for(unsigned i=0;i<seats;++i){
            coop_trace::Event selected{};
            if(participant(i,selected))coop_adapter_trace.write(selected);
        }
    }
};
static Audit audit;
} // namespace network181
