// A zero-filled transition table cannot reproduce the lost-gait loop.
// Populate the actual source/destination rows, let native readiness select
// a clip, advance it and run the real movement detour for every update.
// The terrain, formation, animation records and input are private fixtures.
#include <windows.h>
static SHORT WINAPI no_input188(int){return 0;}
#define GetAsyncKeyState no_input188
#define S2_READY_ENTRY188
#include "verify_personal_pace185.cpp"
#undef GetAsyncKeyState

constexpr DWORD captured=0xe1000188;
static unsigned sample_action{};
static void __fastcall published(void*,void*){}
// Exit at the animation graph lookup, after the actual engine has advanced
// its persistent gait timer. No skeleton, mesh, graphics service or window.
static void __fastcall capture(void*,void*,unsigned action){
    sample_action=action;
    RaiseException(captured,0,0,nullptr);
}
static bool sample(uintptr_t holder,uintptr_t view,unsigned tick,float render_frac){
    float eye[3]{};
    using Render=void(__thiscall*)(void*,void*,void*,void*,int,int,float*,float,unsigned);
    sample_action=~0u;
    __try{
        reinterpret_cast<Render>(base+0x4dd950)(reinterpret_cast<void*>(holder),
            nullptr,nullptr,reinterpret_cast<void*>(view),1,tick,eye,render_frac,0);
    }__except(GetExceptionCode()==captured?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){
        return true;
    }
    return false;
}
int main(){
    SetUnhandledExceptionFilter(&fault100);
    try {
        using namespace pace_test185;
        World w;
        const auto a=possessed;
        auto* body=reinterpret_cast<void*>(a);
        unsigned char db[0x60]{},rig[0x60]{},anim[0x110]{},slot[0x30]{};
        std::vector<unsigned char> metadata(0x4a3*24),switches(93*93*28);
        uintptr_t clips[0x4a3]{};
        field<uintptr_t>(a,0x23c)=uintptr_t(db);
        field<uintptr_t>(a,0x240)=uintptr_t(switches.data());
        field<uintptr_t>(uintptr_t(db),0)=uintptr_t(rig);
        field<uintptr_t>(uintptr_t(rig),0x28)=uintptr_t(metadata.data());
        field<uintptr_t>(uintptr_t(db),0xc)=uintptr_t(clips);
        field<uintptr_t>(uintptr_t(slot),4)=uintptr_t(anim);
        field<unsigned>(uintptr_t(anim),0x64)=20;
        field<unsigned>(uintptr_t(metadata.data()),109*24+20)=1;

        original_reload_tick=reinterpret_cast<RangedAction>(base+0x3e1a20);
        original_motion_complete203=reinterpret_cast<UnitTick130>(base+0x366a10);
        require(MH_Initialize()==MH_OK,"Start private hooks");
        create_mounted_render_hooks70();
        require(footclock188::original&&original_holder_refresh70&&original_sample_pose70,"Missing rendering hooks");
        require(MH_CreateHook(reinterpret_cast<void*>(base+0x3e3f50),reinterpret_cast<void*>(&weapon_change_hook),reinterpret_cast<void**>(&original_change))==MH_OK&&
            MH_CreateHook(reinterpret_cast<void*>(base+0x3e8b50),reinterpret_cast<void*>(&weapon_play_hook),reinterpret_cast<void**>(&original_play))==MH_OK&&
            MH_CreateHook(reinterpret_cast<void*>(base+0x3ca920),reinterpret_cast<void*>(&weapon_animation_stop_hook82),reinterpret_cast<void**>(&original_animation_stop82))==MH_OK&&
            MH_CreateHook(reinterpret_cast<void*>(base+0x3f0370),reinterpret_cast<void*>(&weapon_animation_clock_hook),reinterpret_cast<void**>(&original_animation_clock))==MH_OK&&
            MH_CreateHook(reinterpret_cast<void*>(base+0x367600),reinterpret_cast<void*>(&detour),reinterpret_cast<void**>(&original))==MH_OK&&
            MH_EnableHook(MH_ALL_HOOKS)==MH_OK,"Cannot install private production integration");

        const auto player=reinterpret_cast<UnitTick130>(base+0x3dda00);
        field<unsigned>(uintptr_t(metadata.data()),0xc44)=1;
        unsigned char matchlock[0x240]{},task[0x200]{};
        field<uintptr_t>(uintptr_t(task),4)=a;
        const auto request=reinterpret_cast<UnitTick130>(base+0x3d3e30);
        const auto melee=reinterpret_cast<ChangeState>(base+0x3e3f50);
        auto& seed=field<unsigned>(P::ptr(w.f.common),0x48);
        field<unsigned>(uintptr_t(matchlock),0)=60;
        field<unsigned>(uintptr_t(matchlock),0x60)=100;
        field<float>(uintptr_t(matchlock),0x6c)=200.f;
        field<unsigned>(unit,0xf7c)=10;field<float>(unit,0xf78)=10.f;
        const uintptr_t abilities[]{uintptr_t(&no_ability)};
        field<uintptr_t>(unit,0xed4)=uintptr_t(abilities);
        field<uintptr_t>(unit,0xf1c)=uintptr_t(matchlock);
        field<unsigned char>(unit,0xead)=0;
        unsigned char ranged_ready[0x20]{},melee_ready[0x20]{};
        for(unsigned id:{90u,109u}){
            const auto p=id==90?uintptr_t(ranged_ready):uintptr_t(melee_ready);
            field<unsigned>(p,0)=id;field<uintptr_t>(p,4)=uintptr_t(anim);clips[id]=p;
            field<unsigned>(uintptr_t(metadata.data()),id*24+20)=1;
        }
        auto& mode=field<unsigned>(a,0x1f0);
        auto& action=field<unsigned>(a,0x1d0);
        auto& id=field<unsigned>(a,0x1d4);
        auto& frame=field<unsigned>(a,0x1d8);
        auto& playing=field<uintptr_t>(a,0x474);
        mode=0;playing=0;state->heartbeat=GetTickCount64();
        equipment_prepare_motion81();
        require(weapon_owned(a)&&equipment_ranged_selected81(),"Unowned fixture");
        struct Request {unsigned from,to,clip,frames;};
        const Request cases[]={{0,8,4,17},{0,10,5,10},{4,8,62,17},{4,10,63,10}};
        unsigned bad=0,total=0,control=0,distance_failures=0;
        for(auto row:cases){
          for(unsigned start:{0u,4u}){
              const auto sw=uintptr_t(switches.data())+(start*93+row.to)*28;
              field<unsigned>(sw,0)=row.clip;
              field<unsigned>(sw,24)=1;
          }
          field<unsigned>(uintptr_t(metadata.data()),row.clip*24+20)=1;
          field<unsigned>(uintptr_t(slot),0)=row.clip;
          field<unsigned>(uintptr_t(anim),0x64)=row.frames;
          clips[row.clip]=uintptr_t(slot);
          for(int joined:{0,1})for(int follow:{0,1})for(int run:{0,1}){
            w.join(joined);
            field<float>(w.main_squad,0x2774)=follow?.6f:1.f;
            field<float>(unit,0xbb0)=follow?.65f:1.f;
            state->follow=follow;
            state->input=FORWARD|(run?RUN:0);
            field<float>(a,0x50)=10;
            field<float>(a,0x4c)=0;
            for(unsigned i=0;i<4;++i)field<float>(w.members[i],0x94)=0;
            mode=row.from;playing=0;id=run?13:11;frame=0;
            unsigned errors=0,uncontrolled=0,started=0;
            float distance=0;
            std::string pattern;
            for(int tick=-20;tick<int(3*row.frames);++tick){
                state->heartbeat=GetTickCount64();
                ++field<unsigned>(environment,0x282bc);
                ++field<unsigned>(P::ptr(w.f.common),0x50);
                const auto before=state->controlled_updates;
                const auto z=field<float>(a,0x50);
                field<unsigned>(a,0x1b4)=1;
                field<float>(a,0x74)=field<float>(a,0x7c)=0;
                if(tick>=0){
                    const auto prior=seed;
                    if(row.to==8)request(task);
                    else melee(body,row.to,0,0);
                    if(playing&&!frame){
                        require(id==row.clip&&mode==row.to&&seed!=prior,"Missing native ready entry or variation draw");
                        ++started;
                    }
                    if(playing)player(body);
                }
                motion_complete203(body,nullptr);
                if(tick<0)continue;
                if(state->controlled_updates!=before+1)++uncontrolled;
                distance+=field<float>(a,0x50)-z;
                bool missed=(run?(action!=13&&action!=14):(action!=8&&action!=9))||playing;
                if(missed)++errors;
                pattern.push_back(missed?'X':run?'R':'W');
                ++total;
            }
            if(!started)throw std::runtime_error("Populated stance table never selected a clip");
            if(std::abs(distance-(run?4.f:1.5f)*dt*(3*row.frames))>.003f)++distance_failures;
            if(errors||uncontrolled)std::cerr<<"ready "<<row.clip<<" follow "<<follow<<" joined "<<joined
                <<" run "<<run<<" distance "<<distance<<" wrong "<<errors<<" uncontrolled "<<uncontrolled
                <<" starts "<<started<<" pattern "<<pattern<<"\n";
            bad+=errors;control+=uncontrolled;
          }
        }
        std::cout<<"Combat-ready 188, "<<total<<" measured ticks, "<<bad<<" wrong poses, "<<distance_failures<<" distance failures, "<<control<<" missed inputs\n";
        require(total==1296&&!bad&&!distance_failures&&!control,"Combat-ready transition displaced real locomotion");
        field<unsigned>(base,0x17998c0)=0x4a3;
        field<unsigned char>(a,0x30)=1;field<unsigned char>(a,0xa0)=1;
        field<unsigned>(a,0x1dc)=1;
        using Publish=void(__thiscall*)(void*,void*,void*,float,unsigned);
        auto publish=reinterpret_cast<Publish>(base+0x4f6e20);
        field<float>(base,0x1bd9564)=1.f;
        field<unsigned>(environment,0x282ac)=50;
        unsigned char h[0x400]{},v[0x300]{},blob[0x240]{},vt[0x100]{},speed[0x120]{},owner[0x300]{},motion[0x90]{};
        uintptr_t holder=uintptr_t(h),view=uintptr_t(v),aux=uintptr_t(blob),mov=uintptr_t(motion),meta=uintptr_t(speed);
        field<uintptr_t>(aux,0)=a;
        field<uintptr_t>(holder,0)=uintptr_t(vt);
        field<uintptr_t>(uintptr_t(vt),0x5c)=uintptr_t(&capture);
        field<uintptr_t>(uintptr_t(vt),0x7c)=uintptr_t(&published);
        field<uintptr_t>(holder,4)=environment;
        field<uintptr_t>(holder,8)=a;
        field<uintptr_t>(holder,0x14)=view;
        field<uintptr_t>(holder,0x18)=aux;
        field<float>(holder,0xc0)=1;
        field<unsigned>(holder,0xd0)=field<unsigned>(base,0x179bcf4)^1;
        field<uintptr_t>(holder,0xe4)=mov;
        field<unsigned>(mov,0x1c)=6;
        field<uintptr_t>(mov,0x50)=meta;
        field<float>(meta,0x4c)=1.f;
        field<float>(view,0x80)=field<float>(aux,0x1c)=dt;
        field<float>(view,0x88)=field<float>(aux,0x24)=40960.f;
        field<uintptr_t>(view,0xec)=uintptr_t(owner);
        field<unsigned>(view,0xf0)=~0u;
        field<unsigned>(view,0x10c)=field<unsigned>(base,0x179bcf8);
        field<uintptr_t>(view,0x114)=uintptr_t(rig);
        field<float>(uintptr_t(owner),0x1c0)=1000.f;
        auto& phase=field<float>(view,0x108);
        unsigned serial{};
        unsigned char sneak[32]{};
        field<unsigned>(uintptr_t(sneak),0)=sneak_cycle;
        field<uintptr_t>(uintptr_t(sneak),4)=uintptr_t(anim);
        constexpr unsigned directions[]={FORWARD,FORWARD|LEFT,FORWARD|RIGHT,BACKWARD,LEFT,RIGHT,
                                         BACKWARD|RIGHT,BACKWARD|LEFT};
        w.join(true);
        state->follow=0;
        field<float>(w.main_squad,0x2774)=field<float>(unit,0xbb0)=1.f;
        unsigned rendered=0;
        for(const auto row:cases){
            const auto sw=uintptr_t(switches.data())+(row.from*93+row.to)*28;
            field<unsigned>(sw,0)=row.clip;
            field<unsigned>(sw,24)=1;
            field<unsigned>(uintptr_t(slot),0)=row.clip;
            field<unsigned>(uintptr_t(anim),0x64)=row.frames;
            clips[row.clip]=uintptr_t(slot);
            for(unsigned form:{0u,1u,2u})for(unsigned keys:directions){
                const bool slow=form==2,run=form==1;
                clips[sneak_cycle]=slow?uintptr_t(sneak):0;
                const float pace=run?4.f:1.5f;
                field<float>(meta,0x60)=pace;
                mode=action=id=frame=playing=0;
                field<float>(a,0x50)=field<float>(a,0x48)=0.f;
                field<float>(a,0x8c)=field<float>(a,0x94)=0.f;
                field<float>(a,0x154)=field<float>(a,0x1ac)=phase=0.f;
                state->input=keys|(run?RUN:0);
                for(unsigned tick=0;tick<40;++tick){
                    ++field<unsigned>(P::ptr(w.f.common),0x50);
                    ++field<unsigned>(environment,0x282bc);
                    state->heartbeat=GetTickCount64();
                    field<unsigned char>(a,0x120)=0;
                    field<unsigned>(a,0x1b4)=slow?forest_terrain:1;
                    if(mode!=row.from)original_change(body,row.from,1,0);
                    if(row.to==8)request(task);
                    else melee(body,row.to,0,0);
                    require(playing&&id==row.clip&&mode==row.to&&!frame,"Render fixture missed a stance transition");
                    player(body);
                    motion_complete203(body,nullptr);
                    require(!playing&&action==(slow?12u:run?13u:8u),"Unexpected gait at publication");
                    publish(h,v,blob,1.f,1);
                    for(unsigned sub=0;sub<3;++sub){
                        field<unsigned>(environment,0x282ac)=sub==1?34u:33u;
                        const float prior=phase,projection=field<float>(a,0x154);
                        unsigned char copy[sizeof(blob)];
                        memcpy(copy,blob,sizeof copy);
                        require(sample(holder,view,++serial,float(sub+1)*dt/3)&&sample_action==action,
                                "Native graph missed the published gait");
                        require(!footclock188::scope.holder&&!footclock188::scope.view,"Nested render scope leaked");
                        require(!memcmp(copy,blob,sizeof copy)&&field<float>(a,0x154)==projection,
                                "Render callback modified simulation or shared history");
                        require(phase>prior,"Gait selected but animation time stalled");
                        ++rendered;
                    }
                }
                // The fixture's native stride rate is normalized by its
                // movement descriptor. Check continuity, including diagonals.
                const auto distance=std::hypot(field<float>(a,0x50),field<float>(a,0x48));
                require(std::abs(phase*pace-distance)<.012f,"Animation clock drifted from travel");
            }
        }
        require(rendered==11520,"Missing render cases");
        std::cout<<"PASS "<<rendered<<" interpolated walk, run and sneak samples in eight directions. "
                 <<"Native graph lookup, synthetic world and rig, no mesh draw.\n";
        // No prior publication can authorize a different actor or action.
        // Exercise re-entry and unwinding with a real interpolator call.
        const auto peer=pace_test185::P::ptr(w.f.peer);
        const auto common=field<uintptr_t>(environment,8);
        field<float>(meta,0x60)=1.5f;
        field<unsigned>(environment,0x282ac)=33u;
        field<float>(a,0x154)=0;
        field<float>(a,0x94)=0;
        field<float>(a,0x8c)=1.5f;
        field<float>(a,0x1ac)=1.5f;
        field<unsigned>(a,0x1dc)=0;
        state->input=LEFT;
        const auto stage=[&](unsigned role=8){
            mode=(role==12?5u:role==9||role==14?4u:0u);action=role;
            publish(h,v,blob,1.f,1);
            footclock188::publish(a,footclock188::solo,possession_lease.generation);
        };
        unsigned probes=0;
        auto probe_clock=[&](const char* label,bool expect,float rate=1.f){
            state->heartbeat=GetTickCount64();
            unsigned char copy[sizeof(blob)];memcpy(copy,blob,sizeof copy);
            unsigned char actor_copy[0x700];memcpy(actor_copy,body,sizeof actor_copy);
            const auto old=phase=.0f;
            footclock188::scope={a,peer};
            const bool taken=sample(holder,view,++serial,.025f);
            const bool restored=footclock188::scope.holder==a&&footclock188::scope.view==peer;
            footclock188::scope={};
            if(!taken||!restored||!std::isfinite(phase)||std::fabs(phase-old-(expect?.033f*rate:0.f))>.00002f||
               memcmp(copy,blob,sizeof copy)||memcmp(actor_copy,body,sizeof actor_copy)){
                std::cerr<<"FAIL protected renderer "<<label<<" advanced "<<phase-old<<" expect "<<expect
                  <<" graph "<<taken<<" restored "<<restored<<" active "<<footclock188::current(a,environment,action)<<"\n";
                throw std::runtime_error("Protected fixture failed");
            }
            ++probes;
        };
        stage();
        for(unsigned role:{8u,9u,12u,13u,14u,18u,27u,31u,33u}){
            stage(role);
            const auto label=std::string("role ")+std::to_string(role);
            probe_clock(label.c_str(),role==8||role==9||role==12||role==13||role==14);
        }
        stage();
        ++state->lease_generation;probe_clock("stale state lease",false);--state->lease_generation;
        ++possession_lease.generation;probe_clock("stale possession lease",false);--possession_lease.generation;
        ++field<unsigned>(a,0x1c8);probe_clock("wrong serial",false);--field<unsigned>(a,0x1c8);
        ++field<unsigned>(unit,4);probe_clock("wrong formation",false);--field<unsigned>(unit,4);
        field<uintptr_t>(holder,8)=peer;probe_clock("wrong holder actor",false);field<uintptr_t>(holder,8)=a;
        auto other_environment=w.f.env;
        field<uintptr_t>(holder,4)=pace_test185::P::ptr(other_environment);probe_clock("wrong holder battle",false);field<uintptr_t>(holder,4)=environment;
        field<uintptr_t>(holder,0x14)=uintptr_t(owner);probe_clock("wrong view",false);field<uintptr_t>(holder,0x14)=view;
        field<uintptr_t>(aux,0)=peer;probe_clock("wrong auxiliary actor",false);field<uintptr_t>(aux,0)=a;
        field<unsigned>(mov,0x1c)=0x11;probe_clock("different native motion class",false);field<unsigned>(mov,0x1c)=6;
        action=33;probe_clock("stale displayed gait",false);action=8;
        state->aiming=1;probe_clock("aiming",false);state->aiming=0;
        state->aim_pose=1;probe_clock("held draw",false);state->aim_pose=0;
        state->weapon_phase=WEAPON_RELOAD;probe_clock("reload",false);state->weapon_phase=0;
        state->fire_request=1;probe_clock("shot request",false);state->fire_request=0;
        state->fire_ticket=1;probe_clock("shot ticket",false);state->fire_ticket=0;
        mode=8;probe_clock("non-gait stance",false);mode=0;
        playing=uintptr_t(slot);probe_clock("active clip",false);playing=0;
        field<uintptr_t>(a,0x688)=a;probe_clock("combat",false);field<uintptr_t>(a,0x688)=0;
        field<uintptr_t>(a,0x18)=a;probe_clock("wall",false);field<uintptr_t>(a,0x18)=0;
        field<uintptr_t>(a,0x210)=peer;probe_clock("attached",false);field<uintptr_t>(a,0x210)=0;
        field<unsigned char>(a,0x488)=1;probe_clock("turn 1",false);field<unsigned char>(a,0x488)=0;
        field<unsigned char>(a,0x489)=1;probe_clock("turn 2",false);field<unsigned char>(a,0x489)=0;
        field<float>(a,0x390)=.2f;probe_clock("recoil",false);field<float>(a,0x390)=0;
        possession_lease.identity.mount=peer;probe_clock("mount",false);possession_lease.identity.mount=0;
        ++field<unsigned>(environment,0x282bc);probe_clock("one tick overlap",true);
        ++field<unsigned>(environment,0x282bc);probe_clock("expired tick",false);
        stage();field<unsigned>(common,0x50)+=2;probe_clock("expired simulation",false);
        stage();
        for(float p:{-1.f,0.f,.009f,NAN,INFINITY,101.f}){
            field<float>(aux,0x34)=field<float>(aux,0x9c)=p;probe_clock("bad or no planar speed",false);
        }
        field<float>(aux,0x34)=field<float>(aux,0x9c)=1.5f;
        field<float>(aux,0x2c)=field<float>(aux,0x94)=2.f;
        probe_clock("larger forward speed untouched",true,2.f/1.5f);
        field<float>(aux,0x2c)=field<float>(aux,0x94)=0;
        probe_clock("positive recovery",true);
        unsigned char result[0x68]{};
        footclock188::scope={holder,view};
        require(reinterpret_cast<footclock188::Interpolate>(base+0x4c31f0)(blob+0x1c,uintptr_t(result),.05f)==uintptr_t(result),
            "Unrelated caller return pointer");
        require(field<float>(uintptr_t(result),0)==0&&field<float>(uintptr_t(result),8)==1.5f,"Unrelated caller speed");
        footclock188::scope={};
        require(probes==44,"Guard case missing");
        std::cout<<"PASS "<<probes<<" production protected and positive probes and unrelated caller.\n";
        require(MH_DisableHook(MH_ALL_HOOKS)==MH_OK&&MH_Uninitialize()==MH_OK,"Unhook private motion");
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
