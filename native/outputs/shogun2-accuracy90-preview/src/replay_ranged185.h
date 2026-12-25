#pragma once

// Personal fire has two native boundaries. The command stream contains the
// original queued shot, which is only a request. Its animation may be canceled,
// and a committed release uses a later muzzle position, aim, draw and spread.
static bool unit_member130(uintptr_t,uintptr_t);
namespace ranged181 { static uintptr_t equipped(uintptr_t,uintptr_t); }

namespace replay185 {
static void land_volley_shot185(uintptr_t actor,uintptr_t formation,uintptr_t env) noexcept;
namespace land185 {
constexpr unsigned dispatch_pose=0x100u;
static thread_local bool delivering;
struct Subject {
    uintptr_t env{},formation{},actor{};
    uint32_t unit_id{},actor_id{};
};
struct Ticket {
    Subject who{};
    unsigned epoch{},index{},fingerprint{},chosen{UINT32_MAX};
};
static SRWLOCK ticket_gate=SRWLOCK_INIT;
static Ticket issued;
static void publish(const Ticket& ticket){
    AcquireSRWLockExclusive(&ticket_gate);
    issued=ticket;
    ReleaseSRWLockExclusive(&ticket_gate);
}
static Ticket read_ticket(){
    AcquireSRWLockShared(&ticket_gate);
    const auto result=issued;
    ReleaseSRWLockShared(&ticket_gate);
    return result;
}
static bool same(const Ticket& ticket,const Subject& who){
    const auto& t=ticket.who;
    return ticket.epoch==epoch()&&t.actor==who.actor&&t.formation==who.formation&&
           t.env==who.env&&t.unit_id==who.unit_id&&t.actor_id==who.actor_id;
}
static uint32_t bits(float value){uint32_t v;memcpy(&v,&value,sizeof v);return v;}
static float number(uint32_t v){float value;memcpy(&value,&v,sizeof value);return value;}
static uint32_t mix(uint32_t hash,uint32_t value){return (hash^value)*16777619u;}
static unsigned ticket_key(const uint32_t* packet){
    // The engine has replaced packet[11] with a fresh actor pointer. Never
    // serialize that pointer, or the optional native target object's address.
    unsigned h=2166136261u;
    for(unsigned i=0;i<8;++i)h=mix(h,packet[i]);
    return mix(h,packet[12]);
}
static bool identify(uintptr_t actor,Subject& s,bool alive){
    if(!actor||!actor152::human(base,field<uintptr_t>(actor,0)))return false;
    auto env=field<uintptr_t>(actor,0x28),formation=field<uintptr_t>(actor,0x214);
    if(!env||!formation||field<uintptr_t>(formation,0x14)!=env||field<uintptr_t>(env,0x28248))return false;
    s={env,formation,actor,field<uint32_t>(formation,4),field<uint32_t>(actor,0x1c8)};
    return !alive||(field<unsigned char>(actor,0xf0)==1&&unit_member130(formation,actor));
}
static Event make(const Subject& who,Kind kind){
    Event e{};e.actor=who.actor_id;e.unit=who.unit_id;e.kind=kind;
    return e;
}
static bool next(const Subject& s,Kind kind,Event& event){
    return peek(s.env,s.unit_id,s.actor_id,kind,event);
}
static bool pop(const Subject& s,Kind kind,Event& event){
    return take(s.env,s.unit_id,s.actor_id,kind,event);
}
static unsigned pose_key(const Event& e){
    return mix(mix(mix(mix(mix(2166136261u,e.actor),e.unit),e.facing),e.target),e.source);
}
static bool valid_pose(const Event& e){
    if(e.proof!=pose_key(e)||e.target_x||e.target_z||e.facing>0x1ffu)return false;
    switch(LandPose(e.facing&255u)){
    case LandPose::stop: case LandPose::reload:return !e.target&&!e.source;
    case LandPose::hold:return e.target==MOUNTED_FORWARD_LEVEL&&e.source<30000;
    case LandPose::revolver:return e.target<0x4a3&&(e.source&3u)<3&&!(e.source&0xff0000f0u);
    case LandPose::choose:return (e.facing&dispatch_pose)&&!e.source;
    case LandPose::play:return e.target<0x4a3&&e.source<=1;
    case LandPose::change:return e.source<=1&&
        (e.target==8||e.target==9||(e.target>=14&&e.target<=17)||
         e.target==29||e.target==32||e.target==33);
    default:return false;
    }
}
static bool apply_pose(const Subject& s,const Event& e,const uint32_t* packet){
    const auto actor=s.actor;
    auto body=reinterpret_cast<void*>(actor);
    switch(LandPose(e.facing&255u)){
    case LandPose::stop:
        reinterpret_cast<RangedAction>(base+0x3ca920)(body);return true;
    case LandPose::change:
        if(bool(field<uintptr_t>(actor,0x210))!=(e.target>=29))return false;
        original_change(body,e.target,e.source,0);return true;
    case LandPose::choose:{
        // This query is part of live preparation too. Never take an arbitrary
        // clip ID from a recording in place of the native weapon selection.
        auto t=read_ticket();
        if(!packet||!same(t,s))return false;
        for(unsigned i=5;i<=7;++i)if(!std::isfinite(number(packet[i]))||std::abs(number(packet[i]))>100000.f)return false;
        t.chosen=reinterpret_cast<ChooseAnimation>(base+0x3d28b0)(body,reinterpret_cast<const float*>(packet+5));
        if(t.chosen!=e.target)return false;
        publish(t);return true;
    }
    case LandPose::play:{
        const auto t=read_ticket();
        const bool draw=field<uintptr_t>(actor,0x210)?e.target==MOUNTED_FORWARD_LEVEL:
            (e.target==124||e.target==126||e.target==127);
        if((!draw&&(!same(t,s)||t.chosen!=e.target))||!valid_weapon_clip(actor,e.target))return false;
        original_play(body,e.target,e.source,0,1.f);return true;
    }
    case LandPose::reload:
        if(packet)return false;
        weapon_reload_tick_hook(body,nullptr);return true;
    default:return false;
    }
}
static bool poses(const Subject& s,const uint32_t* packet=nullptr){
    Event e;
    while(next(s,Kind::land_pose185,e)){
        if(bool(e.facing&dispatch_pose)!=bool(packet)||e.facing==unsigned(LandPose::hold)||
           e.facing==unsigned(LandPose::revolver))break;
        if(!pop(s,Kind::land_pose185,e)||!valid_pose(e))return false;
        const auto prior=own_weapon_call;
        bool ok=false;
        own_weapon_call=1;
        __try {ok=apply_pose(s,e,packet);}
        __finally {own_weapon_call=prior;}
        if(!ok)return false;
    }
    return true;
}
static bool revolver_clock(const Subject& s,const Event& e,bool& claimed){
    const auto actor=s.actor;
    const auto calls=e.source&3u,aim=(e.source>>8)&255u,mode=e.source>>16;
    const bool wrap=(e.source&4u)!=0,resume=(e.source&8u)!=0;
    if(!valid_pose(e)||(aim!=124&&aim!=127)||(mode&&(!resume||(mode!=14&&mode!=15)))||
       (wrap&&(calls!=1||resume))||(!resume&&!wrap&&calls!=2)||field<uintptr_t>(actor,0x210)||
       !revolver_record65(ranged181::equipped(actor,s.formation))||!valid_weapon_clip(actor,e.target))return false;
    // Only stock verified pistol/dual-pistol assets can skip the last two
    // recoil samples or wrap the duplicate final poise sample.
    const auto clips=field<uintptr_t>(field<uintptr_t>(actor,0x23c),0xc);
    const auto fire=field<uintptr_t>(clips,4*e.target),active=field<uintptr_t>(actor,0x474);
    auto body=reinterpret_cast<void*>(actor);
    const auto marker=reinterpret_cast<ReleaseTime>(base+0x3d2ef0)(body,e.target,0);
    const auto cycle=verified_revolver_profile181(actor,fire,marker,aim,epoch());
    const auto frame=field<unsigned>(actor,0x1d8);
    if(!cycle.aim_animation||!active||(calls!=1&&active!=fire)||
       (wrap&&(active!=cycle.aim_animation||frame!=cycle.aim_frames-1))||
       (!calls&&(frame<cycle.return_frame||!field<unsigned>(actor,0x394))))return false;
    Event used;
    if(!pop(s,Kind::land_pose185,used)||used.proof!=e.proof)return false;
    claimed=true;
    if(wrap)field<unsigned>(actor,0x1d8)=0;
    for(unsigned i=0;i<calls;++i)original_animation_clock(body);
    if(resume){
        const auto prior=own_weapon_call;
        own_weapon_call=1;
        __try{
            if(mode)original_change(body,mode,1,0);
            original_play(body,aim,0,0,1.f);
        }__finally{own_weapon_call=prior;}
    }
    return true;
}
static Event request(const Subject& s,const uint32_t* payload,bool deliver){
    auto e=make(s,Kind::land_ticket185);
    e.target=payload[0];e.source=payload[3];e.proof=ticket_key(payload);
    e.target_x=number(payload[2]);e.target_z=number(payload[4]);e.facing=deliver?1:0;
    return e;
}
static void capture_ticket(const uint32_t* payload,uintptr_t common,bool deliver) noexcept {
    __try{
        const auto env=field<uintptr_t>(common,0);
        if(!capturing(env))return;
        // A canceled command can outlive the possession or its subject.
        // Its original stable IDs were sampled at enqueue time.
        Subject s{env,0,payload[11],ticket_unit,ticket_actor};
        const auto e=request(s,payload,deliver);
        if(!record(env,e))return;
        if(deliver)s.formation=field<uintptr_t>(s.actor,0x214);
        publish(deliver?Ticket{s,epoch(),e.target,e.proof}:Ticket{});
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}
} // namespace land185

static void land_deliver(const uint32_t* payload,uintptr_t common,bool deliver){
    land185::capture_ticket(payload,common,deliver);
    if(!deliver){++state->shots_canceled;return;}
    const bool previous=land185::delivering;
    land185::delivering=true;
    __try{begin_weapon(payload,common);}
    __finally{land185::delivering=previous;}
}
static bool land_ticket(const uint32_t* payload,uintptr_t common) noexcept {
    using namespace land185;
    if(!payload||!common||!pending(Kind::land_ticket185))return false;
    bool consumed=false;
    __try{
        const auto env=field<uintptr_t>(common,0);
        if(!watching(env)||field<uintptr_t>(env,8)!=common||
           payload[1]!=bits(personal_packet_angle161))return false;
        Subject s;Event e;
        if(!identify(payload[11],s,false)||s.env!=env||!next(s,Kind::land_ticket185,e))return false;
        // Stock commands from the same actor, including matching projectile
        // types, must pass through without stealing a pending private ticket.
        const auto expected=request(s,payload,e.facing!=0);
        if(e.facing>1||e.target!=expected.target||e.source!=expected.source||
           e.proof!=expected.proof||bits(e.target_x)!=payload[2]||bits(e.target_z)!=payload[4])return false;
        if(!pop(s,Kind::land_ticket185,e))return false;
        consumed=true;
        // The delivery decision can race a release or death. Consume that
        // private request but never arm an unowned actor for a later shot.
        const bool armed=e.facing&&playing_actor(s.actor)&&identify(s.actor,s,true);
        publish(armed?Ticket{s,epoch(),e.target,e.proof}:Ticket{});
        if(armed&&!poses(s,payload))fail();
        else if(!armed&&e.facing&&next(s,Kind::land_pose185,e)&&(e.facing&dispatch_pose))fail();
        return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){if(consumed)fail();return consumed;}
}
static void land_pose(uintptr_t actor,LandPose op,unsigned value,unsigned option) noexcept {
    using namespace land185;
    __try{
        if(!actor||actor!=possessed||!capturing(environment))return;
        Subject s;
        if(!identify(actor,s,false)||s.env!=environment)return;
        auto e=make(s,Kind::land_pose185);
        e.target=value;e.source=option;
        e.facing=uint16_t(unsigned(op)|(delivering?dispatch_pose:0));
        e.proof=pose_key(e);
        record(s.env,e);
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}
static bool land_ranged_subject(uintptr_t subject) noexcept {
    if(!formation_member185(subject))return false;
    __try{
        auto human=subject;
        if(field<uintptr_t>(subject,0)==base+0x15e8524){
            if(field<unsigned>(subject,0x6cc)!=1)return false;
            human=field<uintptr_t>(field<uintptr_t>(subject,0x6d0),0);
        }
        return human&&!native_airborne_subject99(human)&&
            personal_weapon_mode(field<unsigned>(human,0x1f0),field<uintptr_t>(human,0x210)!=0)&&
            ranged181::equipped(human,field<uintptr_t>(human,0x214));
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool land_reload_seen(uintptr_t actor) noexcept {
    if(!land_ranged_subject(actor))return false;
    __try{
        const auto env=field<uintptr_t>(actor,0x28),common=field<uintptr_t>(env,8);
        const auto tick=field<unsigned>(common,0x50),generation=epoch();
        static SRWLOCK guard=SRWLOCK_INIT;
        static uintptr_t last_actor;
        static unsigned last_epoch,last_tick;
        AcquireSRWLockExclusive(&guard);
        const bool seen=last_epoch==generation&&last_actor==actor&&last_tick==tick;
        last_tick=tick;last_epoch=generation;last_actor=actor;
        ReleaseSRWLockExclusive(&guard);
        return seen;
    }__except(EXCEPTION_EXECUTE_HANDLER){fail();return false;}
}
static bool land_clock(uintptr_t actor,uintptr_t clip,unsigned frame) noexcept {
    using namespace land185;
    if(!pending(Kind::land_pose185))return false;
    bool claimed=false;
    __try{
        Event e;Subject s;
        if(!identify(actor,s,false)||!watching(s.env)||!next(s,Kind::land_pose185,e))return false;
        if(!clip&&e.facing==unsigned(LandPose::revolver)){
            if(!playing_actor(actor)||!identify(actor,s,true)||!revolver_clock(s,e,claimed)){fail();return false;}
            return true;
        }
        if(e.facing!=unsigned(LandPose::hold))return false;
        const auto active=field<uintptr_t>(actor,0x474);
        if(clip&&(clip!=active||frame<field<unsigned>(actor,0x1d8)))return false;
        if(!active||!valid_pose(e)||!field<uintptr_t>(actor,0x210)||
           field<unsigned>(active,0)!=e.target||field<unsigned>(actor,0x1d8)!=e.source||
           !playing_actor(actor)||!identify(actor,s,true)){fail();return false;}
        if(!clip){
            if(!pop(s,Kind::land_pose185,e))return false;
            field<unsigned>(actor,0x1d4)=e.target;
            field<unsigned>(actor,0x1d0)=0x21;
        }
        return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){fail();return claimed;}
}

namespace land185 {
static void point(Event& e,const float* xyz){
    e.target_x=xyz[0];e.target=bits(xyz[1]);e.target_z=xyz[2];
}
static bool unpack(const Event& e,float (&v)[3]){
    v[0]=e.target_x;v[1]=number(e.target);v[2]=e.target_z;
    for(float c:v)if(!std::isfinite(c)||std::abs(c)>100000.f)return false;
    return true;
}
// Three inseparable records, tied to the exact consumed request. The fields
// are all numbers. Actor, unit, projectile and animation addresses are local.
struct Release {
    Event muzzle{},aim{},end{};
    unsigned proof(const Ticket& t,uintptr_t record,unsigned rounds)const{
        auto h=mix(mix(t.fingerprint,muzzle.actor),muzzle.unit);
        h=mix(h,muzzle.facing);
        // A different pellet count consumes a different number of random
        // draws. A different cylinder skips or schedules a reload.
        h=mix(mix(h,unsigned(native_personal_kind(record))),field<unsigned>(record,0x6c));
        h=mix(mix(h,field<unsigned>(record,0x4c)),field<unsigned>(record,0xa0));
        h=mix(mix(h,revolver_record65(record)?1u:0u),rounds);
        for(auto e:{&muzzle,&aim,&end}){
            h=mix(mix(mix(h,bits(e->target_x)),e->target),bits(e->target_z));
            h=mix(mix(h,e->source),e->proof);
        }
        return h;
    }
    void seal(const Ticket& t,uintptr_t record,unsigned rounds){
        const auto hash=proof(t,record,rounds);
        aim.facing=uint16_t(hash);
        end.facing=uint16_t(hash>>16);
    }
    bool matches(const Ticket& t,uintptr_t record,unsigned rounds)const{
        return muzzle.proof==t.index&&proof(t,record,rounds)==(unsigned(aim.facing)|(unsigned(end.facing)<<16));
    }
};
static bool within_cone(const float* solved,const float* fired,float angle){
    double a=0,b=0,dot=0;
    for(unsigned i=0;i<3;++i){
        a+=double(solved[i])*solved[i];b+=double(fired[i])*fired[i];dot+=double(solved[i])*fired[i];
    }
    return a>1.e-6&&a<=1.e8&&std::abs(a-b)<=a*1.e-4&&
           dot>=(std::cos(double(angle))-1.e-5)*std::sqrt(a*b);
}
static bool fire(const Subject& s,const Ticket& t,const Release& r){
    if(!same(t,s)||!t.epoch)return false;
    const auto env=s.env,actor=s.actor,formation=s.formation;
    const auto horse=field<uintptr_t>(actor,0x210);
    if(r.muzzle.facing!=unsigned(horse!=0)||!personal_weapon_mode(field<unsigned>(actor,0x1f0),horse!=0)||
       native_airborne_subject99(actor)||field<uintptr_t>(actor,0x18)||
       field<uintptr_t>(actor,0x688)||native_recovery103(actor)||!field<uintptr_t>(actor,0x20c))return false;
    // playing_actor already confirmed the recorded mount ID, reciprocal
    // passenger link and both live roster identities at this boundary.

    const auto db=database(env),record=ranged181::equipped(actor,formation);
    if(!record||!db||!field<uintptr_t>(db,0xc)||field<unsigned>(db,8)>4096||
       t.index>=field<unsigned>(db,8)||field<uintptr_t>(field<uintptr_t>(db,0xc),4*t.index)!=record)return false;
    if(!r.matches(t,record,field<unsigned>(actor,0x394)))return false;
    const auto common=field<uintptr_t>(env,8);
    if(!common||field<uintptr_t>(common,0)!=env)return false;
    const auto pool=field<uintptr_t>(common,0xe8),accuracy=field<uintptr_t>(common,0x9c);
    const auto events=field<uintptr_t>(common,0x98),abilities=field<uintptr_t>(formation,0xed4);
    if(!pool||!accuracy||!events||!abilities||!field<uintptr_t>(abilities,4)||
       field<uintptr_t>(pool,0)!=env||field<uintptr_t>(accuracy,0)!=env||
       !field<uintptr_t>(formation,0x2a4)||!field<uintptr_t>(formation,0xb9c))return false;
    const auto launched=field<uintptr_t>(events,0x114);
    if(!launched||!field<uintptr_t>(launched,8))return false;
    const float before=field<float>(formation,0xf78),after=number(r.end.proof);
    const float reload=field<float>(actor,0x390),duration=number(r.end.source);
    if(!std::isfinite(before)||before<1||bits(before)!=r.muzzle.source||
       !std::isfinite(after)||after<0||after>before||!std::isfinite(reload)||reload>0||
       !std::isfinite(duration)||duration<0||duration>300)return false;
    if(before<2.f){
        const auto spent=field<uintptr_t>(events,0x674);
        if(!spent||!field<uintptr_t>(spent,8))return false;
    }
    const auto pellets=field<unsigned>(record,0x4c);
    const auto magazine=revolver_record65(record)?6u:field<unsigned>(record,0xa0);
    const float damage=field<float>(formation,0x164),aux=field<float>(formation,0x170);
    const float nominal=field<float>(record,0x6c),speed=number(r.aim.source),spread=number(r.aim.proof);
    if(!field<uintptr_t>(record,0x24)||!pellets||pellets>128||!magazine||magazine>1024||
       !std::isfinite(damage)||!std::isfinite(aux)||!std::isfinite(nominal)||nominal<=0||nominal>10000||
       !std::isfinite(speed)||speed>nominal||speed<(is_bow_projectile(record)?.35f:1.f)*nominal||
       !std::isfinite(spread)||spread<0||spread>3.141593f)return false;

    float origin[3],sight[3],velocity[3];
    if(!unpack(r.muzzle,origin)||!unpack(r.aim,sight)||!unpack(r.end,velocity))return false;
    // A replay can select a validated personal release, never an arbitrary
    // world-space launcher unrelated to the current soldier.
    for(unsigned i=0;i<3;++i){
        const float p=field<float>(actor,0x48+i*4);
        if(!std::isfinite(p)||std::abs(origin[i]-p)>8.f)return false;
    }
    alignas(16) unsigned char parameters[0x48]{},launch[0x80]{};
    reinterpret_cast<Parameters>(base+0x40ebe0)(parameters,origin,mountedshot87::native_arc(horse!=0),
        reinterpret_cast<void*>(actor),damage,aux,nullptr,nullptr,nullptr);
    parameters[0x44]=personal_direct_projectile(record)?1:0;
    reinterpret_cast<Launch>(base+0x40e9d0)(launch,reinterpret_cast<void*>(common),
        reinterpret_cast<void*>(record),parameters,speed);
    if(!reinterpret_cast<Ballistic>(base+0x420050)(launch,sight))return false;
    accuracy90::Envelope cone{};
    if(!measure_accuracy90(actor,common,record,launch,cone)||!std::isfinite(cone.half_angle)||
       std::abs(cone.half_angle-spread)>1.e-5f||
       !within_cone(reinterpret_cast<const float*>(launch+0x50),velocity,spread))return false;

    // Follow the same order as manual_bow_apply. Let stock advance its RNG
    // exactly once, retaining the recorded in-cone result for the simulation.
    if(!reinterpret_cast<Consume>(base+0x1a9290)(reinterpret_cast<void*>(formation)))return false;
    manual_accuracy(reinterpret_cast<void*>(accuracy),launch,spread);
    memcpy(launch+0x50,velocity,sizeof velocity);
    reinterpret_cast<Register>(base+0x41c760)(reinterpret_cast<void*>(pool),launch);
    using Duration=float(__thiscall*)(void*,void*);
    const auto seconds=reinterpret_cast<Duration>(base+0x3c86e0)(reinterpret_cast<void*>(actor),reinterpret_cast<void*>(record));
    if(!std::isfinite(seconds)||seconds<0||seconds>300)return false;
    schedule_personal_reload65(reinterpret_cast<NativeReloadSchedule65>(base+0x3ea970),actor,record,seconds);
    return bits(field<float>(formation,0xf78))==r.end.proof&&bits(seconds)==r.end.source;
}
} // namespace land185

static void land_fired(uintptr_t actor,uintptr_t formation,uintptr_t env,const uint32_t* payload,
                       float speed,float spread,float before,float after,const float* velocity,float duration,
                       uintptr_t projectile,unsigned rounds) noexcept {
    using namespace land185;
    __try{
        if(!capturing(env))return;
        Subject s;
        if(!identify(actor,s,false)||s.env!=env||s.formation!=formation)return;
        const auto t=read_ticket();
        if(!same(t,s)||t.index!=payload[0])return;
        Release r{make(s,Kind::land_shot185),make(s,Kind::land_aim185),make(s,Kind::land_shot_end185)};
        point(r.muzzle,reinterpret_cast<const float*>(payload+2));
        point(r.aim,reinterpret_cast<const float*>(payload+5));
        point(r.end,velocity);
        r.muzzle.source=bits(before);r.muzzle.proof=t.index;
        r.muzzle.facing=field<uintptr_t>(actor,0x210)?1:0;
        r.aim.source=bits(speed);r.aim.proof=bits(spread);
        r.end.source=bits(duration);r.end.proof=bits(after);
        r.seal(t,projectile,rounds);
        if(record(env,r.muzzle)&&record(env,r.aim))record(env,r.end);
        publish({});
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}
static void land_after_motion185(uintptr_t actor) noexcept {
    using namespace land185;
    if(!pending(Kind::land_pose185)&&!pending(Kind::land_shot185))return;
    __try{
        Subject s;
        if(!identify(actor,s,false)||!watching(s.env))return;
        Event e;
        if(!next(s,Kind::land_pose185,e)&&!next(s,Kind::land_shot185,e))return;
        if(!playing_actor(actor)||!identify(actor,s,true)||!poses(s)){fail();return;}
        Release r;
        if(!pop(s,Kind::land_shot185,r.muzzle))return;
        const auto ticket=read_ticket();
        publish({});
        if(!pop(s,Kind::land_aim185,r.aim)||!pop(s,Kind::land_shot_end185,r.end)||
           !fire(s,ticket,r))fail();
        else land_volley_shot185(actor,s.formation,s.env);
    }__except(EXCEPTION_EXECUTE_HANDLER){fail();}
}
} // namespace replay185
