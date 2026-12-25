#pragma once
// Native 3aaa00 removes invalid waiters, sorts by distance, then calls
// 3973a0(queue, soldier, isFirst) on each remaining waiter. Only the first
// may board. A later 363f60 call rolls the ordinary castle entry chance.
// Keep the native list, movement, arrival test, bind and dequeue intact.
namespace wall_priority192 {
using Serve=void(__thiscall*)(void*,uintptr_t,unsigned);
using Admit=bool(__thiscall*)(void*,uintptr_t,unsigned);
static Serve original_serve;
static Admit original_admit;

static bool active(){
    return climb_align152||network_approach181::busy||replay147::playback_session;
}
static bool eligible(uintptr_t actor){
    return !field<uintptr_t>(actor,0x18)&&!field<uintptr_t>(actor,0x210)&&!field<uintptr_t>(actor,0x688)&&
        field<unsigned char>(actor,0xf0)==1&&!field<unsigned char>(actor,0x684)&&field<unsigned>(actor,0x1f0)<18;
}
static bool requested(uintptr_t actor,uintptr_t pipe){
    if(!eligible(actor))return false;
    const auto env=field<uintptr_t>(actor,0x28);
    const void* goal=reinterpret_cast<void*>(actor+0x420);
    if(native_battle_has_network(env))
        return network_approach181::controlling(actor,goal,pipe);
    if(replay185::watching(env))
        return replay_wall185::priority192(actor,pipe,goal);
    return climb_entry153.actor==actor&&climb_entry153.started&&climb_entry153.pipe==pipe&&
           climb_pending153(actor)&&climb_independent200(actor)&&proximity_independent200(actor);
}
// +3dc is the path follower's current edge. A selected unit or a regular
// formation climb is never sufficient to receive a personal turn.
static bool queued(uintptr_t actor,uintptr_t pipe){
    return field<uintptr_t>(actor,0x3dc)==pipe&&field<unsigned>(actor,0x3bc)==4&&requested(actor,pipe);
}
static bool at_foot(uintptr_t actor,uintptr_t pipe){
    // Same three-dimensional distance and 1.5 radii as 3973a0.
    const auto foot=field<uintptr_t>(pipe,0x28);
    if(!foot)return false;
    float d=0;
    for(unsigned off:{0u,4u,8u}){
        const float delta=field<float>(foot,8+off)-field<float>(actor,0x48+off);
        d+=delta*delta;
    }
    const float radius=field<float>(actor,0x58);
    return radius>0&&d<2.25f*radius*radius;
}
// Reserve this foot during the subgroup handoff. Older recordings
// reserved only the native arrival radius and still use their solver.
static bool staging(const ClimbEntry153& path,uintptr_t pipe){
    const auto actor=path.actor;
    if(!actor||path.started||path.pipe!=pipe||field<uintptr_t>(actor,0x184)||
       !eligible(actor))return false;
    const auto env=field<uintptr_t>(actor,0x28);
    if(native_battle_has_network(env))return false;
    if(!replay185::watching(env)){
        Wall97 selected{};
        return climb_pending153(actor)&&climb_independent200(actor)&&read_wall97(actor,pipe,selected)&&
            wall_entry192::reachable(actor,selected);
    }
    Wall97 wall{};
    return replay_wall185::personal(actor)&&read_wall97(actor,pipe,wall)&&wall.phase==path.phase&&
           wall.id==path.pipe_id&&replay_wall185::geometry(wall)==path.proof185&&
           (path.direct?wall_entry192::reachable(actor,wall):at_foot(actor,pipe));
}
static bool solving(uintptr_t actor,uintptr_t pipe){
    const auto state_id=field<unsigned>(actor,0x3bc);
    return state_id>=1&&state_id<=3&&!field<uintptr_t>(actor,0x184)&&
           requested(actor,pipe)&&at_foot(actor,pipe);
}
struct Candidates {
    uintptr_t people[coop181::seats]{};
    unsigned count{};
    void add(const ClimbEntry153& path,uintptr_t pipe){
        if(path.started&&path.actor&&path.pipe==pipe&&count<coop181::seats)people[count++]=path.actor;
    }
    bool has(uintptr_t actor)const{
        for(unsigned i=0;i<count;++i)if(people[i]==actor)return true;
        return false;
    }
};
static uintptr_t next(uintptr_t queue,uintptr_t current,unsigned first){
    if(!active())return 0;
    __try{
        if(field<uintptr_t>(queue,0)!=base+0x15de698)return 0;
        const auto pipe=field<uintptr_t>(queue,8);
        if(!wall_entry192::linked(queue,pipe)||field<unsigned char>(pipe,4)!=1||
           field<unsigned>(pipe,0x40)<11||field<unsigned>(pipe,0x40)>14)return 0;
        Candidates candidates{};
        if(network_approach181::busy){
            if(!first&&!network_approach181::claimed(current))return 0;
            const auto mask=unsigned(network_approach181::busy);
            for(unsigned slot=0;slot<coop181::seats;++slot)if(mask>>slot&1){
                const auto r=network_approach181::get(slot);
                if(first&&r.phase==network_approach181::Phase::Approach&&r.path.pipe==pipe&&
                   network_approach181::controlling(r.path.actor,nullptr,pipe))return r.path.actor;
            }
        }else if(climb_align152){
            if(first&&staging(climb_entry153,pipe))return climb_entry153.actor;
            candidates.add(climb_entry153,pipe);
        }else if(replay147::playback_session){
            const auto r=replay_wall185::get(replay_wall185::route);
            if(!r.priority||r.epoch!=replay185::epoch())return 0;
            if(first&&staging(r.entry,pipe))return r.entry.actor;
            candidates.add(r.entry,pipe);
        }
        if(!candidates.count||(!first&&!candidates.has(current)))return 0;
        auto actor=field<uintptr_t>(queue,4);
        if(bool(first)!=(actor==current))return 0;
        // Keep Shogun's ordering between players. Never move any list node
        // during its iteration. The original binding removes only the winner.
        uintptr_t previous=0;
        for(unsigned n=0;actor&&n<8192;++n){
            if(field<uintptr_t>(actor,0x184)!=queue||field<uintptr_t>(actor,0x188)!=previous)return 0;
            if(candidates.has(actor)&&queued(actor,pipe))return actor;
            if(!first&&actor==current)return 0;
            previous=actor;actor=field<uintptr_t>(actor,0x18c);
        }
        if(first&&!actor)for(unsigned i=0;i<candidates.count;++i){
            const auto pending=candidates.people[i];
            if(solving(pending,pipe))return pending;
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){InterlockedIncrement(&climb_rejected97);}
    return 0;
}
static void __fastcall serve(void* object,void*,uintptr_t actor,unsigned first){
    if(reinterpret_cast<uintptr_t>(_ReturnAddress())==base+0x3aabea){
        const auto player=next(reinterpret_cast<uintptr_t>(object),actor,first);
        if(player)first=unsigned(player==actor);
    }
    original_serve(object,actor,first);
}
static bool clear(uintptr_t pipe,uintptr_t actor){
    if(!active())return false;
    __try{
        const auto queue=field<uintptr_t>(pipe,0x3c);
        if(!wall_entry192::linked(queue,pipe)||field<uintptr_t>(actor,0x184)!=queue||
           !queued(actor,pipe))return false;
        // 3ab370 computes the least progress on this lane. Preserve the stock
        // two-unit gap to a soldier already climbing, including a held player.
        const float free=field<float>(pipe,0x38);
        if(!(free>0&&free<=1))return false;
        if(!field<uintptr_t>(pipe,0x18))return true;
        const float length=reinterpret_cast<float(__thiscall*)(void*)>(base+0x3931f0)(
            reinterpret_cast<void*>(field<uintptr_t>(pipe,0x34)));
        return length>0&&free>2.f/length;
    }__except(EXCEPTION_EXECUTE_HANDLER){InterlockedIncrement(&climb_rejected97);return false;}
}
static bool __fastcall admit(void* object,void*,uintptr_t actor,unsigned immediate){
    // These calls occur only AFTER the game's own radius and portal checks.
    // 52893c uses the same immediate option and 3981c0 follow-through.
    const auto caller=reinterpret_cast<uintptr_t>(_ReturnAddress());
    if(!immediate&&(caller==base+0x3974cd||caller==base+0x3974be)&&
       clear(reinterpret_cast<uintptr_t>(object),actor))immediate=1;
    return original_admit(object,actor,immediate);
}
static void create(){
    const unsigned char stop[]={0x8b,0x44,0x24,0x04,0x56,0x57,0x8b,0xf9};
    const unsigned char service[]={0x83,0xec,0x38,0x56,0x8b,0x74,0x24,0x40};
    const unsigned char entry[]={0x83,0xec,0x20,0x53,0x56,0x57,0x8b,0x7c};
    const unsigned char loop[]={0xff,0x52,0x0c,0x8b,0xb6,0x8c,0x01,0x00,0x00};
    const unsigned char turn[]={0xe8,0x93,0xca,0xfc,0xff};
    const unsigned char other[]={0xe8,0xa2,0xca,0xfc,0xff};
    auto a=reinterpret_cast<void*>(base+0x3973a0),b=reinterpret_cast<void*>(base+0x363f60);
    require(!memcmp(reinterpret_cast<void*>(base+0x3a5f00),stop,sizeof stop)&&
        !memcmp(a,service,sizeof service)&&!memcmp(b,entry,sizeof entry)&&
        !memcmp(reinterpret_cast<void*>(base+0x3aabe7),loop,sizeof loop)&&
        !memcmp(reinterpret_cast<void*>(base+0x3974c8),turn,sizeof turn)&&
        !memcmp(reinterpret_cast<void*>(base+0x3974b9),other,sizeof other)&&
        field<uintptr_t>(base+0x15de698,0xc)==uintptr_t(a),"Native wall queue differs");
    require(MH_CreateHook(a,reinterpret_cast<void*>(&serve),reinterpret_cast<void**>(&original_serve))==MH_OK&&
        MH_CreateHook(b,reinterpret_cast<void*>(&admit),reinterpret_cast<void**>(&original_admit))==MH_OK,
        "Personal wall turn hooks failed");
}
}
