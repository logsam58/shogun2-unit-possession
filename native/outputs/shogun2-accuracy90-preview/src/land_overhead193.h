#pragma once
namespace land_camera193 {
// A guest can get this frame before a soldier matrix or camera input.
// Establish the window thread only. Entry still checks the selected
// formation, camera lifetime and permission to control that formation.
static void observe(uintptr_t camera){
    if(!state||!enabled||state->mode!=ARMED||!state->acquire||state->release||state->stop||
       state->camera_callback_thread||!input_window||GetForegroundWindow()!=input_window||
       !camera||camera_callback_depth||entry_attempted||deck_entry_dispatch181)return;
    DWORD pid=0;
    const DWORD thread=GetWindowThreadProcessId(input_window,&pid);
    if(pid!=GetCurrentProcessId()||!thread||thread!=GetCurrentThreadId()||thread!=state->window_thread||
       (state->camera_input_thread&&state->camera_input_thread!=thread))return;
    __try{
        const auto root=field<uintptr_t>(base,0x1bc8180);
        const auto env=root&&field<uintptr_t>(root,0)==base+0x170d284?field<uintptr_t>(root,0x110):0;
        const auto manager=env?field<uintptr_t>(env,0x281fc):0;
        if(!manager||field<uintptr_t>(manager,0)!=base+0x15d26fc||
           field<uintptr_t>(manager,0x8cc)!=camera||field<uintptr_t>(manager,0x8e0)!=camera||
           field<uintptr_t>(camera,0)!=base+0x15d1a74)return;
        const auto selected=field<uintptr_t>(env,0x2826c);
        const auto owner=selected?field<uintptr_t>(selected,0x4a8):0;
        const auto group=owner?owner+0xb0:0;
        if(!group||field<uintptr_t>(group,0)!=base+0x15c4da0)return;
        if(!single_land193(group)||!entry_scope190.battle||
           entry_scope190.battle.environment!=env||!entry_same190(GetTickCount64()))return;
        InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(&state->camera_callback_thread),LONG(thread),0);
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}
static bool __fastcall overhead(void* object,void*,float time,float interpolation){
    const auto camera=reinterpret_cast<uintptr_t>(object);
    replay185::before_overhead(camera);
    const bool result=original_overhead(object,time,interpolation);
    observe(camera);
    return replay185::after_overhead(camera,interpolation)||result;
}
static void install(){
 const unsigned char camera_sig[]={0x83,0xec,0x38,0xf3,0x0f,0x10,0x05};
 require(!memcmp(reinterpret_cast<void*>(base+0x3290a0),camera_sig,sizeof camera_sig)&&
  field<uintptr_t>(base,0x15d1a74+0x13c)==base+0x3290a0&&
  field<uintptr_t>(base,0x15d1a74+0x120)==base+0x324f20&&
  field<uintptr_t>(base,0x15d1a74+0x124)==base+0x325010,"Land overhead camera frame signature differs");
 require(MH_CreateHook(reinterpret_cast<void*>(base+0x3290a0),reinterpret_cast<void*>(&overhead),reinterpret_cast<void**>(&original_overhead))==MH_OK,"Land overhead camera frame hook failed");
}
}
