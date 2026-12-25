// Isolated native images. Camera projection, hit lists, permission-owner UI and
// window are fixture inputs. Entry, rider transitions, roster authority, protocol
// decoding, path advancement, direction and the release guards are production.
#include <windows.h>
static bool show_cursor181=true;
static BOOL WINAPI cursor181(PCURSORINFO out){
    out->flags=show_cursor181?CURSOR_SHOWING:0;
    out->hCursor=reinterpret_cast<HCURSOR>(1);
    return TRUE;
}
#define GetCursorInfo cursor181
#define main other_commands181
#include "verify_native_commands100.cpp"
#undef main
#undef GetCursorInfo
#include "network_play_fixture181.h"
#include "native_group_fixture148.h"

namespace traversal_test181 {
using namespace network_fixture181;
static unsigned picks,transitions,steps,returns,approaches,calls,personal_tasks,provider_faults;
static unsigned shared_membership_steps;
static float cursor_xy[]{.5f,.5f};
static uintptr_t rendered[40],render_table[8],shape[4],physical[2],physical_table[8],hit[7];
static const float* __cdecl cursor(){return cursor_xy;}
static uintptr_t __fastcall renderer(void*,void*){return uintptr_t(rendered);}
static uintptr_t __fastcall picked(void*,void*){return physical[1];}
static void __fastcall project(void*,void*,float* target,float x,float y,float){
    require(!x&&!y,"Noncentral wall pick");
    target[0]=0;target[1]=0;target[2]=1;
}
static void __fastcall trace(void*,void*,unsigned* hits,const void* argument,unsigned,unsigned,unsigned mask,unsigned,unsigned){
    const auto& ray=*static_cast<const CameraSegment150*>(argument);
    require(mask==0x30b&&ray.start[1]>ray.end[1],"Missing high-angle wall ray");
    ++picks;
    hits[0]=hits[1]=1;hits[2]=uintptr_t(hit);
}
static void __cdecl done(void* p){require(p==hit,"Unknown private hit list");}
static void __fastcall camera(void* ptr,void*,unsigned active){
    const auto manager=uintptr_t(ptr);
    if(!active){field<uintptr_t>(manager,0x8e0)=field<uintptr_t>(manager,0x8cc);return;}
    require(choice_valid97(choice97.view,choice97),"Stale logical wall choice");
    const auto view=field<uintptr_t>(manager,0x8e4);
    field<uintptr_t>(view,0x188)=field<uintptr_t>(manager,0x8fc)=choice97.actor;
    field<uintptr_t>(manager,0x8e0)=view;
}
static void providers(P& f){
    DWORD old{},ignored{};
    require(VirtualProtect(f.image,0x1580000,PAGE_EXECUTE_READWRITE,&old)!=0,"Fixture provider setup");
    f.jump(0x14f2b0,reinterpret_cast<void*>(&identity));
    f.jump(0xbd4d70,reinterpret_cast<void*>(&cursor));
    f.jump(0x342a40,reinterpret_cast<void*>(&renderer));
    f.jump(0x13660f0,reinterpret_cast<void*>(&project));
    f.jump(0x158970,reinterpret_cast<void*>(&trace));
    f.jump(0x8c2f0,reinterpret_cast<void*>(&picked));
    f.jump(0xf04d0,reinterpret_cast<void*>(&done));
    require(VirtualProtect(f.image,0x1580000,old,&ignored)!=0,"Restore private image");
    FlushInstructionCache(GetCurrentProcess(),f.image,0x1580000);
    rendered[0]=uintptr_t(render_table);render_table[6]=base+0x342a40;
    shape[0]=8;shape[3]=uintptr_t(physical);physical[0]=uintptr_t(physical_table);
    physical_table[6]=base+0x8c2f0;hit[0]=uintptr_t(shape);
    original_toggle=reinterpret_cast<Toggle>(&camera);
    original_pipe_advance97=reinterpret_cast<PipeAdvance97>(base+0x3945c0);
    original_pipe_mode97=reinterpret_cast<PipeMode97>(base+0x3cf280);
    field<float>(base,0x15b2448)=dt;
    field<float>(base+0x1a4d3a0,0x5c)=.6f;
    field<float>(base+0x1a4d2e0,0x5c)=2.25f;
}

struct Rig:PoseContext {
    P& fixture;
    Bytes phase=Bytes(0x2900),rts=Bytes(0x210),mate=Bytes(0x800),deck=Bytes(0x100);
    Bytes bottom192=Bytes(0x60);
    uintptr_t queue192[3]{};
    Bytes pipe=Bytes(0x100),definition=Bytes(0x100),nodes=Bytes(4*72);
    Bytes squad=Bytes(0x800),task=Bytes(0x100),remount=Bytes(0x100),unit_pose=Bytes(0x60);
    uintptr_t people[2]{P::ptr(person),P::ptr(mate)},pipes[1]{P::ptr(pipe)},links[2]{0,P::ptr(person)};
    unsigned key[2]{},connection{};
    uintptr_t rider() {return P::ptr(person);}
    uintptr_t h(){return P::ptr(horse);}
    uintptr_t u(){return P::ptr(formation);}
    uintptr_t battle(){return P::ptr(env);}
    Rig(P& f,bool riding,unsigned seat):PoseContext(riding,seat),fixture(f){
        key[0]=seat;
        connection=field<unsigned>(owner(),8);
        field<uintptr_t>(P::ptr(session),0x2be50)=uintptr_t(&connection);
        field<uintptr_t>(battle(),0x281e4)=uintptr_t(key);
        field<uintptr_t>(battle(),0x281fc)=P::ptr(f.manager);
        field<uintptr_t>(battle(),0x2826c)=P::ptr(f.selected);
        field<uintptr_t>(battle(),0x28048)=P::ptr(f.queue);
        field<uintptr_t>(P::ptr(common),0xb4)=P::ptr(phase);
        field<unsigned>(P::ptr(phase),0x14)=6;
        field<unsigned char>(u(),0xeb0)=1;
        field<unsigned>(u(),0x384)=2;
        field<uintptr_t>(u(),0x388)=uintptr_t(people);
        field<uintptr_t>(rider(),0x3b4)=P::ptr(squad);
        field<unsigned>(rider(),0x218)=7;
        if(riding){
            field<unsigned>(h(),0x6cc)=2;field<uintptr_t>(h(),0x6d0)=uintptr_t(links);
        }else{
            std::memcpy(mate.data(),person.data(),person.size());
            field<unsigned>(P::ptr(mate),0x1c8)=98;
            field<unsigned>(P::ptr(mate),0x218)=19;
        }
        auto manager=P::ptr(f.manager);
        field<uintptr_t>(manager,0)=base+0x15d26fc;
        field<uintptr_t>(manager,0x8cc)=P::ptr(rts);
        field<uintptr_t>(manager,0x8e4)=P::ptr(f.camera);
        field<uintptr_t>(manager,0x8f8)=P::ptr(f.view);
        field<uintptr_t>(P::ptr(rts),0)=base+0x15d1a74;
        for(auto target:{manager,P::ptr(rts)}){
            field<float>(target,0xc)=8;field<float>(target,0x1c)=1;
            field<float>(target,0x5c)=1;field<float>(target,0x24)=.75f;
        }
    }
    void enter(uintptr_t pick,float height=200,bool visible=true){
        select();publish();auto& f=fixture;
        f.clear_queue();
        f.units[0]=u();
        field<uintptr_t>(P::ptr(f.holder),8)=rider();
        field<uintptr_t>(P::ptr(f.peer_holder),8)=mounted?h():P::ptr(mate);
        field<unsigned>(P::ptr(f.view),0x18)=2;
        field<uintptr_t>(P::ptr(f.view),0x6c)=battle();
        field<uintptr_t>(P::ptr(f.manager),0x8e0)=P::ptr(rts);
        show_cursor181=visible;
        physical[1]=pick;field<float>(uintptr_t(rendered),0x64)=height;
        possession_lease.release();possessed=0;
        InterlockedExchange(&network_actor_lease,0);
        state->stop=state->release=0;state->ready=state->acquire=1;
        state->heartbeat=GetTickCount64();state->mode=ARMED;
        state->camera_callback_thread=GetCurrentThreadId();
        const auto before=picks;
        enter_selected_soldier();
        require(!state->acquisition_error&&possession_lease.active&&network_actor_active()&&network_owner181(),
                "Wall/rider permission or acquisition "+std::to_string(state->acquisition_error));
        require(picks==before+unsigned(visible)&&possessed==(pick==h()?rider():pick),
                "Cursor chose a different wall soldier or wrong rider");
        require(!field<unsigned>(P::ptr(f.queue)+4,QUEUE_CAPACITY),"Camera acquisition sent an order");
    }
    void seed_sender(){
        // PoseContext already negotiated and supplied the simulation packets.
        // Do not enqueue another Hello through this camera-only test queue.
        const auto view=network181::read();
        auto& sender=network181::sender;
        sender={};sender.battle=view.battle;sender.slot=slot;sender.mask=view.mask;
        sender.epoch=view.epoch;sender.tick=view.tick;sender.nonce=10+slot;
        sender.hello=view.tick+1;sender.echo=view.digest;
    }
    void leave(){
        seed_sender();
        state->release=1;
        network_actor_frame(input_window);
        require(!network_actor_active()&&!possession_lease.active&&state->mode==IDLE,
            "Camera failed to release on exit "+std::to_string(returns)+" error "+std::to_string(state->order_error));
        require(!field<unsigned>(P::ptr(fixture.queue)+4,QUEUE_CAPACITY),"Exit emitted an unexpected formation order");
        ++returns;
    }
    void callback(){
        state->heartbeat=GetTickCount64();camera_callback_depth=1;
        const bool accepted=followed(rider(),false);
        camera_callback_depth=0;
        require(accepted,"Camera lost the proved original rider at "+std::to_string(follow_failure93));
    }
    void assert_stale(unsigned expired){
        select();network181::clear_stale();publish();
        require(!active.players[slot].person,"Old body retained a simulation lease");
        auto old=message(Kind::Pose);old.lease=expired;old.count=4;old.data[0]=FORWARD;
        network181::receive(slot,old);publish();
        require(!active.players[slot].person,"An old pose resurrected the previous mount");
    }
    void begin(unsigned generation,bool ride){
        auto event=message(Kind::Begin);event.lease=generation;event.count=1;
        event.data[0]=ride?horse_id:0;
        if(ride&&!horse_id){event.count=2;event.data[1]=1;}
        network181::receive(slot,event);publish();
        const auto& row=active.players[slot];
        require(row.person==rider()&&row.locomotion==(ride?h():rider())&&row.lease.mounted()==ride&&
            row.lease.generation==generation,"Ordered fresh lease did not bind the native physical body");
        ++transitions;
    }
};

static void fall(P& f,unsigned seat){
    Rig r(f,true,seat);
    r.pose(FORWARD,0,0);r.enter(r.h());
    const auto generation=possession_lease.generation;
    const auto actor=r.rider(),horse=r.h();
    require(network_motion181::live(r.active,r.active.players[seat],seat),"Sparse reciprocal mount omitted");
    r.links[0]=actor;
    require(!network_motion181::live(r.active,r.active.players[seat],seat),"Duplicate rider accepted");
    r.links[0]=0;
    field<unsigned char>(horse,0xf0)=0;
    ++field<unsigned>(horse,0x1c8);
    require(!followed(actor,false,false),"A reused horse serial kept the camera");
    --field<unsigned>(horse,0x1c8);
    require(!network_motion181::live(r.active,r.active.players[seat],seat)&&dismount_native_motion143(),
        "Dead mount kept steering authority");
    r.callback();r.assert_stale(19);
    field<uintptr_t>(actor,0x210)=0;
    field<unsigned>(P::ptr(f.view),0x18)=1;
    field<unsigned char>(actor,0xa2)=1;
    r.callback();
    require(possession_lease.generation==generation&&dismount_native_motion143(),"Airborne rider gained early control");
    field<unsigned char>(actor,0xa2)=0;
    require(followed(actor,false,false)&&generation==possession_lease.generation,"Guard-only call changed the rider lease");
    r.callback();
    require(generation+1==possession_lease.generation&&!possession_lease.identity.mount&&
        possessed==actor&&dismount_cleanup143,"Living rider did not resume on foot");
    clean_transition181();r.begin(20,false);r.leave();
}

static void switch_mount(P& f,unsigned seat){
    Rig r(f,true,seat);
    r.pose(FORWARD,0,0);r.enter(r.rider());
    const auto actor=r.rider(),horse=r.h(),u=r.u(),initial=possession_lease.generation;
    unsigned prior=19;
    for(bool ride:{false,true}){
        const auto task=P::ptr(ride?r.remount:r.task);
        field<uintptr_t>(task,0)=base+0x15c00a4;
        field<uintptr_t>(task,4)=r.battle();field<uintptr_t>(task,8)=u;
        field<uintptr_t>(u,0xba0)=task;field<unsigned>(u,0xba8)=1;
        r.callback();
        require(network_mount_transition181(actor,u,r.battle())&&dismount_native_motion143(),"Native mount task lost precedence");
        uintptr_t animation[]={ride?813u:815u,1};
        field<uintptr_t>(actor,0x474)=uintptr_t(animation);field<unsigned>(actor,0x1d4)=animation[0];
        field<uintptr_t>(actor,0x210)=ride?horse:0;
        r.callback();r.assert_stale(prior);
        field<unsigned>(u,0xba8)=0;r.callback();
        require(dismount_native_motion143()&&network_mount_transition181(actor,u,r.battle()),"Current transition clip lost precedence");
        field<uintptr_t>(actor,0x474)=0;field<unsigned>(actor,0x1d4)=0;
        r.callback();clean_transition181();
        require(possession_lease.identity.actor==actor&&possession_lease.identity.mount==(ride?horse:0)&&
            !dismount_native_motion143()&&!network_mount_transition181(actor,u,r.battle()),"Mount handoff changed the selected human");
        r.begin(++prior,ride);
    }
    require(possession_lease.generation==initial+2,"Mount did not renew the lease exactly twice");
    r.leave();
}

static void wall(P& f,unsigned seat){
    Rig r(f,false,seat);const auto a=r.rider(),other=P::ptr(r.mate),u=r.u();
    const auto surface=P::ptr(r.deck);
    field<unsigned char>(u,0xfac)=1;field<uintptr_t>(a,0x10)=surface;
    field<uintptr_t>(other,0x654)=surface;
    r.pose(FORWARD|RUN,coop181::Aim,0);
    for(const auto height:{8.f,120.f,480.f,950.f})for(const auto person:{a,other}){
        r.enter(person,height);
        const auto before=r.formation;
        const auto membership=field<uintptr_t>(person,0x3b4);
        require(!network_ground_only181(possession_lease.identity)&&!member_owned130(person)&&
            !skip_regroup_member130(person)&&!deny_member_insert130(membership,person),"Wall formation became detachable");
        require(root_motion_subject(person,false)&&!wall_subject97(person),"Wall posting misclassified as active climb");
        state->aiming=1;
        if(person==a)field<uintptr_t>(person,0x688)=P::ptr(r.task);
        r.leave();
        field<uintptr_t>(person,0x688)=0;
        require(before==r.formation&&field<uintptr_t>(person,0x3b4)==membership,"Wall regiment changed on release");
    }
    field<unsigned char>(u,0xfac)=0;field<uintptr_t>(a,0x10)=0;
    r.enter(a);
    require(!network_ground_only181(possession_lease.identity),"Peer-only wall slot lost");
    field<uintptr_t>(other,0x654)=0;
    require(!r.person_id||network_ground_only181(possession_lease.identity),"Ordinary ground fallback lost");
    r.seed_sender();
    const auto lease=possession_lease.generation;
    auto& sender=network181::sender;
    sender.generation=lease;sender.begun=sender.have_pose=true;
    auto& used=field<unsigned>(P::ptr(f.queue)+4,QUEUE_CAPACITY);
    const auto send_edge=[&](uint64_t now){
        network_climb_input181(possession_lease.identity,lease,now,false,true);
    };
    used=QUEUE_CAPACITY-1;
    climb_request199.set(lease,1000);
    send_edge(1001);send_edge(1250);
    require(climb_request199.generation==lease&&climb_request199.tick==1000&&
        used==QUEUE_CAPACITY-1&&!sender.serial,"Queue pressure dropped, extended or submitted a climb");
    used=0;send_edge(1251);
    require(!used&&!climb_request199.generation,"Expired climb leaked into the next frame");
    climb_request199.set(lease+1,1500);send_edge(1501);
    require(!used&&!climb_request199.generation,"Foreign lease submitted a climb");
    state->aiming=0;state->weapon_phase=WEAPON_IDLE;state->yaw=.5f;
    field<unsigned>(a,0x1f0)=8;
    sender.sent_pose=sender.tick;
    climb_request199.set(lease,2000);
    network_climb_input181(possession_lease.identity,lease,2001,false,false);
    require(!used&&climb_request199.generation==lease,"Climb overtook a rejected heading");
    sender.yaw=.5f;sender.last_flags=coop181::Aim;
    network_climb_input181(possession_lease.identity,lease,2002,false,false);
    require(!used&&climb_request199.generation==lease,"Climb overtook an aim release");
    sender.last_flags=0;
    network_climb_input181(possession_lease.identity,lease,2003,false,false);
    send_edge(2004);
    coop181::Action event{};
    require(coop181::parse(f.queue.data()+4,used,event)&&event.kind==Kind::Climb&&event.lease==lease&&
        event.actor==r.person_id&&event.unit==network_fixture181::unit_id&&event.slot==seat&&!event.count&&
        sender.serial==1&&!climb_request199.generation,"Climb edge did not produce one native command");
    f.clear_queue();
    r.leave();
    field<unsigned char>(other,0xf0)=0;
    r.enter(a,200,false);r.leave();
}

static void wall_geometry(Rig& r){
    const auto pipe=P::ptr(r.pipe),definition=P::ptr(r.definition);
    const auto ph=P::ptr(r.phase);
    field<unsigned>(ph,0x2fc)=field<unsigned>(ph,0x300)=1;
    field<uintptr_t>(ph,0x304)=uintptr_t(r.pipes);
    field<uintptr_t>(pipe,0)=base+0x15e7fd0;field<unsigned char>(pipe,4)=1;
    field<unsigned>(pipe,0x10)=997;
    const auto entrance=P::ptr(r.bottom192);
    field<uintptr_t>(pipe,0x28)=entrance;field<uintptr_t>(entrance,0)=base+0x15de28c;
    field<uintptr_t>(entrance,4)=r.battle();
    field<float>(entrance,8)=8;field<float>(entrance,0xc)=20;field<float>(entrance,0x10)=10;
    r.queue192[0]=base+0x15de698;r.queue192[2]=pipe;
    field<uintptr_t>(pipe,0x3c)=uintptr_t(r.queue192);
    field<uintptr_t>(pipe,0x14)=P::ptr(r.fixture.manager);
    field<uintptr_t>(pipe,0x34)=definition;field<unsigned>(pipe,0x40)=11;
    field<uintptr_t>(definition,0)=base+0x15dd88c;
    field<unsigned>(definition,0x10)=field<unsigned>(definition,0x14)=4;
    field<uintptr_t>(definition,0x18)=P::ptr(r.nodes);
    for(unsigned i=0;i<4;++i){
        const auto node=P::ptr(r.nodes)+i*72;
        field<unsigned>(node,0)=11;
        for(auto offset:{4u,0x14u,0x24u,0x30u}){
            const auto n=i+unsigned(offset==0x14||offset==0x30);
            field<float>(node,offset)=8;
            field<float>(node,offset+4)=20.f+2.f*n;
            field<float>(node,offset+8)=10.f+1.f*n;
        }
        field<unsigned>(node,0x3c)=68;field<float>(node,0x40)=1;
    }
}
struct Progress {float p{},x{},y{},z{};unsigned mode{};};
static std::vector<Progress> stairs(P& f,unsigned seat,bool local){
    Rig r(f,false,seat);
    wall_geometry(r);
    const auto a=r.rider(),pipe=P::ptr(r.pipe),definition=P::ptr(r.definition);
    field<uintptr_t>(a,0x18)=pipe;
    field<unsigned>(a,0x1f0)=68;
    field<unsigned char>(a,0xa1)=0;
    field<float>(a,0x20)=.2f;
    require(wall_subject97(a),"Native wall attachment fixture invalid");
    const auto path=reinterpret_cast<void*>(definition);
    const auto length=reinterpret_cast<float(__thiscall*)(void*)>(base+0x3931f0)(path);
    require(std::isfinite(length)&&length>1,"Invalid native path length");
    if(local)r.enter(a);
    else{state->mode=IDLE;possessed=0;InterlockedExchange(&network_actor_lease,0);}
    std::vector<Progress> results;
    const auto motion=reinterpret_cast<void*>(a+0x14);
    auto place=[&](){
        float point[4]{};
        reinterpret_cast<PipePoint97>(base+0x39a2e0)(path,point,.2f);
        for(unsigned i=0;i<3;++i){
            field<float>(a,0x48+i*4)=point[i];field<float>(a,0xd8+i*4)=0;
        }
        field<float>(a,0x20)=field<float>(a,0x24)=.2f;
    };
    int last_direction=1;
    for(unsigned kind:{11u,12u,13u,14u}){
        field<unsigned>(pipe,0x40)=kind;
        for(unsigned control:{unsigned(FORWARD),0u,unsigned(BACKWARD),0u,unsigned(FORWARD|BACKWARD)}){
            r.pose(control,0,0);
            state->input=local?BACKWARD:FORWARD;
            const auto tick=++field<unsigned>(P::ptr(r.common),0x50);
            place();
            const auto old=fegetround();
            const auto rounding=local?FE_UPWARD:FE_DOWNWARD;
            require(!fesetround(rounding),"Cannot set private rounding mode");
            const auto before=climb_steps97;
            pipe_advance_hook97(motion,nullptr,pipe,.35f);
            require(fegetround()==rounding,"Simulation did not restore local rounding mode");
            fesetround(old);
            const auto mode=pipe_mode_hook97(reinterpret_cast<void*>(a),nullptr,pipe);
            const float actual=field<float>(a,0x20);
            const auto direction=climb97::direction(control);
            const auto expected=.2f+dt*(direction>0?.6f:direction<0?-1.f:0.f)/length;
            require(climb_steps97==before+1&&std::abs(actual-expected)<.00001f,
                "Peer climb used local input or native ground budget at step "+std::to_string(tick));
            for(unsigned duplicate=0;duplicate<4;++duplicate)pipe_advance_hook97(motion,nullptr,pipe,.35f);
            require(climb_steps97==before+1&&field<float>(a,0x20)==actual,"Repeated wall callback spent another step");
            if(direction)last_direction=direction;
            require(mode==unsigned(last_direction>0?68:69),
                "Shared direction or sustained hold differed from native ascending/descending clip");
            results.push_back({actual,field<float>(a,0xd8),field<float>(a,0xdc),field<float>(a,0xe0),mode});
            ++steps;
        }
    }
    auto expect_original=[&](){
        place();++field<unsigned>(P::ptr(r.common),0x50);
        const auto before=climb_steps97;
        pipe_advance_hook97(motion,nullptr,pipe,.12f);
        require(climb_steps97==before&&std::abs(field<float>(a,0x20)-(.2f+.12f/length))<.00001f,
            "Native movement did not resume on stale, lost or released shared authority");
    };
    field<unsigned>(r.owner(),0x9c)=0;expect_original();field<unsigned>(r.owner(),0x9c)=1;
    const auto pose_at=network181::active.players[seat].pose_tick;
    network181::active.players[seat].pose_tick=0;network181::publish();expect_original();
    network181::active.players[seat].pose_tick=pose_at;
    network181::receive(seat,r.message(Kind::Release));network181::publish();expect_original();
    if(local)r.leave();
    return results;
}
static LONG CALLBACK provider_exception(EXCEPTION_POINTERS* e){
    if(e->ExceptionRecord->ExceptionCode==EXCEPTION_ACCESS_VIOLATION){
        ++provider_faults;
        std::cerr<<"Missing traversal provider at RVA "<<std::hex<<e->ContextRecord->Eip-base
            <<" address "<<e->ExceptionRecord->ExceptionInformation[1]<<std::dec<<"\n";
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
static void __fastcall unit_provider(void*,void*){++calls;}
static void __fastcall personal_provider(void*,void*){++personal_tasks;}
static uintptr_t __fastcall portal(void*,void*,void* out,const float* xz,uintptr_t surface,unsigned flags){
    require(flags==3,"Unexpected navigation flags");
    const float point[]{xz[0],28.f,xz[1]};
    reinterpret_cast<void(__thiscall*)(void*,const float*,uintptr_t)>(base+0x359070)(out,point,surface);
    return uintptr_t(out);
}
static void __fastcall plan(void* object,void*){
    // Actual actor request builder. Replace only the asynchronous route solver.
    const auto actor=uintptr_t(object),goal=actor+0x420;
    unsigned personal[18]{},ordinary[18]{};
    original_climb_path_request200(object,ordinary,reinterpret_cast<void*>(goal),0,3,0);
    climb_path_request200(object,nullptr,personal,reinterpret_cast<void*>(goal),0,3,0);
    require(!field<unsigned char>(uintptr_t(ordinary),0x35)&&
            field<unsigned char>(uintptr_t(personal),0x34)&&field<unsigned char>(uintptr_t(personal),0x35)&&
            !field<uintptr_t>(uintptr_t(personal),0x40),"Personal climb did not receive scoped portal permission");
    field<unsigned char>(uintptr_t(personal),0x34)=field<unsigned char>(uintptr_t(ordinary),0x34);
    field<unsigned char>(uintptr_t(personal),0x35)=field<unsigned char>(uintptr_t(ordinary),0x35);
    require(!std::memcmp(ordinary,personal,sizeof ordinary),"Climb changed stock navigation geometry");
    require(field<float>(actor,0x420)==8.f&&field<float>(actor,0x424)==28.f&&field<float>(actor,0x428)==14.f,
        "Wrong native top endpoint");
    field<unsigned>(actor,0x3bc)=4;
    ++approaches;
}
static void setup_paths(P& f,void* graph=nullptr){
    DWORD old{},ignored{};
    require(VirtualProtect(f.image,0x1580000,PAGE_EXECUTE_READWRITE,&old)!=0,"Private path providers");
    f.jump(0x8c2b0,reinterpret_cast<void*>(&words147));
    f.jump(0x8c2d0,reinterpret_cast<void*>(&words147));
    f.jump(0xf04d0,reinterpret_cast<void*>(&free_words147));
    f.jump(0x3f6290,reinterpret_cast<void*>(&no_terrain_cell147));
    if(graph)f.jump(0x385fd0,graph);
    else f.jump(0x3df3f0,reinterpret_cast<void*>(&plan));
    f.jump(0x1656b0,reinterpret_cast<void*>(&portal));
    require(VirtualProtect(f.image,0x1580000,old,&ignored)!=0,"Restore private path providers");
    FlushInstructionCache(GetCurrentProcess(),f.image,0x1580000);
    original_member_transfer130=reinterpret_cast<MemberInsert130>(base+0x1b33f0);
    original_climb_path_request200=reinterpret_cast<ClimbPathRequest200>(base+0x3ccd00);
    original_unit_tick130=reinterpret_cast<UnitTick130>(&unit_provider);
}
#include "../../../../tools/deck/verify_acquisition65.h"
static void approach(P& f,unsigned seat,bool riding,void(*entry)(Rig&,unsigned)=nullptr){
    const auto prior_allocations=blocks147;
    Rig r(f,riding,seat);
    wall_geometry(r);
    const auto a=r.body(),u=r.u(),ph=P::ptr(r.phase),battle=r.battle(),peer=P::ptr(r.mate);
    const auto pipe=P::ptr(r.pipe),sim=P::ptr(r.common);
    Bytes other=r.person;
    if(riding){
        std::memcpy(r.mate.data(),r.horse.data(),r.horse.size());
        field<uintptr_t>(r.rider(),0x3b4)=0;
        field<unsigned>(r.rider(),0x1f0)=29;
        r.people[1]=P::ptr(other);
        field<unsigned>(r.people[1],0x1c8)=98;
        field<unsigned>(peer,0x1c8)=97;
        for(unsigned i=0;i<2;++i){
            const auto mount=i?peer:a;
            field<uintptr_t>(r.people[i],0x210)=mount;
            field<unsigned>(mount,0x6cc)=1;
            field<uintptr_t>(mount,0x6d0)=uintptr_t(r.people+i);
        }
    }
    original_ranged_group65=reinterpret_cast<RangedGroup65>(base+0x154140);
    original_target_squad147=reinterpret_cast<TargetSquad147>(base+0x1679c0);
    // Both consumer paths must work with no local camera at all.
    possessed=unit=environment=0;
    Bytes top(0x60),pool(0x2800),extra(0x2800),terrain(0x100),scene(0x400);
    uintptr_t main_groups[8]{},manual_groups[8]{},ability[]{0,uintptr_t(&ability_probe147)};
    field<uintptr_t>(pipe,0x2c)=P::ptr(top);
    field<uintptr_t>(P::ptr(top),0)=base+0x15de28c;
    field<uintptr_t>(P::ptr(top),4)=battle;
    field<float>(P::ptr(top),8)=8;field<float>(P::ptr(top),0x10)=14;
    field<uintptr_t>(ph,0)=battle;field<uintptr_t>(ph,0x2c)=P::ptr(pool);
    field<uintptr_t>(sim,0xb8)=P::ptr(f.point_manager);
    field<uintptr_t>(P::ptr(f.point_manager),0)=battle;field<uintptr_t>(P::ptr(f.point_manager),4)=P::ptr(terrain);
    field<uintptr_t>(sim,0)=P::ptr(scene);
    field<uintptr_t>(P::ptr(scene),8)=P::ptr(scene)+0x100;
    field<uintptr_t>(P::ptr(scene)+0x100,0xbc)=P::ptr(scene)+0x300;
    field<float>(sim,0x7c)=field<float>(sim,0x80)=-100000;
    field<float>(sim,0x84)=field<float>(sim,0x88)=100000;
    field<uintptr_t>(u,0xed4)=uintptr_t(ability);field<uintptr_t>(u,0x440)=P::ptr(r.unit_pose);
    field<unsigned>(u,0xb88)=8;field<uintptr_t>(u,0xb90)=uintptr_t(main_groups);field<uintptr_t>(u,0xb98)=battle;
    field<unsigned>(u,0xb6c)=8;field<uintptr_t>(u,0xb74)=uintptr_t(manual_groups);field<uintptr_t>(u,0xb7c)=battle;
    using Factory=uintptr_t(__thiscall*)(void*,unsigned);
    const auto primary=reinterpret_cast<Factory>(base+0x166d60)(reinterpret_cast<void*>(u),0);
    require(primary==P::ptr(pool)&&squad_registered130(primary,u,battle),"Missing native regular group");
    field<uintptr_t>(u,0xb9c)=primary;field<uintptr_t>(ph,0x2c)=P::ptr(extra);
    for(auto actor:{a,peer}){
        field<uintptr_t>(actor,0x3b4)=0;field<uintptr_t>(actor,0x24c)=actor;field<uintptr_t>(actor,0x2ec)=battle;
        reinterpret_cast<MemberInsert130>(base+0x14bc50)(reinterpret_cast<void*>(primary),actor,0);
    }
    field<float>(a,0x48)=8;field<float>(a,0x4c)=20;field<float>(a,0x50)=9;
    field<unsigned>(a,0x1f0)=8;
    const auto press=[&](){
        r.select();network181::receive(seat,r.message(Kind::Climb));r.publish();
        require(r.active.players[seat].climb_serial==r.serial,"Climb command not accepted");
    };
    const auto tick=[&](){
        ++field<unsigned>(sim,0x50);
        const auto before=calls;
        unit_tick130(reinterpret_cast<void*>(u),nullptr);
        require(calls==before+1&&!provider_faults,"Unit callback failed or repeated");
        require(field<uintptr_t>(u,0xb9c)==primary&&field<uintptr_t>(peer,0x3b4)==primary&&
            field<uintptr_t>(a,0x214)==u&&r.people[0]==r.rider()&&!field<unsigned char>(u,0xfac),
            "Individual route altered the formation order, peer membership or unit");
    };
    const auto active=[&](){
        return network_approach181::personal(a)&&field<uintptr_t>(a,0x3b4)==P::ptr(extra)&&
            field<unsigned>(u,0xb70)==1&&network_approach181::get(seat).phase==network_approach181::Phase::Approach;
    };
    const auto retired=[&](){
        return !network_approach181::personal(a)&&field<uintptr_t>(a,0x3b4)==primary&&
            !field<unsigned>(u,0xb70)&&squad_matches130(primary,a)==1;
    };
    // This fixture exercises the real detachment and retirement routines.
    // Put the peer beside the soldier for the ordinary climb scenarios.
    field<float>(peer,0x4c)=20;field<float>(peer,0x50)=9;
    auto gap=[&](float metres,bool together){
        field<float>(peer,0x48)=8.f+metres;
        tick();tick();
        uintptr_t body{},env{},human{};
        const auto independent=network_members181::lookup(u,body,env,&human);
        require(together?retired()&&!independent:
            independent==P::ptr(extra)&&body==a&&human==r.rider()&&env==battle&&
            field<unsigned>(u,0xb70)==1&&squad_matches130(independent,a)==1,
            "Incorrect membership at step "+std::to_string(shared_membership_steps)+" gap "+std::to_string(metres));
        ++shared_membership_steps;
    };
    r.pose(0,0,0);
    gap(1,true);gap(8,true);gap(8.1f,false);
    uintptr_t chosen{},field_battle{};
    require(acquisition_lookup203(u,chosen,field_battle)==P::ptr(extra) && chosen==a && field_battle==battle,
        "Target consumer lost the independently controlled body");
    unsigned target_view[16]{};
    target_view[0x24/4]=u;
    for(auto subject:{r.rider(),a}){
        target_view[0x34/4]=subject;
        require(target_squad147(target_view,nullptr)==P::ptr(extra),"Physical actor target resolved to the formation");
    }
    verify_ranged65(primary,P::ptr(extra),r.rider(),r.people[1]);
    gap(6,false);gap(4,true);gap(6,true);
    for(unsigned i=0;i<256;++i){gap(16,false);gap(3,true);}
    // A peer can carry the only surviving wall marker. Start a fresh
    // possession so the first observation includes that posting.
    network181::receive(seat,r.message(Kind::Release));network181::publish();
    tick();require(retired(),"Exit from ordinary membership changed the formation");
    field<uintptr_t>(r.people[1],0x654)=P::ptr(r.deck);
    r.select();r.publish();
    gap(20,true);
    field<uintptr_t>(r.people[1],0x654)=0;
    gap(2,true);
    // An independent general uses the same physical body as targeting.
    field<uintptr_t>(r.rider(),0)=base+0x15dbd68;
    gap(17,false);
    projectile_impact_victim=a;
    require(!projectile_leader109(r.rider(),base+0x3a61db,true),"Detached shared general retained squad protection");
    field<unsigned>(r.owner(),0x9c)=0;
    require(projectile_leader109(r.rider(),base+0x3a61db,true),"Stale shared general lost protection");
    field<unsigned>(r.owner(),0x9c)=1;
    projectile_impact_victim=0;field<uintptr_t>(r.rider(),0)=base+0x15dfec8;
    network181::receive(seat,r.message(Kind::Release));network181::publish();
    tick();require(retired(),"Exit did not retire the registered independent group");
    r.select();r.publish();gap(2,true);
    if(entry)entry(r,seat);
    else if(!riding){
        r.pose(0,coop181::Aim,0);press();tick();
        require(retired(),"Aiming accepted a climb");
        r.pose(0,0,0);tick();require(retired(),"Rejected input was replayed");
        // A climber still occupies the bottom of the chosen wall.
        // Exercise pending ownership until the gap is clear or we cancel.
        field<uintptr_t>(pipe,0x18)=peer;field<float>(pipe,0x38)=0;
        for(unsigned scenario=0;scenario<8;++scenario){
            field<unsigned>(pipe,0x40)=11u+scenario%4;
            if(!scenario)gap(20,false);
            const auto before=approaches;press();tick();
            field<float>(peer,0x48)=10;
            require(active()&&approaches==before,"Ordered personal climb did not start");
            const auto forwards=personal_tasks;
            uintptr_t player_task[]={0,a},peer_task[]={0,peer};
            personal_task130(player_task,reinterpret_cast<UnitTick130>(&personal_provider));
            personal_task130(peer_task,reinterpret_cast<UnitTick130>(&personal_provider));
            require(personal_tasks==forwards+1,"Personal approach affected an AI peer or lost its route");
            tick();require(active()&&approaches==before,"Climb was duplicated on the next native callback");
            if(scenario==0)press();
            if(scenario==1)for(unsigned i=0;i<170;++i)tick();
            if(scenario==2){
                field<uintptr_t>(a,0x18)=pipe;field<float>(a,0x20)=.25f;tick();
                require(network_approach181::personal(a),"Attached actor lost personal traversal");
                field<uintptr_t>(a,0x18)=0;field<unsigned char>(a,0xa2)=1;tick();
                require(network_approach181::personal(a),"Airborne actor returned to its squad early");
                field<unsigned char>(a,0xa2)=0;
            }
            if(scenario==3){
                field<float>(a,0x420)=21.f;field<unsigned>(a,0x3bc)=4;
                require(!network_approach181::personal(a),"New native destination still suppressed");
            }
            if(scenario==4)field<unsigned>(r.owner(),0x9c)=0;
            if(scenario==5){network181::group.invalidate();network181::publish();}
            if(scenario==6){
                field<uintptr_t>(battle,0x28248)=0;
                network_approach181::before_unit(u);
                field<uintptr_t>(battle,0x28248)=P::ptr(r.session);
            }
            if(scenario==7){network181::receive(seat,r.message(Kind::Release));network181::publish();}
            if(scenario!=6)tick();
            require(retired()&&!network_approach181::claimed(a),"Interrupted climb left an independent group");
            if(scenario==3)require(field<float>(a,0x420)==21.f&&field<unsigned>(a,0x3bc)==4,
                "Route cleanup canceled a superseding native destination");
            if(scenario==3){field<float>(a,0x420)=0;field<unsigned>(a,0x3bc)=0;}
            if(scenario==4)field<unsigned>(r.owner(),0x9c)=1;
            if(scenario==5){r.select();r.publish();}
            tick();require(retired()&&approaches==before,"Restored owner replayed a canceled climb");
        }
        field<uintptr_t>(pipe,0x18)=0;
    }
    network181::receive(seat,r.message(Kind::Release));network181::publish();
    tick();
    require(!network_members181::pending[detached_bucket130(u)]&&retired(),
        "Released unit retained a shared proximity record");
    for(auto actor:{a,peer})reinterpret_cast<MemberRemove130>(base+0x1a80a0)(reinterpret_cast<void*>(primary),actor);
    field<uintptr_t>(u,0xb9c)=0;
    using Retire=bool(__thiscall*)(void*,uintptr_t);
    require(reinterpret_cast<Retire>(base+0x169130)(reinterpret_cast<void*>(u+0xb80),primary)&&blocks147==prior_allocations,
        "Native traversal group did not retire its storage");
}
} // namespace traversal_test181
#ifndef TRAVERSAL181_ENTRY
#define TRAVERSAL181_ENTRY main
#endif
int TRAVERSAL181_ENTRY(int argc,char** argv){
    SetUnhandledExceptionFilter(&fault100);
    using namespace traversal_test181;
    try{
        require(argc==1||argc==2,"Pass stock or reviewed");
        const std::string profile=argc==2?argv[1]:"stock";
        require(profile=="stock"||profile=="reviewed","Invalid fixture profile");
        P fixture(profile=="stock"?EXPECTED_HASH:engine170::bugfix_sha,true);
        providers(fixture);
        input_window=CreateWindowExW(0,L"STATIC",L"Traversal fixture",WS_POPUP,0,0,1280,720,
            nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        require(input_window!=nullptr,"Cannot create an isolated hidden fixture window");
        foreground178=input_window;
        for(unsigned seat:{0u,1u}){
            wall(fixture,seat);fall(fixture,seat);switch_mount(fixture,seat);
            const auto owner=stairs(fixture,seat,true),observer=stairs(fixture,seat,false);
            require(owner.size()==20&&owner.size()==observer.size()&&
                !std::memcmp(owner.data(),observer.data(),owner.size()*sizeof(Progress)),
                "Owner and observer diverged in native wall traversal");
        }
        setup_paths(fixture);
        const auto handler=AddVectoredExceptionHandler(1,&provider_exception);
        require(handler!=nullptr,"Cannot install private provider check");
        for(unsigned seat:{0u,1u})for(bool riding:{false,true})approach(fixture,seat,riding);
        RemoveVectoredExceptionHandler(handler);
        network181::reset();foreground178=nullptr;
        DestroyWindow(input_window);input_window=nullptr;
        std::cout<<"PASS "<<profile<<" "<<picks<<" direct picks, "<<returns<<" safe exits, "
            <<transitions<<" physical transitions, "<<steps<<" wall steps, "<<approaches
            <<" native subgroup approaches and "<<shared_membership_steps<<" membership checks. Private camera, terrain and path solver providers.\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
