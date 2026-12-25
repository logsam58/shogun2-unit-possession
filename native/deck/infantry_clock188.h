#pragma once
// The engine publishes two speeds. Its foot cycles use the forward component,
// which falls to zero when moving sideways or backwards. Use the interpolated
// ground speed for that one render sample. Never change movement, the actor's
// speed fields, the published history, the skeleton or the game clock.
namespace footclock188 {
constexpr unsigned solo=0;
#ifdef S2_NETWORK_POSE181
constexpr unsigned replay=1,peer=2,count=peer+coop181::seats;
#else
constexpr unsigned count=1;
#endif
struct Step {
    uintptr_t actor,battle,common,formation;
    unsigned serial,unit_id,tick,simulation,action,generation,cohort;
};
static SRWLOCK lock=SRWLOCK_INIT;
static Step steps[count];
static volatile LONG candidates[count];
static bool gait(unsigned id){
    return id==8||id==9||id==12||id==13||id==14; // walk, trained walk, sneak, run, trained run
}
// Publish only after successful personal movement. Workers can hand off a
// soldier between frames, so the renderer rechecks identity and ownership.
static void publish(uintptr_t actor,unsigned slot,unsigned generation,unsigned cohort=0){
    if(!actor||slot>=count)return;
    const auto action=field<unsigned>(actor,0x1d0);
    if(!gait(action))return;
    const auto battle=field<uintptr_t>(actor,0x28),formation=field<uintptr_t>(actor,0x214);
    const auto common=battle?field<uintptr_t>(battle,8):0;
    if(!common||!formation)return;
    const Step current{actor,battle,common,formation,field<unsigned>(actor,0x1c8),field<unsigned>(formation,4),
        field<unsigned>(battle,0x282bc),field<unsigned>(common,0x50),action,generation,cohort};
    AcquireSRWLockExclusive(&lock);
    steps[slot]=current;
    InterlockedExchange(&candidates[slot],LONG(actor));
    ReleaseSRWLockExclusive(&lock);
}
static bool owner(const Step&,unsigned);
static bool current(uintptr_t actor,uintptr_t battle,unsigned action){
    for(unsigned slot=0;slot<count;++slot){
        if(uintptr_t(candidates[slot])!=actor)continue;
        AcquireSRWLockShared(&lock);
        const Step s=steps[slot];
        ReleaseSRWLockShared(&lock);
        if(s.actor!=actor||s.battle!=battle||s.action!=action||!battle||
           field<uintptr_t>(actor,0x28)!=battle||field<uintptr_t>(battle,8)!=s.common||
           field<uintptr_t>(actor,0x214)!=s.formation||field<unsigned>(s.formation,4)!=s.unit_id||
           field<unsigned>(actor,0x1c8)!=s.serial||field<unsigned>(battle,0x282bc)-s.tick>1||
           field<unsigned>(s.common,0x50)-s.simulation>1)continue;
        if(owner(s,slot))return true;
    }
    return false;
}
struct Scope {uintptr_t holder,view;};
static __declspec(thread) Scope scope;
using Interpolate=uintptr_t (__thiscall*)(void*,uintptr_t,float);
static Interpolate original;
static void sample(uintptr_t clock,uintptr_t out){
    const auto holder=scope.holder;
    if(!holder||!scope.view)return;
    const auto action=field<unsigned>(out-0x28,0);
    if(!gait(action)||field<uintptr_t>(out-0x60,0)!=holder)return;
    const float planar=field<float>(out,8),forward=field<float>(out,0);
    if(!std::isfinite(planar)||!std::isfinite(forward)||forward<0.f||planar<.01f||
       planar>100.f||planar<=forward)return;
    const auto actor=field<uintptr_t>(holder,8),aux=field<uintptr_t>(holder,0x18);
    const auto motion=field<uintptr_t>(holder,0xe4);
    if(!actor||!aux||aux+0x1c!=clock||field<uintptr_t>(aux,0)!=actor||
       field<uintptr_t>(holder,0x14)!=scope.view||field<uintptr_t>(holder,0x20)||
       !motion||field<unsigned>(motion,0x1c)!=6||!current(actor,field<uintptr_t>(holder,4),action))return;
    if(field<unsigned>(actor,0x1d0)!=action||field<unsigned>(actor,0x1f0)>5||
       field<uintptr_t>(actor,0x18)||field<uintptr_t>(actor,0x210)||field<uintptr_t>(actor,0x474)||
       field<uintptr_t>(actor,0x688)||field<unsigned char>(actor,0x488)||field<unsigned char>(actor,0x489)||
       !(field<float>(actor,0x390)<=0.f))return;
    field<float>(out,0)=planar;
}
// 4c31f0 is shared with other callers. 4dd950 passes a 0x68-byte temporary
// in its own stack frame. Verify that exact call, result and stack layout.
static __declspec(noinline) uintptr_t __fastcall interpolate(void* clock,void*,uintptr_t out,float at){
    const auto caller=uintptr_t(_ReturnAddress()),ret=uintptr_t(_AddressOfReturnAddress());
    const auto result=original(clock,out,at);
    if(caller==base+0x4ddff7&&out&&result==out&&out==ret+0xd4){
        __try{sample(uintptr_t(clock),out);}__except(EXCEPTION_EXECUTE_HANDLER){}
    }
    return result;
}
static void create(){
    const unsigned char expected[]={0x83,0xec,0x64,0x56,0x57,0x8b,0xf9,0xf3,0x0f,0x10,0x47,8};
    const unsigned char call[]={0xe8,0xf9,0x51,0xfe,0xff};
    require(!memcmp(reinterpret_cast<void*>(base+0x4c31f0),expected,sizeof expected)&&
            !memcmp(reinterpret_cast<void*>(base+0x4ddff7-sizeof call),call,sizeof call),"Foot clock interpolation differs");
    require(MH_CreateHook(reinterpret_cast<void*>(base+0x4c31f0),reinterpret_cast<void*>(&interpolate),
                          reinterpret_cast<void**>(&original))==MH_OK,"Foot clock hook failed");
}
}
