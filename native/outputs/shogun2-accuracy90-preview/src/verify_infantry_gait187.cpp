// Single-player formation and firing stances. Native selectors, task requests,
// animation stop, clip clock and stance change operate on private fixture data.
// Integration and contact are supplied separately by verify_personal_pace185.
#include <windows.h>
static SHORT WINAPI no_button187(int){return 0;}
#define GetAsyncKeyState no_button187
#define main commands_fixture187
#include "verify_native_commands100.cpp"
#undef main
#undef GetAsyncKeyState

namespace gait_test187 {
static unsigned late;
static bool run_weapon;
static void __fastcall completed(void* body,void*){
    const auto actor=uintptr_t(body);
    locomotion_mark203(actor);
    if(run_weapon)weapon_tick(actor);
    if(late)field<unsigned>(actor,0x1f0)=late;
}
static bool __fastcall ability(void*,void*,unsigned){return false;}
static void exercise(){
    NativeFixture100 w;
    const auto a=possessed;
    auto* body=reinterpret_cast<void*>(a);
    const auto peer=w.peer;
    unsigned char db[0x40]{},rig[0x44]{},anim[0xa0]{},clip[0x20]{},root[0x60]{};
    std::array<uintptr_t,0x4a3> clips{};
    std::vector<unsigned char> variations(0x4a3*24),switches(93*93*28);
    field<uintptr_t>(uintptr_t(db),0)=uintptr_t(rig);
    field<uintptr_t>(uintptr_t(rig),0x28)=uintptr_t(variations.data());
    field<uintptr_t>(uintptr_t(db),0xc)=uintptr_t(clips.data());
    field<uintptr_t>(a,0x23c)=uintptr_t(db);
    field<uintptr_t>(a,0x240)=uintptr_t(switches.data());
    field<uintptr_t>(uintptr_t(clip),4)=uintptr_t(anim);
    field<unsigned>(uintptr_t(anim),0x64)=3;
    field<uintptr_t>(uintptr_t(root),0x34)=uintptr_t(variations.data());
    original_motion_complete203=reinterpret_cast<UnitTick130>(&completed);
    original_animation_stop82=reinterpret_cast<RangedAction>(base+0x3ca920);
    original_change=reinterpret_cast<ChangeState>(base+0x3e3f50);
    original_play=reinterpret_cast<PlayAnimation>(base+0x3e8b50);
    original_animation_clock=reinterpret_cast<decltype(original_animation_clock)>(base+0x3f0370);
    original_reload_tick=reinterpret_cast<decltype(original_reload_tick)>(base+0x3e1a20);
    field<float>(base,0x15b2448)=.05f;
    auto& mode=field<unsigned>(a,0x1f0);
    auto& action=field<unsigned>(a,0x1d0);
    auto& playing=field<uintptr_t>(a,0x474);
    auto& current=field<unsigned>(a,0x1d4);
    auto& frame=field<unsigned>(a,0x1d8);
    auto& vx=field<float>(a,0x8c);
    auto& vz=field<float>(a,0x94);
    auto& speed=field<float>(a,0x1ac);
    unsigned travel=0,guards=0,tasks=0;
    auto arm=[&](unsigned stance,unsigned id,unsigned input,float pace){
        state->heartbeat=GetTickCount64();state->input=input;
        foot_aim_lower={};combat_presence73={};combat_footwork={};
        mode=stance;current=id;frame=1;late=0;
        field<unsigned>(a,0x1b4)=1;field<float>(a,0x150)=pace;
        const bool strafe=(input&(LEFT|RIGHT))!=0;
        vx=strafe?pace:0;vz=speed=strafe?0:pace;
        field<unsigned>(a,0x244)=!(input&RUN);
        field<unsigned>(uintptr_t(clip),0)=id;clips[id]=uintptr_t(clip);
        playing=id?uintptr_t(clip):0;
        reinterpret_cast<UnitTick130>(base+0x3e4850)(body);
        if(id)action=33;
    };
    auto expect=[&](unsigned expected){
        const float x=vx,z=vz,pace=speed;
        const unsigned time=frame;
        motion_complete203(body,nullptr);
        if(action!=expected||playing)std::cerr<<"expected "<<expected<<" got "<<action
            <<" stance "<<mode<<" clip "<<current<<" input "<<state->input<<'\n';
        require(!playing&&mode<=7&&action==expected,"Inherited combat pose kept the feet still");
        require(vx==x&&vz==z&&speed==pace&&frame==time,"Gait rewrote velocity or frame clock");
        require(!motion_callback_depth&&!motion_completed203,"Movement callback scope leaked");
        ++travel;
    };
    for(unsigned m:{0u,4u,8u,9u,10u,14u,15u,16u,17u}){
        for(unsigned input:{unsigned(FORWARD),unsigned(FORWARD|RUN),unsigned(LEFT),unsigned(RIGHT|RUN)}){
            for(unsigned id:{0u,4u,5u,62u,63u,90u,106u,109u,124u,127u,141u,431u,432u,433u,434u,435u,436u,437u,438u,439u,440u}){
                for(bool delayed:{false,true}){
                    if(delayed&&m<=7)continue;
                    arm(delayed?0:m,id,input,(input&RUN)?4.f:1.5f);
                    if(delayed)late=m;
                    expect((input&RUN?13:8)+(m==4));
                }
            }
        }
    }
    auto protect=[&](){
        const auto active=playing;
        const unsigned old=mode,prior=action,t=frame;
        motion_complete203(body,nullptr);
        require(mode==old&&playing==active&&action==prior&&frame==t,"Protected action or idle was interrupted");
        ++guards;
    };
    for(unsigned m:{8u,9u,10u,14u,15u,16u,17u}){
        for(unsigned id:{0u,4u,5u,62u,63u,90u,124u,431u}){
            arm(m,id,0,1.f);protect();
            arm(m,id,FORWARD|BACKWARD,1.f);protect();
            arm(m,id,FORWARD|RUN,0.f);protect();
            arm(m,id,FORWARD,1.f);
            state->aiming=1;protect();state->aiming=0;
            state->aim_pose=1;protect();state->aim_pose=0;
            state->weapon_phase=WEAPON_RELOAD;protect();state->weapon_phase=0;
            field<float>(a,0x390)=2.f;protect();field<float>(a,0x390)=0;
            state->fire_request=1;protect();state->fire_request=0;
            state->fire_ticket=1;protect();state->fire_ticket=0;
            field<uintptr_t>(a,0x688)=NativeFixture100::ptr(w.peer);protect();field<uintptr_t>(a,0x688)=0;
            field<uintptr_t>(a,0x18)=uintptr_t(root);protect();field<uintptr_t>(a,0x18)=0;
            for(unsigned off:{0x488u,0x489u}){
                field<unsigned char>(a,off)=1;protect();field<unsigned char>(a,off)=0;
            }
            state->release=1;protect();state->release=0;
            auto& serial=field<unsigned>(a,0x1c8);++serial;protect();--serial;
        }
        for(unsigned id:{2u,3u,6u,57u,61u,91u,92u,93u,94u,95u,100u,107u,110u,113u,114u,119u,1079u,125u,126u,128u,129u,130u,131u,132u,133u,134u,138u,231u,430u,441u,758u}){
            arm(m,id,FORWARD|RUN,4.f);protect();
        }
    }
    for(unsigned id:{106u,127u,431u}){
        arm(14,id,FORWARD,1.f);
        clips[id]=0;protect();clips[id]=uintptr_t(clip);
        ++current;protect();--current;
        field<uintptr_t>(uintptr_t(clip),8)=uintptr_t(root);protect();field<uintptr_t>(uintptr_t(clip),8)=0;
        for(unsigned invalid:{0u,4097u}){field<unsigned>(uintptr_t(anim),0x64)=invalid;protect();}
        field<unsigned>(uintptr_t(anim),0x64)=3;
    }
    for(unsigned id:{4u,5u,62u,63u}){
        arm(0,id,RIGHT|RUN,4.f);
        const auto saved=original_animation_stop82;
        original_animation_stop82=nullptr;protect();original_animation_stop82=saved;
        clips[id]=0;protect();clips[id]=uintptr_t(clip);
        ++current;protect();--current;
        frame=3;protect();frame=1;
        for(unsigned bad:{0u,4097u}){field<unsigned>(uintptr_t(anim),0x64)=bad;protect();}
        field<unsigned>(uintptr_t(anim),0x64)=3;
        state->aiming=1;protect();state->aiming=0;
        field<float>(a,0x390)=1.f;protect();field<float>(a,0x390)=0;
        field<uintptr_t>(a,0x688)=NativeFixture100::ptr(w.peer);protect();field<uintptr_t>(a,0x688)=0;
        expect(13);
    }
    // No COMBAT_READY_MELEE variation: the native changer falls back to
    // mode 8. Run the real clip to its last frame before the next movement.
    for(unsigned supported:{0u,1u}){
        field<unsigned>(uintptr_t(variations.data()),109*24+20)=supported;
        arm(0,0,FORWARD|RUN,4.f);
        original_change(body,10,1,0);
        require(mode==(supported?10u:8u),"Unexpected native readiness fallback");
        const auto id=supported?109u:90u;
        field<unsigned>(uintptr_t(clip),0)=id;clips[id]=uintptr_t(clip);
        original_play(body,id,0,0,1.f);
        for(unsigned tick=0;tick<3;++tick)weapon_animation_clock_hook(body,nullptr);
        require(!playing&&current==id&&frame==3&&action==33,"Missing native clip completion");
        expect(13);
    }
    // Let real matchlock tasks request each stance, including kneeling
    // variants. Lowering follows our stance. A volley cannot take aim or reload
    // on behalf of a moving player whose reload timer has already expired.
    unsigned char matchlock[0x240]{},task[0x200]{};
    field<unsigned>(uintptr_t(matchlock),0)=60;
    field<unsigned>(uintptr_t(matchlock),0x60)=100;
    field<float>(uintptr_t(matchlock),0x6c)=200.f;
    field<unsigned>(unit,0xf7c)=10;field<float>(unit,0xf78)=10.f;
    const uintptr_t abilities[]{uintptr_t(&ability)};
    field<uintptr_t>(unit,0xed4)=uintptr_t(abilities);
    field<uintptr_t>(unit,0xf1c)=uintptr_t(matchlock);
    field<uintptr_t>(uintptr_t(task),4)=a;
    field<unsigned>(uintptr_t(variations.data()),0xc44)=1;
    field<unsigned>(uintptr_t(variations.data()),106*24+20)=1;
    arm(0,0,FORWARD,1.5f);
    equipment_prepare_motion81();
    require(weapon_owned(a)&&equipment_ranged_selected81(),"Missing personal matchlock");
    run_weapon=true;
    for(unsigned fn:{0x3d3e30u,0x3d35b0u,0x3d37e0u})for(unsigned low:{0u,1u}){
        for(unsigned tick=0;tick<6;++tick){
            arm(0,0,tick?FORWARD|RUN:FORWARD,tick?4.f:1.5f);
            field<unsigned>(uintptr_t(task),0x48)=low;
            reinterpret_cast<UnitTick130>(base+fn)(task);
            const auto requested=mode;
            const unsigned standing=fn==0x3d3e30?8:fn==0x3d35b0?14:16;
            require(requested==standing+low,"Missing squad request");
            mode=0;
            weapon_change_hook(body,nullptr,requested,0,0);
            require(mode==(standing==8?8u:0u),"Formation took control of moving weapon");
            // Direct gait normalization skips playback and must still work.
            weapon_change_hook(body,nullptr,requested,1,0);
            require(mode==standing,"Direct stance normalization lost");
            equipment_prepare_motion81();
            release_locomotion_idle(a);
            reinterpret_cast<UnitTick130>(base+0x3e4850)(body);
            expect(tick?13:8);
            require(!state->aiming&&!state->aim_pose&&!state->weapon_phase&&!state->shot_error&&
                !state->release&&!state->fire_ticket&&!state->fire_request,"Unrequested personal action");
            ++field<unsigned>(field<uintptr_t>(environment,8),0x50);
            ++tasks;
        }
    }
    require(peer==w.peer,"Another soldier changed");
    std::cout<<"PASS infantry gait 187 "<<travel<<" moving poses including "<<tasks
             <<" native matchlock tasks, "<<guards<<" protected cases, stance fallback and real clip clock. "
             <<"Synthetic rigs and measured velocity. No live battle.\n";
}
}
int main(){
    SetUnhandledExceptionFilter(&fault100);
    try{gait_test187::exercise();return 0;}
    catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
