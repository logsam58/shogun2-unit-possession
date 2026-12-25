#pragma once
#include <intrin.h>
// These are two distinct native waits. 1aef50 asks whether any member of
// the unit is still moving before its firing-state decision. 3b2d90 asks
// the personal fire task to wait for that actor's movement to settle.
// Manual control never promises to finish the AI's destination. Exempt
// only its proved ranged subject, only in these firing contexts; do not
// alter the actor's physical flag, formation roster or the unit fire mode.
using RangedSettled128=bool(__cdecl*)(uintptr_t);
static RangedSettled128 original_ranged_settled128;
static RangedGate original_ranged_position128;
static volatile LONG unit_position_bypasses128,task_position_bypasses128;
// Full adapter initialization supplies the camera/lease ownership policy.
// Isolated weapon users retain their narrower personal weapon policy.
static bool(*unit_position_owner147)(uintptr_t);
static bool ranged_position_owned128(uintptr_t actor){
#ifdef S2_NETWORK_POSE181
    // Matched possession uses the same shared identity on every peer.
    if(network_pose181::owns_ranged(actor))return true;
#endif
    // This predicate runs over native rosters. Reject unrelated subjects before
    // the full proof (especially its rider/horse branch); never cache authority.
    __try {
        if(!actor||!possessed)return false;
        if(actor!=possessed&&(!weapon_mounted()||actor!=field<uintptr_t>(possessed,0x210)))return false;
        return state&&GetTickCount64()-state->heartbeat<=500&&ranged_subject_owned(actor);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool __cdecl ranged_settled128(uintptr_t actor){
    auto caller=reinterpret_cast<uintptr_t>(_ReturnAddress());
    if(caller==base+0x1aef82&&(
#ifdef S2_NETWORK_POSE181
        network_pose181::owns_ranged(actor)||
#endif
        (unit_position_owner147?unit_position_owner147(actor):ranged_position_owned128(actor)))){
        InterlockedIncrement(&unit_position_bypasses128);return true;
    }
    return original_ranged_settled128(actor);
}
static bool __fastcall ranged_position128(void* task,void*){
    bool owned=false;
    __try {owned=ranged_position_owned128(field<uintptr_t>(reinterpret_cast<uintptr_t>(task),4));}
    __except(EXCEPTION_EXECUTE_HANDLER){}
    if(owned){InterlockedIncrement(&task_position_bypasses128);return true;}
    return original_ranged_position128(task);
}
// The group checks below call actor vtable +f8 directly. The task-local
// reload gates never see these queries. Keep the soldier's own timer, all
// other callers (including actual shot eligibility), and every peer native.
static RangedGate original_foot_reload196,original_mount_reload196;
static bool squad_reload_member196(uintptr_t subject,uintptr_t caller){
    if(caller!=base+0x17365a&&caller!=base+0x178876&&caller!=base+0x1a684d)return false;
    return unit_position_owner147?unit_position_owner147(subject):ranged_position_owned128(subject);
}
static bool __fastcall foot_reload196(void* actor,void*){
    const auto caller=reinterpret_cast<uintptr_t>(_ReturnAddress());
    return original_foot_reload196(actor)||squad_reload_member196(uintptr_t(actor),caller);
}
static bool __fastcall mount_reload196(void* actor,void*){
    const auto caller=reinterpret_cast<uintptr_t>(_ReturnAddress());
    return original_mount_reload196(actor)||squad_reload_member196(uintptr_t(actor),caller);
}
static void create_ranged_position128(){
    // Verify each indirect CALL and its result branch on the admitted image.
    const unsigned char foot[]={0xf3,0x0f,0x10,0x81,0x90,3,0,0,0x0f,0x2f,5};
    const unsigned char mount[]={0x56,0x57,0x8b,0xf9,0x8b,0xb7,0xd0,6,0,0,0x8b,0x87,0xcc,6,0,0};
    const unsigned char check[]={0x8b,0x80,0xf8,0,0,0,0xff,0xd0,0x84,0xc0,0x74};
    require(!memcmp(reinterpret_cast<void*>(base+0x315c10),foot,sizeof foot)&&
            !memcmp(reinterpret_cast<void*>(base+0x472e60),mount,sizeof mount),"Native reload predicates differ");
    for(unsigned after:{0x17365au,0x178876u,0x1a684du})
        require(!memcmp(reinterpret_cast<void*>(base+after-8),check,sizeof check)&&
                field<unsigned char>(base+after,3)==(after==0x17365a?0x13:0x12),"Native squad reload check differs");
    require(MH_CreateHook(reinterpret_cast<void*>(base+0x315c10),reinterpret_cast<void*>(&foot_reload196),reinterpret_cast<void**>(&original_foot_reload196))==MH_OK,"Soldier reload hook failed");
    require(MH_CreateHook(reinterpret_cast<void*>(base+0x472e60),reinterpret_cast<void*>(&mount_reload196),reinterpret_cast<void**>(&original_mount_reload196))==MH_OK,"Mount reload hook failed");
    const unsigned char subject[]={0x8b,0x44,0x24,4,0x80,0xb8,0x1f,1,0,0,1,0x0f,0x94,0xc0,0xc3};
    const unsigned char task[]={0x8b,0x41,4,0x8a,0x80,0x1f,1,0,0,0xc3};
    const unsigned char call[]={0xe8,0xde,0x0a,0x22,0,0x83,0xc4,4,0x84,0xc0};
    require(!memcmp(reinterpret_cast<void*>(base+0x3cfa60),subject,sizeof subject)&&
        !memcmp(reinterpret_cast<void*>(base+0x3d41d0),task,sizeof task)&&
        !memcmp(reinterpret_cast<void*>(base+0x1aef7d),call,sizeof call),"Native firing position signatures differ");
    require(MH_CreateHook(reinterpret_cast<void*>(base+0x3cfa60),reinterpret_cast<void*>(&ranged_settled128),reinterpret_cast<void**>(&original_ranged_settled128))==MH_OK,"Unit firing position hook failed");
    require(MH_CreateHook(reinterpret_cast<void*>(base+0x3d41d0),reinterpret_cast<void*>(&ranged_position128),reinterpret_cast<void**>(&original_ranged_position128))==MH_OK,"Personal firing position hook failed");
}
