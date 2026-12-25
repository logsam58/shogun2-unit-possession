// Isolated local eye fixture. Reuse the two-seat native writer and actual
// camera matrix/refresh. Geometry, roster and input are offline providers.
#define S2UP_REPLAY_RANGED_FIXTURE185
#include "verify_network_ranged181.cpp"

namespace view_test189 {
using namespace shot_test181;
static unsigned queries,freed,checks,poses;
static bool blocked;
static float obstacle[7]{};
static void __fastcall sweep(void*,void*,void* result,const void* segment,unsigned mode,unsigned sorted,
                             unsigned mask,unsigned){
    require(mode==0&&sorted==1&&mask==0x303,"Camera query contract");
    ++queries;
    if(!blocked)return;
    auto src=static_cast<const float*>(segment);
    auto out=static_cast<unsigned*>(result);
    out[0]=out[1]=1;out[2]=unsigned(obstacle);
    for(unsigned i=0;i<3;++i)obstacle[i+1]=(src[i+1]+src[i+4])*.5f;
}
static void __cdecl sort(void*,void*,unsigned,unsigned){}
static void __cdecl release(void* ptr){require(ptr==obstacle,"Probe cleanup");++freed;}

// The first reflected pose can arrive several command batches later. Exercise
// both end-to-end camera views with actual writes, real moving eye transforms,
// and the final shoulder step. The battle, timing and geometry remain fixtures.
static unsigned samples190,starts190,turns190,stops190,reverse190,guard190;
static void response190(World& w,unsigned seat,bool mounted){
    auto& view=network181::published;
    auto& row=view.world.players[seat];
    auto& writer=network181::sender;
    const auto original=row;
    const auto body=row.locomotion,cam=P::ptr(w.fixture.camera);
    const auto old_step=network_motion181::step_seconds190();
    const auto old_x=field<float>(body,0x48),old_z=field<float>(body,0x50);
    const auto old_vx=field<float>(body,0x8c),old_vz=field<float>(body,0x94);
    const auto old_heading=field<unsigned short>(body,0x64);
    const float speed=mounted?7.f:3.2f,cap=mounted?.55f:.32f;
    const unsigned gap=seat?5u:11u;
    uint64_t now=5000;
    unsigned first=500;
    const auto begin=[&](bool early,unsigned heading=0){
        first+=100;now+=500;
        network_view189::lead={};
        network_view189::entry={};
        writer.begun=writer.have_pose=false;
        row=early?coop181::Actor{}:original;
        if(!early){row.controls=0;row.flags=0;row.delivery_ticks=gap;}
        w.fixture.clear_queue();
        field<float>(body,0x48)=3;field<float>(body,0x50)=7;
        field<float>(body,0x8c)=field<float>(body,0x94)=0;
        field<unsigned short>(body,0x64)=static_cast<unsigned short>(heading);
        state->yaw=mounted?mountedlook85::heading(heading)+.55f:0.f;
        state->pitch=.11f;
    };
    const auto send=[&](unsigned tick,unsigned keys){
        field<unsigned>(w.battle,0x282bc)=field<unsigned>(w.common,0x50)=view.tick=view.world.tick=first+tick;
        if(row.person)row.pose_tick=row.lease.refreshed=view.tick;
        state->input=keys;
        network181::outgoing(false,keys);
        require(writer.begun&&writer.have_pose&&writer.last_controls==keys,"Missing local preview input");
    };
    const auto frame=[&](unsigned ms){
        now+=ms;
        state->heartbeat=GetTickCount64();
        const float pose[12]={1,0,0,field<float>(body,0x48),0,1,0,2,0,0,1,field<float>(body,0x50)};
        const auto refresh=[&](){
            original_matrix(reinterpret_cast<void*>(cam),pose);
            remember_native_eye78(cam);adjust_eye(cam);
        };
        refresh();view_camera152(cam);
        const float x=field<float>(cam,8),z=field<float>(cam,0x10);
        const float dx=field<float>(cam,0x14)-x,dz=field<float>(cam,0x1c)-z;
        refresh();
        const float yaw=state->yaw,pitch=state->pitch;
        const auto snapshot=view.world;const auto person=w.fixture.actor;
        unsigned char prior[0x700]{};
        std::memcpy(prior,reinterpret_cast<const void*>(body),sizeof prior);
        const auto serial=writer.serial;
        const bool changed=network_view189::preview(cam,now);
        view_camera152(cam);
        const float ex=field<float>(cam,8),ez=field<float>(cam,0x10);
        require(std::abs(field<float>(cam,0x14)-ex-dx)<.0001f&&
                std::abs(field<float>(cam,0x1c)-ez-dz)<.0001f&&yaw==state->yaw&&pitch==state->pitch,
                "Preview steered the view or changed the final crosshair direction");
        require(writer.serial==serial&&!std::memcmp(prior,reinterpret_cast<const void*>(body),sizeof prior)&&
                w.fixture.actor==person&&!std::memcmp(&view.world,&snapshot,sizeof snapshot),
                "Preview changed a command, soldier, mount or published world");
        const float length=std::hypot(ex-x,ez-z);
        require(length<=cap+.0002f&&(changed?length>.001f:length<.0002f),"Final camera outside preview bounds");
        ++samples190;
        return Intent{ex-x,ez-z,0};
    };
    for(float step:{.05f,.1f})for(bool third:{false,true}){
        field<float>(base,0x15b2448)=step;
        third_person152=third;
        const unsigned tick_ms=step<.1f?50u:100u;
        begin(true);
        send(0,FORWARD|RUN);frame(0);
        require(frame(16).z>.003f&&!row.person,"No first response before Begin echo");
        for(unsigned t:{5u,10u,13u}){
            send(t,FORWARD|RUN);
            require(writer.first_begin_tick==first&&writer.begin_tick==(t>12?first+t:first),
                    "Premature retry, missing retry or replaced initial timestamp");
            const auto delayed=frame(16);
            if(t>12)require(!delayed.z&&!network_view189::lead.body,"Extended unconfirmed possession");
        }
        ++starts190;
        begin(true);send(0,FORWARD);frame(0);
        row=original;row.controls=FORWARD;send(1,FORWARD);frame(16);
        row={};send(2,FORWARD);
        require(!frame(16).z&&!network_view189::lead.body,"Missing confirmed owner treated as a new Begin");
        ++guard190;
        begin(true);send(0,FORWARD);view.world.players[1-seat]=original;
        require(!frame(16).z&&!network_view189::lead.body,"Second slot conflict");
        view.world.players[1-seat]={};
        require(!frame(16).z&&!network_view189::lead.body,"Conflicted lease reopened");
        ++guard190;
        for(bool ending:{false,true}){
            begin(true);send(0,FORWARD);frame(0);
            if(ending)state->stop=1;else state->release=1;
            require(!frame(16).z&&!network_view189::lead.body,"Cancelled entry still showed a step");
            state->stop=state->release=0;
            ++guard190;
        }
        begin(true);send(0,FORWARD);frame(0);++view.epoch;
        require(!frame(16).z&&!network_view189::lead.body,"Stale session showed an early step");
        --view.epoch;
        require(!frame(16).z&&!network_view189::lead.body,"Prior session reopened a lost seat");
        ++guard190;
        begin(true);send(0,FORWARD);frame(0);
        const auto owner=P::ptr(w.battle_session)+0x58ef4+seat*0xf8;
        field<unsigned>(owner,0x9c)=0;
        require(!frame(16).z&&!network_view189::lead.body,"Lost holder showed an early step");
        field<unsigned>(owner,0x9c)=1;
        require(!frame(16).z&&!network_view189::lead.body,"Transferred seat reused an old offer");
        ++guard190;
        begin(false);send(0,FORWARD);frame(0);frame(16);
        for(unsigned ms:{230u,16u,16u,250u,400u})
            require(!frame(ms).z,"Stalled tick restarted camera preview");
        send(1,FORWARD);frame(16);
        require(frame(16).z>0,"Resuming game did not re-arm the view");
        field<float>(base,0x15b2448)=0;
        require(!frame(16).z&&!network_view189::lead.body,"Paused clock retained a preview");
        field<float>(base,0x15b2448)=step;
        ++guard190;

        begin(false);
        float at_160=0,last=0;
        for(unsigned ms=0;ms<gap*tick_ms;ms+=16){
            send(ms/tick_ms,FORWARD|RUN);
            const float current=frame(ms?16:0).z;
            require(current+.0001f>=last,"View reversed while still waiting");
            if(ms==160)at_160=current;
            last=current;
        }
        require(at_160>.001f&&last>at_160+.01f,"Local motion stalled after 130 ms");
        row.controls=FORWARD|RUN;
        for(unsigned i=0;i<21;++i){
            send(gap+16*i/tick_ms,FORWARD|RUN);
            const auto current=frame(16);
            require(current.z<=last+.0001f,"View led again on acknowledgement");
            last=current.z;
        }
        require(!last,"Acknowledged eye retains a permanent offset");
        ++starts190;
        field<float>(body,0x94)=speed;
        for(unsigned i=0;i<6;++i){
            send(gap+(336+i*16)/tick_ms,0);
            field<float>(body,0x50)+=.016f*speed;
            const auto current=frame(16);
            require(current.z<0&&current.z-last>=-.016f*speed&&current.z<=last+.0001f,
                    "Moving stop had no response or reversed the eye");
            last=current.z;
        }
        field<float>(body,0x94)=0;row.controls=0;
        for(unsigned i=0;i<12;++i){
            send(gap+(432+i*16)/tick_ms,0);
            last=frame(16).z;
        }
        require(!last,"Stop failed to settle");
        ++stops190;
        begin(false);row.controls=FORWARD;send(0,FORWARD);frame(0);
        send(1,0);require(!frame(16).z,"Stationary body invented a reverse step");
        send(2,BACKWARD);
        require(frame(16).z<0,"No reverse response");
        ++reverse190;
        if(mounted){
            for(unsigned heading:{0u,16384u})for(unsigned steer:{unsigned(LEFT),unsigned(RIGHT),
                 unsigned(TURN_LEFT),unsigned(TURN_RIGHT),unsigned(FORWARD|LEFT),unsigned(FORWARD|RIGHT)}){
                begin(false,heading);send(0,steer);frame(0);
                const auto d=frame(16);
                const float right=heading?-d.z:d.x;
                require((steer&(RIGHT|TURN_RIGHT))?right>0:right<0,"Turn follows the mouse instead of horse bearing");
                if(!(steer&FORWARD))
                    require(std::abs(heading?d.x:d.z)<.0001f,"Turning in place implied forward motion");
                ++turns190;
            }
        }
    }
    field<float>(base,0x15b2448)=old_step;
    field<float>(body,0x48)=old_x;field<float>(body,0x50)=old_z;
    field<float>(body,0x8c)=old_vx;field<float>(body,0x94)=old_vz;
    field<unsigned short>(body,0x64)=old_heading;
    row=original;network_view189::lead={};network_view189::entry={};
}

static void camera(World& w,unsigned seat,bool mounted){
    auto& v=network181::published;
    auto& writer=network181::sender;
    auto cam=P::ptr(w.fixture.camera);
    network_view189::lead={};
    const auto session=P::ptr(w.battle_session),roster=session+0x58ef4;
    unsigned map[2]{seat,1-seat},local=41+seat;
    field<uintptr_t>(session,0x2be50)=uintptr_t(&local);
    field<uintptr_t>(w.battle,0x281e4)=uintptr_t(map);
    field<unsigned char>(roster,0xf4)=1;
    field<unsigned char>(roster+0xf8,0xf4)=0x10;
    field<unsigned>(roster,8)=41;field<unsigned>(roster+0xf8,8)=42;
    network_session181=session;network_slot181=seat;
    const auto owner=roster+seat*0xf8;
    field<unsigned>(roster+(1-seat)*0xf8,0x9c)=0;
    field<unsigned>(owner,0x98)=field<unsigned>(owner,0x9c)=1;
    field<uintptr_t>(owner,0xa0)=P::ptr(w.holder);
    v={};writer={};
    v.battle=writer.battle=coop_native_route::current_battle();
    v.mask=v.world.mask=writer.mask=3;
    v.tick=v.world.tick=100;v.digest=v.world.cohort=55;
    v.build=189;v.world.battle=w.battle;v.world.common=w.common;
    writer.slot=seat;writer.nonce=7;
    state->mode=POSSESSED;state->ready=1;state->aiming=state->aim_pose=0;
    state->lease_generation=possession_lease.generation;
    state->actor_id=possession_lease.identity.actor_id;state->unit_id=7;
    state->yaw=0;state->pitch=0;state->input=FORWARD|RUN;
    auto& actor=v.world.players[seat];
    actor.person=w.soldier;actor.formation=w.formation;
    const auto horse=possession_lease.identity.mount;
    require(mounted==bool(horse),"Mounted camera binding");
    const auto body=actor.locomotion=mounted?horse:w.soldier;
    actor.pose_tick=100;
    actor.lease={state->actor_id,7,state->lease_generation,possession_lease.identity.mount_id,100};
    const auto config=field<uintptr_t>(body,0x20c);
    field<float>(w.formation,0x22c)=field<float>(base,0x18d1c80+0x5c)=field<float>(base,0x18d1ce0+0x5c)=1;
    field<float>(config,0x1c)=1.7f;field<float>(config,0x20)=mounted?7.f:3.2f;field<float>(config,0x6c)=1.f;
    network181::index_subjects189(v.world);InterlockedExchange(&network181::has_players,1);
    require(network_play181()&&network_owner181()&&network_motion181::live(v.world,actor,seat),
            "Checked local, holder, transport, formation and lease");
    w.fixture.clear_queue();
    auto clock=[&](unsigned tick){
        field<unsigned>(w.battle,0x282bc)=field<unsigned>(w.common,0x50)=v.tick=v.world.tick=tick;
    };
    // Same-tick message pumping must neither amplify held input nor skip an
    // unchanged WASD sample on the next source tick.
    for(unsigned tick=100;tick<=102;++tick){
        clock(tick);
        for(int i=0;i<4;++i)network181::outgoing(false,FORWARD|RUN);
    }
    unsigned packets=0;
    require(coop181::visit(w.fixture.queue.data()+4,field<unsigned>(P::ptr(w.fixture.queue)+4,QUEUE_CAPACITY),
        [&](const coop181::Action& a){
            if(a.kind==coop181::Kind::Pose){
                require(a.tick==100+packets&&a.data[0]==(FORWARD|RUN)&&a.data[3]==coop181::TimedTravel,
                        "Incorrect timed pose");
                ++packets;
            }
        })&&packets==3,"Expected three steps from twelve polls");
    poses+=packets;
    state->heartbeat=GetTickCount64();
    original_matrix=reinterpret_cast<Matrix>(base+0x134fad0);
    const float affine[12]={1,0,0,3,0,1,0,2,0,0,1,7};
    uint64_t time=1000;
    const auto reset=[&](){
        original_matrix(reinterpret_cast<void*>(cam),affine);
        remember_native_eye78(cam);adjust_eye(cam);
    };
    const auto person=w.fixture.actor;
    const auto copy=v.world;
    bool saw=false;
    view_prepare152();third_person152=0;
    for(unsigned i=0;i<12;++i,time+=16){
        reset();
        const auto start_x=field<float>(cam,8),start_z=field<float>(cam,0x10);
        const auto yaw=state->yaw,pitch=state->pitch;
        const bool moved=network_view189::preview(cam,time);
        const auto dx=field<float>(cam,8)-start_x,dz=field<float>(cam,0x10)-start_z;
        require(std::abs(dx)<.0001f&&dz>=0&&dz<=(mounted?.551f:.321f),"Excess camera displacement");
        require(yaw==state->yaw&&pitch==state->pitch&&person==w.fixture.actor&&
                !std::memcmp(&copy,&v.world,sizeof copy),"Local motion fed back into the battle or mouse");
        if(i==1)require(moved&&dz>.01f,"No local response before the first echo");
        saw|=moved;
        ++checks;
    }
    require(saw,"Missing anticipation");
    // Cover both collision and actuator cancellation with no other frame
    // modifying the input. A blocked ray never gets applied, even briefly.
    reset();blocked=true;
    const auto z=field<float>(cam,0x10);
    require(!network_view189::preview(cam,time)&&field<float>(cam,0x10)==z,"Camera crossed obstacle");
    blocked=false;
    clock(103);
    auto guard=[&](){
        reset();
        require(!network_view189::preview(cam,time+=5)&&!network_view189::lead.body,
                "Invalid camera lead retained");++checks;
    };
    state->aiming=1;guard();state->aiming=0;
    state->weapon_phase=WEAPON_RELOAD;guard();state->weapon_phase=WEAPON_IDLE;
    network181::display(state->lease_generation,1);guard();network181::display(0,0);
    command_placing100=1;guard();command_placing100=0;
    orbit_held154=true;guard();orbit_held154=false;
    ++actor.lease.generation;guard();--actor.lease.generation;
    ++v.epoch;guard();--v.epoch;
    field<unsigned>(owner,0x9c)=0;guard();field<unsigned>(owner,0x9c)=1;
    field<uintptr_t>(body,0x688)=w.soldier;guard();field<uintptr_t>(body,0x688)=0;
    actor.pose_tick=1;guard();actor.pose_tick=100;
    network181::outgoing(true,FORWARD|RUN);guard();
    network181::outgoing(false,FORWARD,true);guard();
    network181::outgoing(false,FORWARD|RUN);
    third_person152=1;
    for(int i=0;i<5;++i){
        reset();const bool moved=network_view189::preview(cam,time+=16);
        if(i)require(moved,"Third-person local response missing");
        view_camera152(cam);++checks;
    }
    actor.controls=FORWARD|RUN;
    for(unsigned i=0;i<25;++i){
        if(i%5==0){
            clock(104+i/5);actor.pose_tick=v.tick;
            network181::outgoing(false,FORWARD|RUN);
        }
        reset();
        const bool moved=network_view189::preview(cam,time+=16);
        if(i==24)require(!moved&&network_view189::lead.body==body,"Acknowledged eye drifted");
        ++checks;
    }
    network181::outgoing(false,LEFT);
    if(!mounted){
        reset();network_view189::preview(cam,time+=16);
        reset();require(network_view189::preview(cam,time+=16)&&network_view189::lead.x<0,"Missing strafe");
    }
    reset();
    require(!network_view189::preview(cam,time+=230),"Paused camera moved");
    response190(w,seat,mounted);
    writer={};v={};network181::index_subjects189(v.world);InterlockedExchange(&network181::has_players,0);
}
static void run(const char* profile){
    World world(profile);
    world.provide(0x36e8f0,reinterpret_cast<void*>(&sweep));
    world.provide(0x101a80,reinterpret_cast<void*>(&sort));
    world.provide(0xf04d0,reinterpret_cast<void*>(&release));
    input_window=CreateWindowExW(0,L"STATIC",L"Shared view fixture",0,0,0,0,0,
                                  HWND_MESSAGE,nullptr,GetModuleHandleW(nullptr),nullptr);
    require(input_window!=nullptr,"Message-only owner fixture");
    for(bool riding:{false,true}){
        if(riding)world.seat(true);
        for(unsigned seat:{0u,1u})camera(world,seat,riding);
    }
    require(starts190==32&&turns190==96&&stops190==16&&reverse190==16&&guard190==112,"Incomplete camera paths");
    std::cout<<"PASS "<<samples190<<" final eye samples, "<<starts190<<" delayed starts, "<<turns190
             <<" mounted turns, "<<stops190<<" stops, "<<reverse190<<" reversals, "<<guard190
             <<" owner and pause guard cases, 50/100 ms ticks and both views.\n";
    DestroyWindow(input_window);input_window=nullptr;
    require(freed==4&&poses==12,"Input and collision coverage");
}
} // namespace view_test189
int main(int argc,char** argv){
    SetUnhandledExceptionFilter(&fault100);
    try{
        const std::string profile=argc==2?argv[1]:"stock";
        require(profile=="stock"||profile=="reviewed","Supply stock or reviewed");
        view_test189::run(profile=="stock"?EXPECTED_HASH:engine170::bugfix_sha);
        std::cout<<"PASS "<<profile<<" "<<view_test189::checks<<" local camera checks, "
                 <<view_test189::queries<<" world probes, "
                 <<view_test189::poses<<" timed poses, first and third person, both seats on foot and horseback.\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
