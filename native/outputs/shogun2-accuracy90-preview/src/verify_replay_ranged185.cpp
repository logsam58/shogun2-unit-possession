// Isolated x86 replay fixture, no game process or physical input. Reuse the
// admitted engine and providers from the paired ranged simulation tests.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
static bool hold_aim185=true;
static SHORT WINAPI ranged_button185(int key){return SHORT(hold_aim185&&key==VK_RBUTTON?0x8000:0);}
#define GetAsyncKeyState ranged_button185
#define S2UP_REPLAY_RANGED_FIXTURE185
#include "verify_network_ranged181.cpp"
#undef S2UP_REPLAY_RANGED_FIXTURE185
#undef GetAsyncKeyState

namespace replay_ranged_test185 {
using W=shot_test181::World;
using exactreplay147::Event;
using exactreplay147::Kind;
static unsigned forwarded{},modes{},plays{},stops{},reloads{};
static void __cdecl forward(const uint32_t*,void*){++forwarded;}
static void __fastcall pose(void* body,void*,unsigned clip,unsigned,unsigned,float){
    ++plays;field<unsigned>(uintptr_t(body),0x1d4)=clip;field<unsigned>(uintptr_t(body),0x1d8)=0;
    field<uintptr_t>(uintptr_t(body),0x474)=field<uintptr_t>(field<uintptr_t>(field<uintptr_t>(uintptr_t(body),0x23c),0xc),4*clip);
}
static void __fastcall change(void* body,void*,unsigned mode,unsigned,unsigned){
    ++modes;field<unsigned>(uintptr_t(body),0x1f0)=mode;
}
static void __fastcall stop(void* body,void*){++stops;field<uintptr_t>(uintptr_t(body),0x474)=0;}
static unsigned __fastcall choose(void*,void*,const float*){return 130;}
static float marker_time=.1f;
static float __fastcall marker(void*,void*,unsigned,unsigned){return marker_time;}
static void __fastcall reload(void* body,void*){++reloads;auto& amount=field<float>(uintptr_t(body),0x390);if(amount>0)amount-=.05f;}
using Packet=std::array<uint32_t,13>;
static Packet request(W& w){
    using shot_test181::bits;
    return {1,bits(personal_packet_angle161),bits(13.2f),bits(6.f),bits(-22.f),bits(13.2f),bits(6.f),
            bits(5978.f),0,0,0,unsigned(w.soldier),bits(field<float>(w.r,0x6c))};
}
static unsigned recorder[32];
static uintptr_t roster;
static void start(W& w,bool bow,unsigned seed,float ammo){
    w.setup(bow,seed,1,ammo);
    roster=w.soldier;
    field<unsigned>(w.formation,0x384)=1;
    field<uintptr_t>(w.formation,0x388)=uintptr_t(&roster);
    field<uintptr_t>(w.battle,0x28248)=0;
    field<unsigned char>(w.battle,0x28254)=0;
    field<uintptr_t>(w.battle,0x2825c)=uintptr_t(recorder);
    field<unsigned>(w.soldier,0x1f0)=14;
    field<unsigned>(w.soldier,0x1d4)=124;
    field<uintptr_t>(w.soldier,0x474)=w.clips[124];
    field<unsigned>(w.soldier,0x1d8)=0;
    state=&w.fixture.status;possessed=w.soldier;unit=w.formation;environment=w.battle;
    state->stop=state->release=0;state->mode=POSSESSED;state->ready=enabled=1;
    state->heartbeat=GetTickCount64();state->weapon_phase=0;state->aiming=1;state->aim_pose=1;
    state->input=0;state->actor_id=field<unsigned>(w.soldier,0x1c8);state->unit_id=7;
    InterlockedExchange(&network_actor_lease,0);
    equipment_slot81=equipment81::Ranged;equipment_unit_melee134=0;equipment_ammo_inflight81=0;
    hold_aim185=true;
    original_bow_dispatch=&forward;
    original_play=reinterpret_cast<PlayAnimation>(&pose);
    original_change=reinterpret_cast<ChangeState>(&change);
    original_reload_tick=reinterpret_cast<RangedAction>(&reload);
    require(followed(w.soldier,true),"Solo lease");
    state->lease_generation=possession_lease.generation;
    field<unsigned>(w.battle,0x282bc)=99;recorder[5]=99;
    replay147::installed=true;
    replay147::observe_tick181(w.battle,nullptr);
    field<unsigned>(w.battle,0x282bc)=field<unsigned>(w.common,0x50)=100;
    require(replay185::capturing(w.battle),"Solo capture");
    require(weapon_ready_held(),"Synthetic held aim");
    forwarded=modes=plays=stops=reloads=0;
}
static void queue(W& w,const Packet& packet,bool deliver){
    ticket_actor=field<unsigned>(w.soldier,0x1c8);ticket_unit=field<unsigned>(w.formation,4);
    ticket_environment=w.battle;ticket_subject161=w.soldier;ticket_index=packet[0];
    ticket_lease161=state->lease_generation;memcpy(ticket_origin161,packet.data()+2,12);
    ticket_speed161=replay185::land185::number(packet[12]);
    state->fire_ticket=deliver?ShotPending161:ShotCanceled161;
    bow_dispatch(packet.data(),reinterpret_cast<void*>(w.common));
    require(!state->fire_ticket&&!forwarded&&replay147::captured.size()>0,"Consumed live ticket");
}
static void live_tick(W& w,unsigned tick){
    recorder[5]=tick-1;field<unsigned>(w.battle,0x282bc)=tick-1;
    replay147::observe_tick181(w.battle,nullptr);
    field<unsigned>(w.battle,0x282bc)=field<unsigned>(w.common,0x50)=tick;
}
static void replay_tick(W& w,const std::vector<Event>& stream,unsigned tick){
    replay147::Batch batch;
    for(auto e:stream)if(e.tick==tick){
        unsigned char frame[exactreplay147::frame_size];Event decoded;
        require(exactreplay147::encode(frame,e)&&exactreplay147::decode(frame,sizeof frame,tick,decoded)&&batch.push(decoded),"Carrier round trip");
    }
    Event eye{};eye.tick=tick;eye.kind=Kind::land_eye185;eye.unit=field<unsigned>(w.formation,4);eye.actor=99; // Spectator is watching someone else.
    require(batch.push(eye),"View marker");
    field<unsigned char>(w.battle,0x28254)=1;
    field<unsigned>(w.battle,0x282bc)=field<unsigned>(w.common,0x50)=tick;
    replay147::set_playback(w.battle,tick,batch,true);
}
static void watch(W& w,bool bow,unsigned seed,float ammo){
    w.setup(bow,seed,1,ammo);
    state->mode=IDLE;state->aiming=0;hold_aim185=false;
    possessed=unit=environment=0;
    field<unsigned>(w.soldier,0x1f0)=14;
    field<unsigned>(w.soldier,0x1d4)=124;
    field<uintptr_t>(w.soldier,0x474)=w.clips[124];
    forwarded=modes=plays=stops=reloads=0;
}

static void invalid_release(W& w,const Packet& packet,const std::vector<Event>& recorded,bool bow,unsigned seed,float ammo){
    enum Fault { MissingEnd, BadAim, NoOwner, NoBody, NoAmmo, NoProvider, NoMagazine, NoProfile, NoReady, NoTicket };
    for(unsigned fault=MissingEnd;fault<=NoTicket;++fault){
        watch(w,bow,seed,ammo);
        auto stream=recorded;
        if(fault==MissingEnd)stream.erase(std::remove_if(stream.begin(),stream.end(),
            [](Event e){return e.kind==Kind::land_shot_end185;}),stream.end());
        for(auto& e:stream){
            if(fault==BadAim&&e.kind==Kind::land_aim185)e.target_x+=1.f;
            if(fault==NoOwner&&e.tick==103&&e.kind==Kind::owner185)++e.actor;
        }
        if(fault!=NoTicket){
            replay_tick(w,stream,100);bow_dispatch(packet.data(),reinterpret_cast<void*>(w.common));
            for(unsigned k:{101u,102u}){replay_tick(w,stream,k);replay185::land_after_motion185(w.soldier);}
            require(!replay147::playback_failed,"Unexpected fault before the release");
        }
        const auto pool=field<uintptr_t>(w.common,0xe8);
        if(fault==NoBody)field<unsigned char>(w.soldier,0xf0)=0;
        if(fault==NoAmmo)field<float>(w.formation,0xf78)=0;
        if(fault==NoMagazine)field<unsigned>(w.soldier,0x394)=1;
        if(fault==NoProfile)field<unsigned>(w.r,0x4c)=2;
        if(fault==NoReady){
            field<unsigned>(w.soldier,0x1f0)=66;
            require(!ranged_subject_owned(w.soldier),"Traversal actor incorrectly owned as a shooter");
        }
        if(fault==NoProvider)field<uintptr_t>(w.common,0xe8)=0;
        const auto before=field<float>(w.formation,0xf78);
        replay_tick(w,stream,103);replay185::land_after_motion185(w.soldier);
        require(replay147::playback_failed&&!shot_test181::launched&&!shot_test181::depleted&&
                field<float>(w.formation,0xf78)==before&&field<unsigned>(w.common,0x48)==seed&&
                !field<unsigned>(w.soldier,0x390),"Invalid release changed simulation state");
        field<unsigned char>(w.soldier,0xf0)=1;
        field<uintptr_t>(w.common,0xe8)=pool;
    }
}
static void canceled(W& w){
    enum Timing { Abandoned, Expired, DuringDispatch, DuringDraw, AtRelease };
    for(unsigned at=Abandoned;at<=AtRelease;++at){
        constexpr unsigned seed=309;
        start(w,false,seed,2);
        const auto packet=request(w);
        if(at<=Expired){
            state->release=1;
            live_tick(w,101); // The former owner no longer has a marker.
        }
        if(at==DuringDispatch||at==Expired)hold_aim185=false;
        const auto before=state->shots_canceled;
        queue(w,packet,at!=Abandoned);
        if(at>=DuringDraw){
            live_tick(w,101);weapon_tick(w.soldier);
            require(state->weapon_phase==WEAPON_DRAW,"Cancellable draw");
            live_tick(w,102);hold_aim185=false;
            if(at==DuringDraw)weapon_tick(w.soldier);
            else manual_bow_apply(packet.data(),w.common);
        }
        const auto stream=replay147::captured;
        require(state->shots_canceled==before+1&&!state->weapon_phase&&!shot_test181::launched&&
                std::none_of(stream.begin(),stream.end(),[](Event e){return e.kind==Kind::land_shot185;}),
                "Live cancellation must not publish a release");
        const auto live_stops=stops,live_modes=modes,live_plays=plays,mode=field<unsigned>(w.soldier,0x1f0);
        watch(w,false,seed,2);
        replay_tick(w,stream,at<=Expired?101:100);
        bow_dispatch(packet.data(),reinterpret_cast<void*>(w.common));
        require(!forwarded&&!replay185::pending(Kind::land_ticket185),"Canceled command reached stock handler");
        if(at>Expired){replay_tick(w,stream,101);replay185::land_after_motion185(w.soldier);}
        replay_tick(w,stream,102);replay185::land_after_motion185(w.soldier);
        replay_tick(w,stream,103);
        require(!replay147::playback_failed&&!shot_test181::launched&&field<float>(w.formation,0xf78)==2&&
                field<unsigned>(w.common,0x48)==seed&&!field<unsigned>(w.soldier,0x390)&&
                live_stops==stops&&live_modes==modes&&live_plays==plays&&mode==field<unsigned>(w.soldier,0x1f0),
                "Canceled shot or lower pose diverged");
    }
}

struct Result {
    unsigned count{},rng{},event{},spent{},ammo{},seconds{},magazine{};
    unsigned origin[8][3]{},velocity[8][3]{};
};
static Result snapshot(W& w){
    Result r;
    r.count=field<unsigned>(w.p,0x10);
    require(r.count&&r.count<=8&&r.count==field<unsigned>(w.r,0x4c)&&shot_test181::launched==1,"Exactly one native launch");
    r.rng=field<unsigned>(w.common,0x48);r.event=shot_test181::event_random;r.spent=shot_test181::depleted;
    r.ammo=field<unsigned>(w.formation,0xf78);r.seconds=field<unsigned>(w.soldier,0x390);r.magazine=field<unsigned>(w.soldier,0x394);
    for(unsigned k=0;k<r.count;++k){
        const auto projectile=w.allocated[k];
        require(projectile&&field<uintptr_t>(projectile,0x1c)==w.soldier,"Registered pellet owner");
        for(unsigned i=0;i<3;++i){
            r.origin[k][i]=field<unsigned>(projectile,0x48+i*4);
            r.velocity[k][i]=field<unsigned>(projectile,0x8c+i*4);
        }
    }
    return r;
}
static void sequence(W& w,bool bow,unsigned seed,float ammo,float power,unsigned pellets=1){
    using shot_test181::bits;
    start(w,bow,seed,ammo);
    field<unsigned>(w.r,0x4c)=pellets;
    const auto packet=request(w);
    queue(w,packet,true);
    require(state->weapon_phase==WEAPON_START,"Native draw");
    const auto draw_modes=modes;
    live_tick(w,101);weapon_tick(w.soldier);
    require(plays==1&&state->weapon_phase==WEAPON_DRAW,"Authored release clip started");
    live_tick(w,102);
    require(!shot_test181::launched&&field<float>(w.formation,0xf78)==ammo,"No early live projectile");
    // The camera has moved between the initial ticket and the release marker.
    live_tick(w,103);
    Packet final=packet;
    final[2]=bits(13.4f);final[3]=bits(5.95f);final[4]=bits(-22.25f);
    final[5]=bits(63.4f);final[6]=bits(16.25f);final[7]=bits(5977.75f);
    bow_ticket142={bow_key142(),w.r,power,1};
    state->weapon_phase=WEAPON_FIRED;
    const auto prior=state->shots_spawned;
    manual_bow_apply(final.data(),w.common);
    if(state->shot_error)std::cerr<<"Native shot error "<<state->shot_error<<"\n";
    require(state->shots_spawned==prior+1&&!state->shot_error,"Committed personal shot");
    const auto live=snapshot(w);
    require(live.ammo==bits(ammo-1.f)&&live.spent==unsigned(ammo==1.f)&&
            live.rng==shot_test181::advance_rng(seed,3+2*pellets),"Live ammo, last-round callback and random draws");
    live_tick(w,104);field<uintptr_t>(w.soldier,0x474)=0;
    weapon_tick(w.soldier);
    require(state->weapon_phase==WEAPON_RELOAD&&field<unsigned>(w.soldier,0x1f0)==16,"Native reload pose");
    const auto remaining=field<unsigned>(w.soldier,0x390);
    const auto stream=replay147::captured;
    require(std::count_if(stream.begin(),stream.end(),[](Event e){return e.kind==Kind::land_shot185;})==1,"Committed release captured");

    watch(w,bow,seed,ammo);
    field<unsigned>(w.r,0x4c)=pellets;
    replay_tick(w,stream,100);
    auto foreign=packet;foreign[5]=bits(12.5f);
    bow_dispatch(foreign.data(),reinterpret_cast<void*>(w.common));
    require(forwarded==1&&replay185::pending(Kind::land_ticket185),"Unrelated ticket forwarded unmodified");
    bow_dispatch(packet.data(),reinterpret_cast<void*>(w.common));
    require(forwarded==1&&!replay147::playback_failed&&stops==1&&modes==draw_modes,"Replay draw");
    replay_tick(w,stream,101);replay185::land_after_motion185(w.soldier);
    require(plays==1&&!replay147::playback_failed,"Replay release pose");
    replay_tick(w,stream,102);replay185::land_after_motion185(w.soldier);
    require(!shot_test181::launched&&field<float>(w.formation,0xf78)==ammo,"Replay waited for the actual marker");
    replay_tick(w,stream,103);replay185::land_after_motion185(w.soldier);
    require(!replay147::playback_failed,"Valid release replay rejected");
    replay185::land_after_motion185(w.soldier);
    const auto replayed=snapshot(w);
    require(!memcmp(&live,&replayed,sizeof live),"Projectile, ammo, spread RNG and reload differ");
    replay_tick(w,stream,104);field<uintptr_t>(w.soldier,0x474)=0;
    replay185::land_after_motion185(w.soldier);
    require(!replay147::playback_failed&&field<unsigned>(w.soldier,0x1f0)==16&&
            field<unsigned>(w.soldier,0x390)==remaining,"Reload pose and timer");
    const auto reload_calls=reloads;
    weapon_reload_tick_hook(reinterpret_cast<void*>(w.soldier),nullptr);
    require(reloads==reload_calls&&field<unsigned>(w.soldier,0x390)==remaining,"Duplicate AI reload");
    replay_tick(w,stream,105);
    require(!replay147::playback_failed,"Unconsumed replay command");
    if(pellets==1)invalid_release(w,packet,stream,bow,seed,ammo);
}

static void mounted(W& w){
    constexpr unsigned seed=951;
    start(w,true,seed,2);
    w.seat(true);
    state->lease_generation=possession_lease.generation;
    state->aim_pose=AIM_READY;
    mounted_draw={w.soldier,w.clips[758],state->lease_generation,758,3,.1f};
    live_tick(w,101);
    auto body=reinterpret_cast<void*>(w.soldier);
    auto clip=reinterpret_cast<void*>(w.clips[758]);
    require(mounted_clock_held(w.soldier),"Mounted hold lease");
    weapon_animation_clock_hook(body,nullptr);
    require(field<unsigned>(w.soldier,0x1d8)==3,"No live mounted increment");
    live_tick(w,102);
    const auto packet=request(w);
    queue(w,packet,true);
    require(state->weapon_phase==WEAPON_DRAW,"Mounted release uses the current clip");
    live_tick(w,103);
    field<unsigned>(w.soldier,0x1d8)=4;
    bow_ticket142={bow_key142(),w.r,.9f,1};
    state->weapon_phase=WEAPON_FIRED;
    manual_bow_apply(packet.data(),w.common);
    const auto live=snapshot(w);
    const auto stream=replay147::captured;
    for(bool broken:{false,true}){
        watch(w,true,seed,2);
        w.seat(false);
        replay_tick(w,stream,101);
        require(replay185::playing_actor(w.soldier)&&ranged_subject_owned(uintptr_t(w.horse))&&
                !replay185::playing_actor(uintptr_t(w.horse)),"Rider and reciprocal principal");
        require(replay185::land_clock(w.soldier,w.clips[758],3)&&!weapon_animation_events_hook(body,nullptr,clip,3),
                "Withhold held clip root events");
        field<unsigned>(w.soldier,0x1d0)=48;
        weapon_animation_clock_hook(body,nullptr);
        require(field<unsigned>(w.soldier,0x1d8)==3&&field<unsigned>(w.soldier,0x1d0)==0x21&&
                !replay185::pending(Kind::land_pose185),"Held rider clock restored");
        replay_tick(w,stream,102);
        bow_dispatch(packet.data(),reinterpret_cast<void*>(w.common));
        require(!forwarded&&!replay147::playback_failed&&!plays&&!modes,"Rider must not restart draw");
        replay_tick(w,stream,103);
        field<unsigned>(w.soldier,0x1d8)=4;
        if(broken)w.rider=0;
        replay185::land_after_motion185(w.soldier);
        if(broken){
            require(replay147::playback_failed&&!shot_test181::launched&&field<float>(w.formation,0xf78)==2&&
                    field<unsigned>(w.common,0x48)==seed,"Broken passenger link accepted");
        }else{
            const auto replayed=snapshot(w);
            require(!replay147::playback_failed&&!memcmp(&live,&replayed,sizeof live),"Mounted projectile changed");
        }
    }
}

static unsigned clock_calls;
static void __fastcall advance(void* body,void*){
    ++clock_calls;
    ++field<unsigned>(uintptr_t(body),0x1d8);
}
struct Sample {
    unsigned clip,frame,calls;
};
static Sample clock_step(W& w){
    clock_calls=0;
    weapon_animation_clock_hook(reinterpret_cast<void*>(w.soldier),nullptr);
    return {field<unsigned>(w.soldier,0x1d4),field<unsigned>(w.soldier,0x1d8),clock_calls};
}
static void revolver(W& w,bool dual){
    const unsigned seed=dual?345:237;
    start(w,false,seed,10);
    const wchar_t* fire=dual?L"animations/shogun_animation/battle/men/pistol/pistol_poise/dual_pistol_fire.anim":
                             L"animations/shogun_animation/battle/men/pistol/pistol_poise/pistol_fire.anim";
    const wchar_t* aim=dual?L"animations/shogun_animation/battle/men/pistol/pistol_poise/dual_pistol_poise.anim":
                            L"animations/shogun_animation/battle/men/pistol/pistol_poise/pistol_poise.anim";
    auto asset=[&](unsigned id,unsigned frames,const wchar_t* path){
        const auto a=field<uintptr_t>(w.clips[id],4);
        field<unsigned>(a,0x64)=frames;
        field<unsigned>(a,8)=unsigned(std::wcslen(path));
        field<uintptr_t>(a,16)=uintptr_t(path);
    };
    asset(130,dual?33:37,fire);asset(124,dual?43:41,aim);
    const char* key=dual?"boshin_officer_revolver":"boshin_revolver";
    w.name(key);
    marker_time=dual?.12f:.02f;
    field<unsigned>(w.soldier,0x394)=4;
    original_animation_clock=reinterpret_cast<RangedAction>(&advance);
    const auto packet=request(w);
    queue(w,packet,true);
    require(state->weapon_phase==WEAPON_DRAW&&foot_revolver.aim_clip==124&&plays==1,"Verified revolver aim");
    const unsigned initial=dual?3:1;
    live_tick(w,101);field<unsigned>(w.soldier,0x1d8)=initial;
    state->weapon_phase=WEAPON_FIRED;
    manual_bow_apply(packet.data(),w.common);
    const auto live=snapshot(w);
    require(live.magazine&&!live.seconds,"Native cylinder preserves remaining rounds");
    unsigned extra=0,wrapped=0;
    std::vector<Sample> path;
    for(unsigned tick=102;tick<185;++tick){
        live_tick(w,tick);
        const auto s=clock_step(w);
        path.push_back(s);
        extra+=s.calls==2;
        wrapped+=s.clip==124&&s.frame==1;
    }
    require(extra>0&&wrapped>=2&&plays==2,"Live recoil boost and aim loop");
    const auto stream=replay147::captured;
    watch(w,false,seed,10);w.name(key);
    field<unsigned>(w.soldier,0x394)=4;
    replay_tick(w,stream,100);
    bow_dispatch(packet.data(),reinterpret_cast<void*>(w.common));
    require(!forwarded&&plays==1&&!replay147::playback_failed,"Immediate revolver draw at dispatch");
    replay_tick(w,stream,101);field<unsigned>(w.soldier,0x1d8)=initial;
    replay185::land_after_motion185(w.soldier);
    const auto replayed=snapshot(w);
    require(!memcmp(&live,&replayed,sizeof live),"Revolver projectile or cylinder diverged");
    unsigned tick=102;
    for(const auto& expected:path){
        replay_tick(w,stream,tick++);
        const auto actual=clock_step(w);
        require(!replay147::playback_failed&&expected.clip==actual.clip&&
                expected.frame==actual.frame&&expected.calls==actual.calls,"Revolver frame or clock cadence diverged");
        replay185::land_after_motion185(w.soldier);
    }
    replay_tick(w,stream,tick);
    require(!replay147::playback_failed&&plays==2,"Unconsumed revolver clock action");
    marker_time=.1f;
}

static void fire_on_command(W& w){
    // A human serial of zero is valid. The spectator can follow a different
    // actor without issuing a command or owning this formation.
    possession_lease.release();
    field<unsigned>(w.soldier,0x1c8)=0;
    constexpr unsigned seed=132;
    start(w,false,seed,3);
    const auto peer=NativeFixture100::ptr(w.fixture.peer);
    uintptr_t roster_pair[]{w.soldier,peer};
    field<unsigned>(w.formation,0x384)=2;
    field<uintptr_t>(w.formation,0x388)=uintptr_t(roster_pair);
    unsigned char task[0x90]{};
    field<uintptr_t>(uintptr_t(task),4)=peer;
    field<unsigned>(uintptr_t(task),0x78)=100;
    field<unsigned>(uintptr_t(task),0x88)=130;
    command_reset_volley100();
    command_fire_mode100=LONG(command100::FireMode::OnCommand);
    live_tick(w,101);
    command100::ActorKey peer_key;
    require(command_peer100(peer,peer_key)&&!weapon_draw_gate(task,nullptr),"Live peer must await the leader");
    const auto packet=request(w);
    queue(w,packet,true);
    live_tick(w,102);weapon_tick(w.soldier);
    require(!weapon_draw_gate(task,nullptr),"A draw is not a volley");
    live_tick(w,103);
    state->weapon_phase=WEAPON_FIRED;
    manual_bow_apply(packet.data(),w.common);
    const auto live=snapshot(w);
    command_on_shot100();
    require(weapon_draw_gate(task,nullptr),"Successful shot permits a peer");
    command_fire_mode100=LONG(command100::FireMode::AtWill);
    live_tick(w,104);
    InterlockedIncrement(&replay185::volley_generation185);
    command_fire_mode100=LONG(command100::FireMode::OnCommand);
    live_tick(w,105);
    const auto stream=replay147::captured;
    command_fire_mode100=LONG(command100::FireMode::AtWill);
    for(bool consume:{false,true}){
        watch(w,false,seed,3);
        replay_tick(w,stream,101);
        require(replay185::playing_actor(w.soldier)&&!replay185::playing_actor(peer),"Owner serial zero");
        command_draw_started100(task);
        require(!weapon_draw_gate(task,nullptr),"Replay peer released too soon");
        field<unsigned>(w.formation,0x384)=1;
        require(weapon_draw_gate(task,nullptr)&&!command_release_managed100(task),"Nonmember intercepted");
        field<unsigned>(w.formation,0x384)=2;
        bow_dispatch(packet.data(),reinterpret_cast<void*>(w.common));
        replay_tick(w,stream,102);replay185::land_after_motion185(w.soldier);
        require(!weapon_draw_gate(task,nullptr),"Replay draw granted an early volley");
        replay_tick(w,stream,103);replay185::land_after_motion185(w.soldier);
        const auto replayed=snapshot(w);
        require(!memcmp(&live,&replayed,sizeof live)&&weapon_draw_gate(task,nullptr),"Replay failed to authorize actual shot");
        if(consume){
            command_draw_started100(task);
            task[0x6c]=task[0x6d]=task[0x6e]=0;
            release_stage100=0;
            const auto prev=native_releases100;
            require(command_release_managed100(task)&&native_releases100==prev+1&&weapon_draw_gate(task,nullptr),
                    "Pre-marker consumed a peer's volley");
            release_stage100=1;
            require(command_release_managed100(task)&&native_releases100==prev+2&&!weapon_draw_gate(task,nullptr),
                    "First marker did not consume exactly one volley");
            release_stage100=2;
            require(command_release_managed100(task)&&native_releases100==prev+3&&task[0x6e],
                    "Second native marker in the same draw blocked");
            task[0x6c]=task[0x6d]=task[0x6e]=0;
            command_draw_started100(task);
            require(command_release_managed100(task)&&native_releases100==prev+3&&task[0x6e],
                    "Reused task inherited a previous release");
        }
        replay_tick(w,stream,104);
        require(weapon_draw_gate(task,nullptr)&&!command_release_managed100(task),"Fire at Will was intercepted");
        replay_tick(w,stream,105);
        require(!weapon_draw_gate(task,nullptr)&&command_volley100.available(peer_key)&&!replay147::playback_failed,
                "Mode reentry or playback changed the live permit table");
    }
    command_reset_volley100();possession_lease.release();
    field<unsigned>(w.soldier,0x1c8)=23;
    field<unsigned>(w.formation,0x384)=1;
    field<uintptr_t>(w.formation,0x388)=uintptr_t(&roster);
}

static bool __fastcall no_ability187(void*,void*,unsigned){return false;}
static void __fastcall step187(void* p,void*){locomotion_mark203(uintptr_t(p));}
static void formation_gait187(W& w){
    // Exercise the exact recorded cancellation, stance and gait events. Live
    // possession can normalize a task's kneeling or melee request. Playback
    // gets the raw request, with the spectator watching another soldier.
    w.provide(0x15c530,reinterpret_cast<void*>(&no_ability187));
    const auto prior_stop=original_animation_stop82;
    original_animation_stop82=reinterpret_cast<RangedAction>(base+0x3ca920);
    const auto saved=original_motion_complete203;
    original_motion_complete203=reinterpret_cast<UnitTick130>(&step187);
    const auto a=w.soldier,u=w.formation;
    auto* body=reinterpret_cast<void*>(a);
    auto& mode=field<unsigned>(a,0x1f0);
    auto& active=field<uintptr_t>(a,0x474);
    unsigned char anim[0xa0]{};
    field<unsigned>(uintptr_t(anim),0x64)=20;
    uintptr_t ready[6]{109,uintptr_t(anim)},idle[6]{};
    for(unsigned entry:{0u,4u,5u,62u,63u})for(unsigned request:{8u,9u,10u,14u,15u,16u,17u}){
        if(entry&&request>10)continue;
        const bool melee=request<=10;
        const unsigned id=entry?entry:melee?90:request==14?124:request==15?127:431;
        const auto old_ready=w.clips[109],old_idle=w.clips[id];
        auto prepare=[&](){
            w.clips[109]=uintptr_t(ready);idle[0]=id;idle[1]=uintptr_t(anim);w.clips[id]=uintptr_t(idle);
            field<unsigned char>(u,0xead)=melee;field<unsigned>(a,0x1b4)=1;
            field<float>(a,0x390)=0;field<float>(a,0x1ac)=field<float>(a,0x94)=1.4f;
            field<float>(a,0x8c)=0.f;field<uintptr_t>(a,0x688)=0;
            field<unsigned>(a,0x1d0)=33;field<unsigned>(a,0x1d4)=id;
            mode=0;active=0;
            weapon_change_hook(body,nullptr,request,1,0);
            active=w.clips[id];
        };
        start(w,false,104,4.f);
        state->heartbeat=GetTickCount64();hold_aim185=false;
        state->input=FORWARD;state->aiming=state->aim_pose=state->weapon_phase=state->fire_ticket=state->fire_request=0;
        equipment_slot81=melee?equipment81::Melee:equipment81::Ranged;
        equipment_personal_override214=0;equipment_personal152=1;
        equipment_generation81=state->lease_generation;
        foot_aim_lower={};prepare();
        const auto actual=mode;
        require(actual==(melee?10u:request&~1u),"Missing live weapon stance normalization");
        motion_complete203(body,nullptr);
        std::vector<Event> stream;
        for(const auto& e:replay147::captured)
            if(e.kind==Kind::gait_cancel_idle||e.kind==Kind::gait_mode||e.kind==Kind::gait_pose)stream.push_back(e);
        require(!active&&!mode&&field<unsigned>(a,0x1d0)==8,"Live gait did not take over");
        require(stream.size()==3&&stream[0].kind==Kind::gait_cancel_idle&&stream[0].target==id&&
                stream[1].kind==Kind::gait_mode&&stream[1].source==actual&&stream[2].kind==Kind::gait_pose,
                "Incomplete movement handoff in recorded replay");
        watch(w,false,104,4.f);
        prepare();
        require(mode==request,"Replay lost raw request");
        replay_tick(w,stream,100);
        auto foreign=stream[0];foreign.target=130;
        require(!apply_gait148(body,foreign)&&active,"Replay released unrelated fire");
        if(entry){
            auto early=stream[0];
            early.boundary=exactreplay147::Boundary::before_motion;
            require(!apply_gait148(body,early)&&active,"Ready release crossed an integration boundary");
            field<float>(a,0x390)=.4f;
            require(!apply_gait148(body,stream[0])&&active,"Ready release interrupted reload");
            field<float>(a,0x390)=0;
            field<uintptr_t>(a,0x688)=a;
            require(!apply_gait148(body,stream[0])&&active,"Ready release interrupted melee");
            field<uintptr_t>(a,0x688)=0;
            auto stale=stream[0];
            stale.target=entry==4?62u:4u;
            require(!apply_gait148(body,stale)&&active,"Ready release accepted a different animation");
        }
        replay_gait148(body,stream[0].occurrence);
        require(!replay147::playback_failed&&!active&&!mode&&field<unsigned>(a,0x1d0)==8&&
                gait_proof148(a)==stream[2].proof,"Recorded infantry pose did not replay");
        require(footclock188::current(a,w.battle,8),"Recorded foot clock lost its actor");
        const auto epoch188=InterlockedIncrement(&replay147::playback_epoch);
        require(!footclock188::current(a,w.battle,8),"Recorded foot clock crossed a replay seek");
        InterlockedExchange(&replay147::playback_epoch,epoch188-1);
        mode=11;require(!apply_gait148(body,stream[1])&&mode==11,"Replay normalized an unrelated stance");
        if(actual!=request){
            mode=request;foreign=stream[1];++foreign.actor;
            require(!apply_gait148(body,foreign),"Replay used another actor's stance");
            const auto ammunition=field<unsigned>(u,0xf7c);
            if(melee)field<unsigned char>(u,0xead)=0;
            else field<unsigned>(u,0xf7c)=0;
            require(!apply_gait148(body,stream[1]),"Replay admitted unsupported weapon normalization");
            field<unsigned>(u,0xf7c)=ammunition;
        }
        w.clips[109]=old_ready;w.clips[id]=old_idle;
        field<unsigned char>(u,0xead)=0;possession_lease.release();
    }
    original_motion_complete203=saved;
    original_animation_stop82=prior_stop;
    std::cout<<"PASS formation gait replay 188, seven stance requests and twelve ready transitions, clip and actor checks\n";
}

// Run the native populated switch table on both sides. A ranged soldier in
// melee receives a raw 8/9 request that the live weapon hook resolves to 10.
// A standing ranged soldier resolves a raw kneeling request to 8.
static void replay_ready_entry188(W& w){
    w.provide(0x15c530,reinterpret_cast<void*>(&no_ability187));
    const auto saved=original_motion_complete203;
    original_motion_complete203=reinterpret_cast<UnitTick130>(&step187);
    const auto a=w.soldier,u=w.formation;
    auto* body=reinterpret_cast<void*>(a);
    unsigned char rig[0x50]{},anim[0xa0]{};
    std::vector<unsigned char> switches(93*93*28),variations(0x4a3*24);
    uintptr_t rows[7][4]{};
    const unsigned ids[]={4,5,62,63,90,106,109};
    uintptr_t prior[7]{};
    const auto initial=field<uintptr_t>(a,0x240);
    const auto old_rig=field<uintptr_t>(uintptr_t(w.actions),0);
    const auto clock=reinterpret_cast<UnitTick130>(base+0x3dda00);
    field<unsigned>(uintptr_t(anim),0x64)=10;
    field<unsigned>(uintptr_t(variations.data()),0xc44)=1;
    for(unsigned i=0;i<7;++i){
        const auto id=ids[i];prior[i]=w.clips[id];
        rows[i][0]=id;rows[i][1]=uintptr_t(anim);
        field<unsigned>(uintptr_t(variations.data()),id*24+20)=1;
    }
    for(unsigned source:{0u,4u})for(bool melee:{true,false})for(unsigned raw:{8u,9u}){
        const auto ready=melee?10u:8u;
        const auto entry=(source?62u:4u)+unsigned(melee);
        for(unsigned mode:{8u,10u}){
            const auto sw=uintptr_t(switches.data())+(source*93+mode)*28;
            field<unsigned>(sw,0)=(source?62u:4u)+unsigned(mode==10);
            field<unsigned>(sw,24)=1;
        }
        auto reset=[&](){
            original_change=reinterpret_cast<ChangeState>(base+0x3e3f50);
            original_play=reinterpret_cast<PlayAnimation>(base+0x3e8b50);
            field<uintptr_t>(uintptr_t(w.actions),0)=uintptr_t(rig);
            field<uintptr_t>(uintptr_t(rig),0x28)=uintptr_t(variations.data());
            field<uintptr_t>(a,0x240)=uintptr_t(switches.data());
            for(unsigned i=0;i<7;++i)w.clips[ids[i]]=uintptr_t(rows[i]);
            field<unsigned char>(u,0xead)=static_cast<unsigned char>(melee);
            field<unsigned>(a,0x1b4)=1;field<float>(a,0x390)=0;
            field<float>(a,0x1ac)=field<float>(a,0x94)=1.5f;field<float>(a,0x8c)=0;
            field<uintptr_t>(a,0x688)=0;field<uintptr_t>(a,0x474)=0;
            field<unsigned>(a,0x1d0)=8;field<unsigned>(a,0x1d4)=11;field<unsigned>(a,0x1d8)=0;
            field<unsigned>(a,0x1f0)=source;field<unsigned>(w.common,0x48)=445;
        };
        start(w,false,104,4.f);
        state->heartbeat=GetTickCount64();hold_aim185=false;
        state->input=FORWARD;state->aiming=state->aim_pose=state->weapon_phase=state->fire_ticket=state->fire_request=0;
        equipment_slot81=melee?equipment81::Melee:equipment81::Ranged;
        equipment_personal_override214=0;equipment_personal152=1;
        equipment_generation81=state->lease_generation;
        foot_aim_lower={};reset();
        weapon_change_hook(body,nullptr,raw,0,0);
        require(field<unsigned>(a,0x1d4)==entry&&field<unsigned>(a,0x1f0)==ready,"Expected live ready alias");
        clock(body);
        motion_complete203(body,nullptr);
        std::vector<Event> stream;
        for(const auto& e:replay147::captured)
            if(e.kind==Kind::gait_cancel_idle||e.kind==Kind::gait_mode||e.kind==Kind::gait_pose)stream.push_back(e);
        require(stream.size()==3&&stream[0].target==entry&&stream[1].source==ready,"Incomplete entry stream");
        const auto seed=field<unsigned>(w.common,0x48);
        watch(w,false,104,4.f);reset();
        if(source==0&&melee&&raw==8){
            auto reject=[&](std::vector<Event> events,const char* why){
                replay_tick(w,events,100);
                require(replay_ready_request188(a,raw)==raw,why);
            };
            auto bad=stream;bad.pop_back();reject(bad,"Partial gait took control");
            bad=stream;bad[0].actor++;reject(bad,"Unrelated actor took control");
            bad=stream;bad[0].unit++;reject(bad,"Unrelated unit took control");
            bad=stream;bad[0].target=63;reject(bad,"Unrelated ready clip took control");
            bad=stream;bad[0].occurrence++;reject(bad,"Later motion call took control");
            bad=stream;bad[2].source=0;reject(bad,"Stationary pose took control");
            field<float>(a,0x390)=1;reject(stream,"Reload was interrupted");field<float>(a,0x390)=0;
            field<uintptr_t>(a,0x688)=a;reject(stream,"Pair was interrupted");field<uintptr_t>(a,0x688)=0;
            field<uintptr_t>(a,0x474)=w.clips[109];reject(stream,"Current clip was interrupted");field<uintptr_t>(a,0x474)=0;
            field<unsigned char>(u,0xead)=0;reject(stream,"Wrong weapon request was accepted");field<unsigned char>(u,0xead)=1;
        }
        replay_tick(w,stream,100);
        weapon_change_hook(body,nullptr,raw,0,0);
        require(field<unsigned>(a,0x1d4)==entry,"Replay selected a different combat-ready transition");
        if(field<uintptr_t>(a,0x474))clock(body);
        replay_gait148(body,stream[0].occurrence);
        require(!replay147::playback_failed&&!field<uintptr_t>(a,0x474)&&field<unsigned>(a,0x1d0)==8&&
                gait_proof148(a)==stream[2].proof&&field<unsigned>(w.common,0x48)==seed,
                "Replay readiness did not retain the variation draw and gait");
        field<unsigned char>(u,0xead)=0;possession_lease.release();
    }
    for(unsigned i=0;i<7;++i)w.clips[ids[i]]=prior[i];
    field<uintptr_t>(a,0x240)=initial;
    field<uintptr_t>(uintptr_t(w.actions),0)=old_rig;
    original_motion_complete203=saved;
    std::cout<<"PASS live and replay ready tables, eight native requests and ten exclusions\n";
}

// Provide a muzzle and marker. Use the native clip selector and let the adapter decide
// when to release, debit ammunition, start reloading and signal the unit.
static void* __fastcall muzzle194(void*,void*,float* out,unsigned,unsigned){
    out[0]=13.2f;out[1]=6.f;out[2]=-22.f;return out;
}
static void formation_rifle194(W& w){
    w.provide(0x3e0b10,reinterpret_cast<void*>(&muzzle194));
    const auto old_step=field<float>(base,0x15b2448);
    field<float>(base,0x15b2448)=.05f;
    const auto old_idle=w.clips[106],old_hold=w.clips[127],old_fire=w.clips[132];
    uintptr_t kneel_fire[]{132,uintptr_t(w.fire_asset),0,0};
    uintptr_t idle[]{106,uintptr_t(w.asset),0,0},hold[]{127,uintptr_t(w.asset),0,0};
    for(auto order:{command100::FireMode::Hold,command100::FireMode::OnCommand,command100::FireMode::AtWill})
    for(bool kneel:{false,true}){
        start(w,false,347,3.f);
        w.name("boshin_rifle");
        auto& policy=field<unsigned char>(w.formation,0xeb0);
        const unsigned char before=order!=command100::FireMode::Hold;
        policy=before;command_reset_volley100();command_fire_mode100=LONG(order);
        state->aim_pose=state->fire_request=0;equipment_crouch81=kneel;bow_family142=0;
        w.clips[106]=uintptr_t(idle);w.clips[127]=uintptr_t(hold);w.clips[132]=uintptr_t(kneel_fire);
        field<uintptr_t>(w.soldier,0x474)=w.clips[106];
        field<unsigned>(w.soldier,0x1d4)=106;
        field<unsigned>(w.soldier,0x1f0)=kneel?9:8;
        const auto prior=state->shots_spawned;
        live_tick(w,101);
        weapon_mouse143(WM_LBUTTONDOWN,weapon_ready_held());
        weapon_tick(w.soldier);
        require(foot_fire_ready171(w.soldier)&&take_request171(pending_release171()),"Rifle held by unit stance");
        queue(w,request(w),true);
        live_tick(w,102);weapon_tick(w.soldier);
        require(weapon_clip==(kneel?132u:130u)&&state->weapon_phase==WEAPON_DRAW&&!shot_test181::launched&&!command_volley100.epoch,"Premature release or volley");
        live_tick(w,103);w.camera(false);
        field<unsigned>(w.soldier,0x1d8)=2;
        weapon_tick(w.soldier);
        require(state->shots_spawned==prior+1&&shot_test181::launched==1&&field<float>(w.formation,0xf78)==2.f&&
                field<float>(w.soldier,0x390)>0,"Rifle marker missed native projectile, ammunition or reload");
        live_tick(w,104);weapon_tick(w.soldier);
        require(shot_test181::launched==1&&command_volley100.epoch==unsigned(order==command100::FireMode::OnCommand)&&
                policy==before&&command_fire_mode100==LONG(order),"Duplicate shot or unwanted squad fire");
        require(std::count_if(replay147::captured.begin(),replay147::captured.end(),
                [](Event e){return e.kind==Kind::land_shot185;})==1,"Rifle release missing from replay");
    }
    field<float>(base,0x15b2448)=old_step;
    w.clips[106]=old_idle;w.clips[127]=old_hold;w.clips[132]=old_fire;equipment_crouch81=0;
    command_reset_volley100();
    std::cout<<"PASS FOTS 194: 6 single shots, six ammo debits and reloads, two On Command volleys, no unit order changes\n";
}

// Acquire while another volley is still cooling down. Use the real mod
// input/pose/shot path with the fixture's camera, marker and animation slots.
static void takeover195(W& w){
    const auto step=field<float>(base,0x15b2448);
    field<float>(base,0x15b2448)=.05f;
    const unsigned ids[]{103,105,106,127,132,133,138,140};
    uintptr_t entries[8][4]{},old[8]{};
    for(unsigned i=0;i<8;++i){
        const auto id=ids[i];old[i]=w.clips[id];
        entries[i][0]=id;entries[i][1]=uintptr_t(id==132?w.fire_asset:w.asset);
        w.clips[id]=uintptr_t(entries[i]);
    }
    unsigned count=0;
    for(const char* key:{"shogun_arrow","shogun_matchlock","boshin_rifle","blinding_grenade"})
    for(auto id:ids){
        const bool bow=!std::strcmp(key,"shogun_arrow");
        start(w,bow,347,3.f);w.name(key);
        const auto actor=w.soldier;
        const auto body=reinterpret_cast<void*>(actor);
        auto& mode=field<unsigned>(actor,0x1f0);
        auto& active=field<uintptr_t>(actor,0x474);
        auto& timer=field<float>(actor,0x390);
        mode=17;timer=.12f;equipment_crouch81=0;
        state->aiming=state->aim_pose=state->fire_request=0;
        bow_family142=bow;command_reset_volley100();
        command_fire_mode100=LONG(command100::FireMode::AtWill);
        const auto before=state->shots_spawned;
        pose(body,nullptr,id,0,0,1.f);
        live_tick(w,101);weapon_tick(actor);
        require(timer>0&&active==w.clips[id]&&!state->aim_pose,"Takeover skipped live reload");
        live_tick(w,102);weapon_tick(actor);
        require(timer>0&&!shot_test181::launched,"Early release during inherited reload");
        live_tick(w,103);weapon_tick(actor);
        require(timer<=0,"Inherited timer blocked");
        for(unsigned tick=104;tick<110;++tick){
            live_tick(w,tick);
            weapon_change_hook(body,nullptr,tick%2?15:17,0,0);
            weapon_play_hook(body,nullptr,tick%2?103:105,0,0,1.f);
            weapon_tick(actor);
            require(mode==8&&!active&&!state->aim_pose,"Volley retook idle stance");
        }
        state->aiming=1;
        live_tick(w,110);weapon_tick(actor);
        if(bow){
            require(active==w.clips[126]&&state->aim_pose==AIM_BOW_DRAWING,"No bow raise");
            // A displaced draw must start again, then complete naturally.
            pose(body,nullptr,138,0,0,1.f);
            live_tick(w,111);weapon_tick(actor);
            require(active==w.clips[126]&&state->aim_pose==AIM_BOW_DRAWING,"Lost draw never recovered");
            stop(body,nullptr);
            live_tick(w,112);weapon_tick(actor);
            require(bow_draw_ready(),"No bow hold");
        }
        require(active==w.clips[124]&&state->aim_pose==AIM_READY,"No personal hold");
        queue(w,request(w),true);
        live_tick(w,113);weapon_tick(actor);
        require(state->weapon_phase==WEAPON_DRAW&&active==w.clips[130],"Personal shot did not begin");
        live_tick(w,114);w.camera(bow);
        if(bow)bow_ticket142={bow_key142(),w.r,.9f,1};
        field<unsigned>(actor,0x1d8)=2;weapon_tick(actor);
        require(state->shots_spawned==before+1&&shot_test181::launched==1&&field<float>(w.formation,0xf78)==2.f&&timer>0,"Shot count, reload or ammo");
        pose(body,nullptr,103,0,0,1.f);
        live_tick(w,115);weapon_tick(actor);
        require(state->weapon_phase==WEAPON_RELOAD,"Turn trapped recoil");
        timer=.08f;
        pose(body,nullptr,106,0,0,1.f);
        live_tick(w,116);weapon_tick(actor);
        require(timer>0&&state->weapon_phase==WEAPON_RELOAD,"Reload cut short");
        live_tick(w,117);weapon_tick(actor);
        require(state->weapon_phase==WEAPON_IDLE&&timer<=0&&!state->release,"Idle trapped finished reload");
        live_tick(w,118);weapon_tick(actor);
        require(state->aim_pose&&shot_test181::launched==1&&field<float>(w.formation,0xf78)==2.f,"Next raise or double shot");
        ++count;
    }
    for(unsigned i=0;i<8;++i)w.clips[ids[i]]=old[i];
    field<float>(base,0x15b2448)=step;
    std::cout<<"PASS 195: "<<count<<" volley takeovers, single releases and second raises\n";
}

static void run(W& w){
    replay_ready_entry188(w);
    w.provide(0x3d2ef0,reinterpret_cast<void*>(&marker));
    w.provide(0x3ca920,reinterpret_cast<void*>(&stop));
    w.provide(0x3e3f50,reinterpret_cast<void*>(&change));
    formation_gait187(w);
    formation_rifle194(w);
    w.provide(0x3d28b0,reinterpret_cast<void*>(&choose));
    takeover195(w);
    sequence(w,false,104,4.f,1.f);
    sequence(w,false,413,2.f,1.f,4);
    sequence(w,true,650,1.f,.35f);
    sequence(w,true,751,3.f,.775f);
    canceled(w);
    fire_on_command(w);
    revolver(w,false);revolver(w,true);
    mounted(w);
}
}
int main(){
    SetUnhandledExceptionFilter(&fault100);
    try {
        shot_test181::World world(nullptr);
        replay_ranged_test185::run(world);
        std::cout<<"PASS replay185 personal ranged recording and playback\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
