#pragma once
// A wall ID is meaningful only inside this battle's phase. Persist its
// authored geometry and rates as a witness, never a planner or portal pointer.
namespace replay_wall185 {
using namespace exactreplay147;
enum RouteAction : uint16_t { Cancel, Start, Stage, Release, Direct, StageDirect };
static uint32_t geometry(const Wall97& wall){
    auto value=replay148::hash(replay148::hash(replay148::seed,wall.kind),wall.count);
    for(unsigned n=0;n<wall.count;++n)for(unsigned off=0x24;off<=0x40;off+=4)
        value=replay148::hash(value,field<uint32_t>(wall.nodes+n*72,off));
    return replay148::nonzero(value);
}
static bool resolve(uintptr_t actor,const Event& event,Wall97& result){
    uintptr_t phase{};
    if(!wall_world97(actor,phase))return false;
    const auto list=field<uintptr_t>(phase,0x304),count=field<unsigned>(phase,0x300);
    if(!list||!count||count>8192||count>field<unsigned>(phase,0x2fc))return false;
    for(unsigned i=0;i<count;++i){
        const auto pipe=field<uintptr_t>(list,i*4);
        if(!pipe||field<unsigned>(pipe,0x10)!=event.target)continue;
        Wall97 next{};
        if(!read_wall97(actor,pipe,next,i)||geometry(next)!=event.proof)continue;
        if(result.pipe)return false;
        result=next;
    }
    return result.pipe!=0;
}
static void record_route(uintptr_t actor,const ClimbEntry153& entry,RouteAction action,float speed=0){
    const auto scope=replay147::actor_scope;
    if(!scope.occurrence||scope.actor!=actor||!entry.proof185||!replay185::capturing(environment))return;
    Event event{};
    event.kind=Kind::wall_route185;event.occurrence=scope.occurrence;event.boundary=Boundary::before_motion;
    // A legacy approach (source zero) retains its queue and random draw.
    // The priority decision precedes the unit transfer as well as the solve.
    if(action==Stage||action==Start)event.source=192;
    event.facing=action;event.target=entry.pipe_id;event.proof=entry.proof185;event.target_x=speed;
    replay147::record_action(actor,event,unit);
}
static void record_pipe(uintptr_t actor,const Wall97& wall,Kind kind,uint16_t action,unsigned mode=0){
    if(!replay185::capturing(environment))return;
    Event event{};
    event.kind=kind;event.target=wall.id;event.proof=geometry(wall);event.facing=action;event.source=mode;
    if(kind==Kind::wall_step185)event.target_x=field<float>(actor,0x20);
    replay147::record_action(actor,event,unit);
}
// Only this accepted request may temporarily waive the *unit's* selected
// wall list. The original route solver retains all geometry and faction checks.
struct Route {
    unsigned epoch{},unit_id{},tick{};
    uintptr_t env{},owner{};
    ClimbEntry153 entry{};
    bool priority{};
};
struct Budget {
    unsigned epoch{},serial{},tick{},id{};
    uintptr_t actor{},pipe{};
};
static SRWLOCK lock=SRWLOCK_INIT;
static Route route;
static Budget budget;
template<class T> static T get(const T& item){
    AcquireSRWLockShared(&lock);const T result=item;ReleaseSRWLockShared(&lock);
    return result;
}
template<class T> static void put(T& item,const T& value){
    AcquireSRWLockExclusive(&lock);item=value;ReleaseSRWLockExclusive(&lock);
}
static bool foot(uintptr_t actor,uintptr_t owner,uintptr_t env){
    uintptr_t rider{};
    return replay185::watching(env)&&replay_member185(actor,owner,env,&rider)&&!rider;
}
static bool independent(uintptr_t actor,uintptr_t owner,uintptr_t env){
    const auto squad=field<uintptr_t>(actor,0x3b4);
    return squad_registered130(squad,owner,env)&&field<unsigned>(squad,8)==2&&
           squad_matches130(squad,actor)==1;
}
static bool matches(const Route& value,uintptr_t actor,uintptr_t owner,uintptr_t env){
    return value.entry.actor==actor&&value.epoch==replay185::epoch()&&value.env==env&&value.owner==owner&&
           value.entry.serial==field<unsigned>(actor,0x1c8)&&value.unit_id==field<unsigned>(owner,4);
}
static bool current_goal(uintptr_t actor,const ClimbEntry153& entry){
    return !std::memcmp(entry.goal,reinterpret_cast<const void*>(actor+0x420),sizeof entry.goal);
}
static bool controlling(uintptr_t actor,const void* goal){
    const auto r=get(route);
    if(!goal||!actor||r.entry.actor!=actor||!r.entry.started||r.epoch!=replay185::epoch())return false;
    const auto env=field<uintptr_t>(actor,0x28),owner=field<uintptr_t>(actor,0x214);
    Wall97 wall{};
    return foot(actor,owner,env)&&matches(r,actor,owner,env)&&
        (r.tick==field<unsigned>(env,0x282bc)||replay185::playing_actor(actor))&&
        !field<uintptr_t>(actor,0x18)&&independent(actor,owner,env)&&
        current_goal(actor,r.entry)&&!std::memcmp(goal,r.entry.goal,sizeof r.entry.goal)&&
        read_wall97(actor,r.entry.pipe,wall)&&wall.phase==r.entry.phase&&wall.id==r.entry.pipe_id&&
        geometry(wall)==r.entry.proof185;
}
static bool priority192(uintptr_t actor,uintptr_t pipe,const void* goal){
    const auto r=get(route);
    return r.priority&&r.entry.pipe==pipe&&controlling(actor,goal);
}
static bool personal(uintptr_t actor) noexcept {
    if(!replay147::playback_session||!actor)return false;
    __try{
        if(!replay185::playing_actor(actor)||field<uintptr_t>(actor,0x210))return false;
        if(wall_subject97(actor))return true;
        const auto last=get(budget);
        if(last.epoch==replay185::epoch()&&last.actor==actor&&last.serial==field<unsigned>(actor,0x1c8)&&
           native_airborne_subject99(actor))return true;
        const auto r=get(route);
        return matches(r,actor,field<uintptr_t>(actor,0x214),field<uintptr_t>(actor,0x28))&&
               (!r.entry.started||current_goal(actor,r.entry));
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool play_route(uintptr_t actor,const Event& event){
    const auto owner=field<uintptr_t>(actor,0x214),env=field<uintptr_t>(actor,0x28);
    if(!foot(actor,owner,env)||!valid(event)||event.tick!=field<unsigned>(env,0x282bc)||
       event.actor!=field<unsigned>(actor,0x1c8)||event.unit!=field<unsigned>(owner,4)||
       field<uintptr_t>(actor,0x18))return false;
    auto r=get(route);
    if(event.facing!=Stage&&event.facing!=StageDirect&&(!matches(r,actor,owner,env)||r.entry.pipe_id!=event.target||
                             r.entry.proof185!=event.proof))return false;
    if(event.facing==Cancel||event.facing==Release){
        if(event.facing==Cancel){
            if(!r.entry.started||!current_goal(actor,r.entry))return false;
            wall_entry192::cancel(actor,r.entry,r.priority);
        }
        put(route,Route{});
        return true;
    }
    if(field<unsigned>(actor,0x1f0)>=18||native_recovery103(actor)||native_routing(owner)||
       native_airborne_subject99(actor)||crest_subject97(actor))return false;
    if(event.facing==Stage||event.facing==StageDirect){
        Wall97 wall{};
        if(!resolve(actor,event,wall))return false;
        const float dx=field<float>(wall.nodes,0x24)-field<float>(actor,0x48);
        const float dy=field<float>(wall.nodes,0x28)-field<float>(actor,0x4c);
        const float dz=field<float>(wall.nodes,0x2c)-field<float>(actor,0x50);
        if(!(dx*dx+dz*dz<=wall_entry192::reach2)||!(std::abs(dy)<=1.25f))return false;
        r={replay185::epoch(),event.unit,event.tick,env,owner};
        r.entry={actor,wall.pipe,wall.phase,0,event.actor,event.target};
        r.entry.proof185=event.proof;
        r.entry.direct=event.facing==StageDirect;
        r.priority=r.entry.direct||event.source==192;
        if(!climb_goal155(field<uintptr_t>(wall.pipe,0x2c),r.entry.goal))return false;
        put(route,r);
        return true;
    }
    Wall97 wall{};unsigned goal[5]{};
    if(event.facing==Direct){
        if(!r.entry.direct||r.entry.started||!independent(actor,owner,env)||
           !read_wall97(actor,r.entry.pipe,wall)||r.entry.phase!=wall.phase||wall.id!=event.target||
           geometry(wall)!=event.proof||!climb_goal155(field<uintptr_t>(wall.pipe,0x2c),goal)||
           std::memcmp(goal,r.entry.goal,sizeof goal)||!wall_entry192::enter(actor,wall))return false;
        put(route,Route{});
        return true;
    }
    if(event.facing!=Start||r.entry.direct||r.entry.started||r.priority!=(event.source==192)||!independent(actor,owner,env)||
       !read_wall97(actor,r.entry.pipe,wall)||r.entry.phase!=wall.phase||wall.id!=event.target||
       geometry(wall)!=event.proof||!climb_goal155(field<uintptr_t>(wall.pipe,0x2c),goal)||
       std::memcmp(goal,r.entry.goal,sizeof goal))return false;
    unsigned char parameters[32]{};
    reinterpret_cast<void(__thiscall*)(void*,unsigned,float,unsigned)>(base+0x3ba540)(parameters,0,event.target_x,0);
    r.entry.started=true;r.tick=event.tick;put(route,r);
    reinterpret_cast<void(__thiscall*)(void*,const void*,const void*)>(base+0x3df290)(reinterpret_cast<void*>(actor),goal,parameters);
    return true;
}
static bool pipe_event(uintptr_t actor,uintptr_t pipe,Kind kind,Event& event,Wall97& wall) noexcept {
    if(!replay185::pending(kind))return false;
    __try{
        const auto owner=field<uintptr_t>(actor,0x214),env=field<uintptr_t>(actor,0x28);
        if(!owner||!replay185::take(env,field<unsigned>(owner,4),field<unsigned>(actor,0x1c8),kind,event))return false;
        if(foot(actor,owner,env)&&event.tick==field<unsigned>(env,0x282bc)&&
           field<uintptr_t>(actor,0x18)==pipe&&read_wall97(actor,pipe,wall)&&
           event.target==wall.id&&event.proof==geometry(wall))return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){}
    replay185::fail();
    return false;
}
static bool advance(uintptr_t actor,uintptr_t pipe){
    Event event{};Wall97 wall{};
    if(!pipe_event(actor,pipe,Kind::wall_step185,event,wall))return false;
    const auto common=field<uintptr_t>(field<uintptr_t>(actor,0x28),8);
    if(!common||crest_subject97(actor)||event.target_x!=field<float>(actor,0x20)){
        replay185::fail();return false;
    }
    const auto tick=field<unsigned>(common,0x50);
    const auto old=get(budget);
    const bool duplicate=old.epoch==replay185::epoch()&&old.actor==actor&&old.serial==event.actor&&
                         old.id==wall.id&&old.pipe==pipe&&old.tick==tick;
    if(duplicate!=(event.facing==3)){replay185::fail();return false;}
    if(duplicate)return true;
    put(budget,Budget{replay185::epoch(),event.actor,tick,wall.id,actor,pipe});
    put(route,Route{});
    if(climb_step181(actor,wall,event.facing==2?-1:int(event.facing),true))return true;
    replay185::fail();return false;
}
static int direction(uintptr_t actor,uintptr_t pipe,unsigned mode){
    Event event{};Wall97 wall{};
    if(!pipe_event(actor,pipe,Kind::wall_mode185,event,wall))return 0;
    if(event.source!=mode){replay185::fail();return 0;}
    return event.facing==2?-1:1;
}
}
