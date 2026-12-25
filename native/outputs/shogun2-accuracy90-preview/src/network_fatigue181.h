#pragma once
// The game calculates the final fatigue, resistance and weather modifiers.
// Supply the same personal action and incline as the solo hooks, once, for
// both the player and any peer that is only looking at the battle map.
namespace network_fatigue181 {
struct Frame {
    uintptr_t body{},battle{},formation{};
    unsigned serial{},unit{},generation{};
    int idle{},walk{},run{};
    float previous{},grade{};
    bool moving{},running{},weapon{},horse{};
};
static __declspec(thread) Frame* current;
static bool valid(const Frame& f){
    const auto actor=f.body;
    return field<uintptr_t>(field<uintptr_t>(base,0x1bc8180),0x110)==f.battle &&
        actor152::kind(base,field<uintptr_t>(actor,0),f.horse?1:0) &&
        field<uintptr_t>(actor,0x28)==f.battle && field<uintptr_t>(actor,0x214)==f.formation &&
        field<unsigned>(actor,0x1c8)==f.serial && field<unsigned>(f.formation,4)==f.unit;
}
static void action(uintptr_t body,int* cost){
    const auto* f=current;
    if(!cost || !f || f->body!=body)return;
    __try{
        if(valid(*f) && field<unsigned char>(body,0xf0)==1)
            *cost=personal_fatigue_cost(f->moving,f->running,f->weapon,*cost,f->idle,f->walk,f->run);
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}
static bool prepare(const coop181::World& w,const coop181::Actor& row,unsigned seat,Frame& f){
    if(!network_motion181::live(w,row,seat))return false;
    const auto actor=row.locomotion;
    if(field<unsigned>(actor,0x1f0)>=18 || field<uintptr_t>(actor,0x18) ||
       field<unsigned char>(actor,0xa2)||field<unsigned char>(actor,0xa3)||field<unsigned char>(actor,0xa4))return false;
    const auto dt=field<float>(base,0x15b2448);
    if(!(dt>0 && dt<=.2f))return false;
    const auto table=field<uintptr_t>(actor,0x55c);
    if(!table)return false;
    f.body=actor;f.battle=w.battle;f.formation=row.formation;f.unit=row.lease.unit;
    f.generation=row.lease.generation;f.horse=row.lease.mounted();
    f.serial=f.horse?row.lease.mount:row.lease.actor;
    f.idle=field<int>(table,0xc+0x5c);f.walk=field<int>(table,0x3cc+0x5c);f.run=field<int>(table,0x4ec+0x5c);
    for(int v:{f.idle,f.walk,f.run})if(v< -100000 || v>100000)return false;
    const bool walking=bool(row.flags&(coop181::Aim|coop181::Crouch|coop181::AimWalk));
    unsigned input=personal_travel_input91(row.controls,walking,f.horse);
    auto dir=f.horse?steering_mount(input,field<unsigned short>(actor,0x64),.1f,10,0):steering_view(input,row.yaw,1,1);
    const auto vx=field<float>(actor,0x8c),vz=field<float>(actor,0x94);
    if(!std::isfinite(vx)||!std::isfinite(vz))return false;
    f.moving=dir.x!=0||dir.z!=0||vx!=0||vz!=0;
    if(dir.x==0 && dir.z==0 && f.moving){
        const float magnitude=std::hypot(vx,vz);
        if(!std::isfinite(magnitude)||magnitude<=0)return false;
        dir.x=vx/magnitude;dir.z=vz/magnitude;
    }
    float factor=1;
    if(!network_motion181::grade(w,actor,dir,dt,factor,&f.grade))return false;
    f.previous=field<float>(actor,0x1b8);
    const auto speed=reinterpret_cast<UnitSpeed>(base+0x18b470);
    const auto walk=speed(reinterpret_cast<void*>(row.formation),0);
    const auto run=speed(reinterpret_cast<void*>(row.formation),1);
    if(!std::isfinite(walk)||!std::isfinite(run))return false;
    f.running=native_sprint_requested133(input)&&run>walk;
    f.weapon=(row.flags&coop181::Aim) || field<float>(actor,0x390)>0 ||
             field<float>(row.person,0x390)>0 || (row.shot_serial && row.shot_tick==w.tick);
    return true;
}
static bool begin(uintptr_t body,Frame& f){
    if(!network181::owns_motion(body))return false;
    coop181::World w{};unsigned seat{};
    if(!network181::participant(body,w,seat))return false;
    fenv_t saved{};
    if(fegetenv(&saved))return false;
    const auto previous=_mm_getcsr();bool prepared=false;
    __try{
        __try{
            if(!fesetenv(FE_DFL_ENV)){
                _mm_setcsr(0x1f80);
                prepared=prepare(w,w.players[seat],seat,f);
                if(prepared)field<float>(body,0x1b8)=f.grade;
            }
        }__finally{fesetenv(&saved);_mm_setcsr(previous);}
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    return prepared;
}
static void restore(const Frame& f){
    __try{
        if(valid(f) && field<float>(f.body,0x1b8)==f.grade)
            field<float>(f.body,0x1b8)=f.previous;
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}
static bool update(void* object){
    Frame f{};
    if(!begin(uintptr_t(object),f))return false;
    const auto saved=current;
    current=&f;
    __try{original_fatigue_update(object);}
    __finally{current=saved;restore(f);}
    return true;
}
} // namespace network_fatigue181
