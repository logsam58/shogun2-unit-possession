// Exercise the production replay hooks against a private engine fixture.
// The motion setter and integrator are original. Geometry and clip providers
// are controlled here, with no dependency on an installed or running game.
#define MOTION181_ENTRY unused_movement181
#include "verify_network_motion181.cpp"

namespace movement185 {
using namespace exactreplay147;
using P=NativeFixture100;
static void __fastcall stance(void* object,void*,unsigned next_mode,unsigned flags,unsigned attached){
    require((flags==1||(!flags&&own_weapon_call))&&!attached,"Unexpected gait mode flags");
    field<unsigned>(uintptr_t(object),0x1f0)=next_mode;
}
struct Rig {
    uintptr_t db[4]{},clips[0x4a3]{},clip[3]{};
    unsigned animation[26]{},track[14]{};
    float root[7]{};
    void bind(uintptr_t actor,unsigned id){
        field<uintptr_t>(actor,0x23c)=uintptr_t(db);
        db[3]=uintptr_t(clips);
        clips[id]=uintptr_t(clip);
        clip[0]=id;
        clip[1]=uintptr_t(animation);
        clip[2]=uintptr_t(track);
        animation[25]=1;
        track[13]=unsigned(uintptr_t(root));
    }
};
static unsigned char firearm[0x200]{};
static void* __fastcall projectile(void*,void*){return firearm;}
static bool __fastcall unlocked(void*,void*,unsigned id){return id==57;}
struct KneelRig:Rig {
    uintptr_t records[4][2]{};
    explicit KneelRig(uintptr_t actor){
        bind(actor,sneak_cycle);
        unsigned i=0;
        for(unsigned id:{106u,127u,132u,138u}){
            records[i][0]=id;records[i][1]=uintptr_t(animation);
            clips[id]=uintptr_t(records[i++]);
        }
        field<unsigned>(actor,0x1f0)=8;
        field<unsigned>(actor,0x1b4)=1;
    }
};
static void admission(P& f){
    Event wall{1,11,7,0,0,0,Kind::insert_member,Boundary::after_unit,1,0,1,1};
    Event sneak{1,11,7,0,0,1,Kind::gait_mode,Boundary::none,concealed_stance,0,0,1};
    Rig rig;
    const auto actor=P::ptr(f.actor);
    field<uintptr_t>(unit,0x14)=environment;
    field<unsigned>(unit,0x384)=1;
    field<uintptr_t>(unit,0x388)=uintptr_t(&actor);
    rig.bind(actor,sneak_cycle);
    field<unsigned>(actor,0x1b4)=1;
    original_change=reinterpret_cast<ChangeState>(&stance);
    require(replay_member185(actor,unit,environment)&&valid_weapon_clip(actor,sneak_cycle),
            "Invalid sneak fixture identity or rig");
    const bool manual=valid(sneak)&&apply_gait148(f.actor.data(),sneak);
    require(valid(wall),"A soldier could not rejoin on a protected wall");
    require(manual&&field<unsigned>(actor,0x1f0)==concealed_stance,"Manual sneak failed outside a forest");
    field<unsigned>(actor,0x1f0)=0;
    sneak.facing=0;
    require(!apply_gait148(f.actor.data(),sneak),"Forest-only gait admitted on open ground");
    field<unsigned>(actor,0x1b4)=forest_terrain;
    require(apply_gait148(f.actor.data(),sneak),"Legacy forest sneak failed");
    sneak.facing=1;sneak.source=concealed_stance;sneak.target=0;
    require(!apply_gait148(f.actor.data(),sneak),"Manual flag altered an unrelated mode");
    field<unsigned>(actor,0x1f0)=0;
    field<uintptr_t>(actor,0x23c)=0;
    field<unsigned>(unit,0x384)=0;
    field<uintptr_t>(unit,0x388)=0;
}
static unsigned insert_flag=99;
static void __fastcall insert(void* object,void*,uintptr_t actor,unsigned flag){
    const auto squad=uintptr_t(object);
    auto& count=field<unsigned>(squad,0x18);
    require(count==0&&!field<uintptr_t>(actor,0x3b4),"Duplicate fixture insertion");
    field<uintptr_t*>(squad,0x1c)[count++]=actor;
    field<uintptr_t>(actor,0x3b4)=squad;
    insert_flag=flag;
}
static void __fastcall remove(void* object,void*,uintptr_t actor){
    const auto squad=uintptr_t(object);
    require(field<unsigned>(squad,0x18)==1&&field<uintptr_t*>(squad,0x1c)[0]==actor,
            "Fixture removal lost its member");
    field<unsigned>(squad,0x18)=0;
    field<uintptr_t>(actor,0x3b4)=0;
}
static void __fastcall animate(void* object,void*,unsigned id,unsigned force,unsigned attached,float speed){
    require(!force&&!attached&&speed==1.f,"Root playback arguments");
    auto actor=uintptr_t(object);
    field<uintptr_t>(actor,0x474)=locomotion_clip62(actor,id);
    field<unsigned>(actor,0x1d4)=id;
}
static void __fastcall classify(void* object,void*){
    auto actor=uintptr_t(object);
    field<unsigned>(actor,0x1d4)=180+field<unsigned>(actor,0x244);
}
static void __fastcall moving(void* object,void*){field<unsigned>(uintptr_t(object),0x1d4)+=3;}
static void __fastcall complete(void* object,void*){
    detour(object,nullptr);
    field<float>(uintptr_t(object),0x1ac)=planar_speed62(uintptr_t(object));
}
static void providers(P& f){
    motion_test181::fixtures(f);
    DWORD old{},ignored{};
    require(VirtualProtect(f.image,0x1580000,PAGE_EXECUTE_READWRITE,&old)!=0,"Private replay providers");
    f.jump(0x1a80a0,reinterpret_cast<void*>(&remove));
    f.jump(0x3e4850,reinterpret_cast<void*>(&classify));
    f.jump(0x3e44f0,reinterpret_cast<void*>(&moving));
    f.jump(0x3ca920,reinterpret_cast<void*>(&motion_test181::idle_stop));
    f.jump(0x14ad40,reinterpret_cast<void*>(&projectile));
    f.jump(0x15c530,reinterpret_cast<void*>(&unlocked));
    require(VirtualProtect(f.image,0x1580000,old,&ignored)!=0,"Restore private replay providers");
    FlushInstructionCache(GetCurrentProcess(),f.image,0x1580000);
    original_motion_complete203=reinterpret_cast<UnitTick130>(&complete);
    original_member_insert130=reinterpret_cast<MemberInsert130>(&insert);
    original_play=reinterpret_cast<PlayAnimation>(&animate);
    original_animation_stop82=reinterpret_cast<RangedAction>(&motion_test181::idle_stop);
    replay147::installed=true;
}
// A fresh native world on each side prevents a successful playback from
// borrowing pointers, input, roster identities or a live possession lease.
struct World:network_fixture181::PoseContext {
    using Bytes=network_fixture181::Bytes;
    Bytes recorder=Bytes(0x40),wire=Bytes(0x28028),squad=Bytes(0x700);
    uintptr_t members[2]{},squads[1]{},people[2]{};
    World(bool riding,unsigned seat,bool playback):PoseContext(riding,seat){
        network181::reset();
        const auto e=P::ptr(env),u=P::ptr(formation),r=P::ptr(person),s=P::ptr(squad);
        field<uintptr_t>(e,0x28248)=0;
        field<unsigned char>(e,0x28254)=playback?1:0;
        field<uintptr_t>(e,0x2825c)=P::ptr(recorder);
        people[0]=r;
        field<unsigned>(u,0x384)=1;
        field<uintptr_t>(u,0x388)=uintptr_t(people);
        field<uintptr_t>(u,0xb9c)=s;
        field<unsigned>(u,0xb8c)=1;
        field<uintptr_t>(u,0xb90)=uintptr_t(squads);
        squads[0]=s;
        field<uintptr_t>(s,0)=base+0x15bb21c;
        field<uintptr_t>(s,4)=e;
        field<unsigned>(s,8)=3;
        field<uintptr_t>(s,0x510)=u;
        field<uintptr_t>(s,0x1c)=uintptr_t(members);
        members[0]=body();
        field<unsigned>(s,0x18)=1;
        field<uintptr_t>(body(),0x3b4)=s;
        possession_lease.release();
        state->mode=playback?IDLE:POSSESSED;
        state->heartbeat=GetTickCount64();
        state->input=playback?LEFT|RUN:FORWARD;
        environment=playback?0:e;
        unit=playback?0:u;
        possessed=playback?0:r;
        if(!playback&&mounted)possession_lease.identity.mount=body();
    }
    void begin(unsigned number,const std::vector<Event>& events={}){
        const auto e=P::ptr(env);
        field<unsigned>(e,0x282bc)=number-1;
        field<unsigned>(P::ptr(recorder),0x14)=number-1;
        std::fill(wire.begin(),wire.end(),uint8_t(0));
        unsigned used=0;
        for(auto event:events)if(event.tick==number){
            unsigned char bytes[frame_size];
            require(encode(bytes,event)&&used+frame_size<=queue_limit,"Replay event did not encode");
            std::memcpy(wire.data()+4+used,bytes,frame_size);
            used+=frame_size;
        }
        if(used){
            store<uint32_t>(wire.data()+0x28024,1);
            store<uint32_t>(wire.data()+4+0x5000,used);
        }
        replay147::start_tick(e,wire.data());
        field<unsigned>(e,0x282bc)=number;
        require(!replay147::playback_failed,"Missed an earlier playback callback");
    }
    void scope(){
        replay147::actor_scope={body(),replay147::clock_actor(body(),false)};
        require(replay147::actor_scope.occurrence!=0,"Missing live actor occurrence");
    }
};
static void movement(bool mounted,unsigned seat){
    World live(mounted,seat,false);
    const auto actor=live.body();
    std::array<uint32_t,4> proof{},pose{};
    for(unsigned tick=1;tick<=4;++tick){
        live.begin(tick);live.scope();
        const bool stop=!mounted&&tick==3;
        if(stop)stop_horizontal_motion185(actor);
        const Intent intent{stop?0.f:.025f,stop?0.f:.1f,short(50*tick)};
        require(issue_native_intent(actor,intent,field<unsigned short>(actor,0x64)),"Original intent rejected");
        reinterpret_cast<Motion>(base+0x367600)(reinterpret_cast<void*>(actor));
        replay147::finish_live_motion(actor);
        field<float>(actor,0x1ac)=planar_speed62(actor);
        const bool travel=field<float>(actor,0x1ac)>=.01f;
        classify_native_gait203(reinterpret_cast<void*>(actor),tick%2,travel);
        proof[tick-1]=replay147::motion_proof(actor);
        pose[tick-1]=gait_proof148(actor);
        record_gait148(actor,Kind::gait_pose,tick%2,travel,pose[tick-1]);
        replay147::actor_scope={};
    }
    const auto events=replay147::captured;
    require(!replay147::capture_failed&&events.size()==(mounted?8u:9u),"Movement capture incomplete");
    require(events.front().kind==(mounted?Kind::mounted_motion185:Kind::motion)&&
            events.front().actor==(mounted?live.horse_id:live.person_id)&&
            (!mounted||events.front().source==live.person_id),"Wrong motion body or rider");
    World watch(mounted,seat,true);
    const auto subject=watch.body();
    for(unsigned tick=1;tick<=4;++tick){
        watch.begin(tick,events);
        require(replay147::actor_in_playback(subject),"Missing playback actor");
        if(mounted)require(!replay147::actor_in_playback(P::ptr(watch.person)),"Motion directly targeted a passenger");
        motion_complete203(reinterpret_cast<void*>(subject),nullptr);
        require(!replay147::playback_failed&&proof[tick-1]==replay147::motion_proof(subject)&&
                pose[tick-1]==gait_proof148(subject),"Motion or gait divergence on tick "+std::to_string(tick));
    }
    watch.begin(5);
    if(mounted){
        World wrong(true,seat,true);
        wrong.begin(1,events);
        ++field<unsigned>(P::ptr(wrong.person),0x1c8);
        replay147::actor_scope={wrong.body(),replay147::clock_actor(wrong.body(),true)};
        replay147::play_motion(wrong.body());
        replay147::actor_scope={};
        require(replay147::playback_failed&&!field<unsigned char>(wrong.body(),0x198),
                "A replacement rider received a recorded motion");
    }
}
static void rejoin(bool wall,bool mounted){
    World live(mounted,1,false);
    const auto actor=live.body(),s=P::ptr(live.squad);
    live.begin(1);
    replay_unit_scope148(unit,false,replay_clock_unit148(unit));
    record_formation148(actor,Kind::detach_begin);
    record_formation148(actor,Kind::remove_member,capture_squad148(unit,environment,s));
    remove(reinterpret_cast<void*>(s),nullptr,actor);
    replay_unit_scope148(0,false,0);
    live.begin(2);
    replay_unit_scope148(unit,true,replay_clock_unit148(unit));
    field<unsigned char>(unit,0xfac)=wall?1:0;
    Detached130 detached{environment,0,unit,actor,field<uintptr_t>(actor,0x20c),s,
                         field<unsigned>(unit,4),field<unsigned>(actor,0x1c8),1};
    require(restore_member130(detached,unit)&&insert_flag==unsigned(!wall),"Native release lost its wall flag");
    record_formation148(actor,Kind::detach_end);
    replay_unit_scope148(0,false,0);
    const auto events=replay147::captured;
    require(!replay147::capture_failed&&events.size()==4&&events[2].kind==Kind::insert_member&&
            events[2].facing==unsigned(!wall),"Incomplete squad capture");
    World watch(mounted,1,true);
    const auto subject=watch.body(),owner=P::ptr(watch.formation);
    insert_flag=99;
    watch.begin(1,events);
    require(replay148::find_soldier(owner,P::ptr(watch.env),0)==subject,"Serial zero missing from master roster");
    replay_apply_unit148(owner,false,replay_clock_unit148(owner));
    require(!replay147::playback_failed&&!field<uintptr_t>(subject,0x3b4)&&replay_detached148(subject)&&
            detached_actor_live130(subject),
            "Detached actor was pulled back into formation");
    ++field<uint32_t>(subject,0x1c8);
    require(!replay_detached148(subject),"Recycled pointer inherited an exemption");
    --field<uint32_t>(subject,0x1c8);
    watch.begin(2,events);
    field<unsigned char>(owner,0xfac)=wall?1:0;
    const auto call=replay_clock_unit148(owner);
    replay_apply_unit148(owner,false,call);
    require(replay_detached148(subject)&&insert_flag==99,"Rejoin crossed the before-unit boundary");
    replay_apply_unit148(owner,true,call);
    require(!replay147::playback_failed&&!replay_detached148(subject)&&!detached_actor_live130(subject)&&
            field<uintptr_t>(subject,0x3b4)==P::ptr(watch.squad)&&
            squad_matches130(P::ptr(watch.squad),subject)==1&&insert_flag==unsigned(!wall),
            "Wrong member, squad or task policy after replayed return");
    watch.begin(3);
}
static void posture(){
    World live(false,1,false);
    field<unsigned>(uintptr_t(firearm),0)=60;
    field<unsigned>(uintptr_t(firearm),0x60)=100;
    field<float>(uintptr_t(firearm),0x6c)=200.f;
    field<unsigned>(unit,0xf7c)=10;
    KneelRig live_rig(possessed);
    state->lease_generation=74;
    state->input=0;
    equipment_requests81={74,0,0,true};
    live.begin(1);live.scope();
    require(equipment_prepare_motion81()&&field<unsigned>(possessed,0x1f0)==9,"Live kneel failed");
    stop_horizontal_motion185(possessed);
    live.begin(2);live.scope();
    state->input=LEFT|RUN;
    require(!equipment_prepare_motion81()&&personal_sneak173()&&field<unsigned>(possessed,0x1f0)==8,
            "Moving failed to release a stationary stance");
    change_foot_gait148(live.person.data(),concealed_stance,true);
    replay147::actor_scope={};
    const auto trace=replay147::captured;
    require(trace.size()==4&&trace[0].kind==Kind::gait_stance185&&trace[0].source==8&&trace[0].target==9&&
            trace[1].kind==Kind::gait_stop185&&trace[2].kind==Kind::gait_stance185&&trace[2].source==9&&
            trace[2].target==8&&trace[3].kind==Kind::gait_mode&&trace[3].facing==1,"Wrong gait event order");
    World watch(false,1,true);
    KneelRig watch_rig(watch.body());
    equipment_requests81={};
    for(unsigned tick:{1u,2u}){
        watch.begin(tick,trace);
        const auto occurrence=replay147::clock_actor(watch.body(),true);
        replay_gait148(watch.person.data(),occurrence,Boundary::before_motion);
        require(!replay147::playback_failed&&field<unsigned>(watch.body(),0x1f0)==(tick==1?9u:8u)&&
                !own_weapon_call,"Kneel transition lost its timing or owner");
        replay_gait148(watch.person.data(),occurrence);
    }
    watch.begin(3);
    require(field<unsigned>(watch.body(),0x1f0)==concealed_stance,"Stationary-to-moving crouch diverged");
}
static void roots(){
    World horse(true,0,true);
    const auto mount=horse.body(),rider=P::ptr(horse.person),owner=P::ptr(horse.formation),env=P::ptr(horse.env);
    uintptr_t resolved=0;
    require(replay_member185(mount,owner,env,&resolved)&&resolved==rider,"Rider-only roster rejected");
    uintptr_t links[2]={0,rider};
    field<uintptr_t>(mount,0x6d0)=uintptr_t(links);
    field<unsigned>(mount,0x6cc)=2;
    require(replay_member185(mount,owner,env,&resolved)&&resolved==rider,"Empty passenger slot rejected");
    links[0]=rider;
    require(!replay_member185(mount,owner,env,&resolved),"Duplicate passenger link");
    links[0]=0;
    field<uintptr_t>(env,0x28248)=env;
    require(!replay_member185(mount,owner,env),"Online replay gained movement authority");
    field<uintptr_t>(env,0x28248)=0;
    field<unsigned>(rider,0x1f0)=29;
    Event raised{1,horse.horse_id,7,0,0,1,Kind::gait_stance185,Boundary::before_motion,30,29,horse.person_id,1};
    ++raised.proof;
    require(!apply_gait148(horse.horse.data(),raised),"Foreign rider acquired an equipment transition");
    --raised.proof;
    require(valid(raised)&&apply_gait148(horse.horse.data(),raised)&&field<unsigned>(rider,0x1f0)==30&&
            !field<unsigned>(mount,0x1f0)&&!own_weapon_call,"Mounted stance changed the wrong body");
    Rig rig;
    for(auto slot:{16u,30u,35u,40u,45u}){
        rig.bind(mount,slot);
        Event e{1,horse.horse_id,7,0,0,1,Kind::gait_horse185,Boundary::none,slot,horse.person_id,0,1};
        require(valid(e)&&apply_gait148(horse.horse.data(),e)&&field<unsigned>(mount,0x1d4)==slot,
                "Horse did not use the recorded stop or reverse clip");
        e.facing=0;++e.source;
        require(!apply_gait148(horse.horse.data(),e)&&field<uintptr_t>(mount,0x474),"Foreign rider ended a clip");
        --e.source;
        require(apply_gait148(horse.horse.data(),e)&&!field<uintptr_t>(mount,0x474),"Horse clip did not release");
    }
    rig.bind(rider,141);
    animate(horse.person.data(),nullptr,141,0,0,1.f);
    Event idle{1,horse.horse_id,7,0,0,1,Kind::gait_cancel_idle,Boundary::before_motion,141,horse.person_id,0,1};
    require(valid(idle)&&apply_gait148(horse.horse.data(),idle)&&!field<uintptr_t>(rider,0x474),
            "Rider retained a standing idle");
    World foot(false,0,true);
    const auto person=foot.body();
    field<unsigned>(person,0x1f0)=8;
    rig.bind(person,131);
    animate(foot.person.data(),nullptr,131,0,0,1.f);
    Event lower{1,foot.person_id,7,0,0,2,Kind::gait_cancel_idle,Boundary::none,131,8,gait_proof148(person),1};
    rig.bind(person,431);
    animate(foot.person.data(),nullptr,431,0,0,1.f);
    require(!apply_gait148(foot.person.data(),lower)&&field<uintptr_t>(person,0x474),
            "A recorded aim release interrupted a different clip");
    rig.bind(person,131);
    animate(foot.person.data(),nullptr,131,0,0,1.f);
    ++lower.proof;
    require(!apply_gait148(foot.person.data(),lower)&&field<uintptr_t>(person,0x474),
            "A mismatched gait interrupted a weapon pose");
    --lower.proof;
    require(valid(lower)&&apply_gait148(foot.person.data(),lower)&&!field<uintptr_t>(person,0x474),
            "Verified lowering clip prevented movement");
    field<unsigned>(person,0x1f0)=0;
    for(unsigned slot=110;slot<=113;++slot){
        rig.bind(person,slot);
        rig.root[4]=slot==112?-.2f:slot==113?.2f:0;
        rig.root[6]=slot==110?.2f:slot==111?-.2f:0;
        Event e{1,foot.person_id,7,0,0,1,Kind::gait_step185,Boundary::before_motion,slot,0,0,1};
        require(valid(e)&&apply_gait148(foot.person.data(),e),"Authored step rejected");
        e.facing=0;
        require(apply_gait148(foot.person.data(),e)&&!field<uintptr_t>(person,0x474),"Authored step did not release");
        e.facing=1;
        rig.root[4]=rig.root[6]=0;
        require(!apply_gait148(foot.person.data(),e),"Stationary clip acquired movement");
    }
    for(auto offset:horizontal185)field<float>(person,offset)=2.f;
    field<float>(person,0x90)=4.f;
    const auto before=replay147::motion_proof(person);
    Event stop{1,foot.person_id,7,0,0,0,Kind::gait_stop185,Boundary::before_motion,before,0,1,1};
    require(!apply_gait148(foot.person.data(),stop)&&before==replay147::motion_proof(person),
            "Bad stop proof changed the soldier");
    for(auto offset:horizontal185)require(field<float>(person,offset)==2.f,"Failed stop changed horizontal intent");
    stop_horizontal_motion185(person);
    require(field<float>(person,0x90)==4.f,"Crouch stop altered vertical velocity");
}
}
int main(int argc,char** argv){
    SetUnhandledExceptionFilter(&fault100);
    try{
        const std::string profile=argc==2?argv[1]:"stock";
        require(argc<=2&&(profile=="stock"||profile=="reviewed"),"Supply stock or reviewed");
        NativeFixture100 f(profile=="stock"?EXPECTED_HASH:engine170::bugfix_sha);
        movement185::admission(f);
        movement185::providers(f);
        for(bool mounted:{false,true})for(unsigned seat:{0u,1u})movement185::movement(mounted,seat);
        movement185::rejoin(false,false);
        movement185::rejoin(true,false);
        movement185::rejoin(false,true);
        movement185::posture();
        movement185::roots();
        std::cout<<"PASS replay movement 185 "<<profile<<'\n';
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
