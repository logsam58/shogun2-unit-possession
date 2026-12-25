#pragma once
#include "rapid_advance132.h"
// Verified engine functions use ECX=the actor's native unit and x87 float returns.
using NativeIntent=void(__thiscall*)(void*,const float*,unsigned);
using UnitSpeed= float(__thiscall*)(void*,unsigned);
using UnitRunAllowed=bool(__thiscall*)(void*);
static bool native_routing(uintptr_t actor_unit){
    // unit:is_routing binding RVA1c1bd0 calls this on unit+cc4.
    auto predicate=reinterpret_cast<UnitRunAllowed>(base+0x1821e0);
    return predicate(reinterpret_cast<void*>(actor_unit+0xcc4));
}
static bool native_movement_signatures(uintptr_t b){
    const unsigned char intent[]={0x83,0x79,0x18,0,0x75,0x60,0x8b,0x44,0x24,4};
    const unsigned char walk[]={0x8b,0x81,0x9c,0x0f,0,0,0xd9,0x40,0x1c};
    const unsigned char run[]={0x8b,0x81,0x9c,0x0f,0,0,0xd9,0x40,0x20};
    const unsigned char wrapper[]={0x80,0x7c,0x24,4,0,0x56,0x8b,0xf1};
    const unsigned char gait[]={0x56,0x8b,0xf1,0xe8,0x58,0x0a,0xfd,0xff,0x84,0xc0};
    const unsigned char routing[]={0x8b,0x01,0x8b,0x40,8,0x8b,0x80,0xb4,0,0,0};
    return !memcmp(reinterpret_cast<void*>(b+0x3936f0),intent,sizeof intent)&&
        !memcmp(reinterpret_cast<void*>(b+0x1be960),walk,sizeof walk)&&
        !memcmp(reinterpret_cast<void*>(b+0x1a9da0),run,sizeof run)&&
        !memcmp(reinterpret_cast<void*>(b+0x18b470),wrapper,sizeof wrapper)&&
        !memcmp(reinterpret_cast<void*>(b+0x1821e0),routing,sizeof routing)&&
        !memcmp(reinterpret_cast<void*>(b+0x18c120),gait,sizeof gait);
}
static bool native_sprint_requested133(unsigned input){return (input&RUN)!=0;}
static bool squad_registered130(uintptr_t squad,uintptr_t native_unit,uintptr_t env);
static bool read_native_movement(unsigned input,float& speed,float& turn_rate){
    __try {
        if(!followed(possessed,false))return false;
        // Use this soldier's 18b310 individual rate. The formation planner
        // reads its lead member and also applies unit +bb0 and squad +2774
        // for alignment. Those factors belong to followers, even while the
        // player is inside the main formation or leading a Follow Me order.
        bool running=native_sprint_requested133(input)&&reinterpret_cast<UnitRunAllowed>(base+0x15cb80)(reinterpret_cast<void*>(unit));
        auto config=locomotion_config();float factor=field<float>(unit,0x22c);
        float walk_factor=field<float>(base,0x18d1c80+0x5c),run_factor=field<float>(base,0x18d1ce0+0x5c);
        float raw_walk=field<float>(config,0x1c),raw_run=field<float>(config,0x20);
        for(float value:{factor,walk_factor,run_factor,raw_walk,raw_run})if(!std::isfinite(value)||value<0||value>100)return false;
        float walk=float(raw_walk*factor)*walk_factor;
        speed=running?float(raw_run*factor)*run_factor:walk;
        if(!std::isfinite(walk)||!std::isfinite(speed)||walk<0||speed<0||walk>100||speed>100)return false;
        // Exact native UTF-16 entity keys and DB values were read back from the
        // current infantry. Config+6c stores turn_speed converted to radians/s.
        // Read this soldier's configuration, never substitute another unit's rig.
        turn_rate=field<float>(locomotion_config(),0x6c);
        if(!std::isfinite(turn_rate)||turn_rate<0||turn_rate>100)return false;
        state->native_walk_speed=walk;state->effective_speed=speed;
        state->native_movement_factor=field<float>(unit,0x22c);
        state->native_turn_rate=turn_rate;
        return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}

// 366a10 publishes completed horizontal velocity at +8c/+94. That rate
// already includes surface, fatigue and slope. Never multiply it by a
// second soldier's local penalties. Keep the local rate when no same-gait
// rank is advancing, and never let a regroup or charge choose our gait.
static float marching_speed199(uintptr_t battle,uintptr_t formation,uintptr_t actor,
                               Intent direction,bool running,float factor,float personal){
    __try {
        if(!(personal>0&&personal<=100&&factor>0&&std::isfinite(factor)))return personal;
        const auto squad=field<uintptr_t>(formation,0xb9c);
        const bool registered=squad_registered130(squad,formation,battle);
        // The native roster survives temporary squad detachment. Mounted
        // units list riders there, so use the original squad for horses.
        const auto count=field<unsigned>(formation,0x2bc);
        const bool roster=count>1&&count<=1000&&field<uintptr_t>(formation,0x2c0)&&
            actor152::human(base,field<uintptr_t>(actor,0));
        if(!roster&&!registered)return personal;
        const auto list=roster?formation+0x2bc:squad+0x18;
        const auto total=field<unsigned>(list,0),rows=field<uintptr_t>(list,4);
        if(!rows||!total||total>1000)return personal;
        const auto config=field<uintptr_t>(actor,0x20c);
        const float nominal=personal/factor;
        if(!(nominal>0&&nominal<=100))return personal;
        // 18b310 and 1bd930: squad alignment may legitimately exceed
        // individual speed. Large increases require native order support.
        float ordered=nominal;
        if(registered){
            const float scale=field<float>(formation,0xbb0)*field<float>(squad,0x2774);
            if(scale>1&&scale<=1.4f)ordered=nominal*scale;
        }
        float rates[21]{};
        const unsigned size=std::min(total,21u);
        unsigned n=0,others=0;
        for(unsigned i=0;i<size;++i){
            const auto peer=field<uintptr_t>(rows,(i*total/size)*4);
            if(!peer||peer==actor)continue;
            ++others;
            if(field<uintptr_t>(peer,0x214)!=formation||field<uintptr_t>(peer,0x28)!=battle||
               (!roster&&field<uintptr_t>(peer,0x3b4)!=squad)||
               field<uintptr_t>(peer,0x20c)!=config||field<unsigned char>(peer,0xf0)!=1||
               field<uintptr_t>(peer,0x18)||field<uintptr_t>(peer,0x688)||
               field<unsigned>(peer,0x244)!=unsigned(running))continue;
            const float x=field<float>(peer,0x8c),z=field<float>(peer,0x94);
            const float cap=field<float>(peer,0x110);
            if(!std::isfinite(x)||!std::isfinite(z)||!(cap>0&&cap<=100))continue;
            const float actual=std::hypot(x,z);
            // A rank fans out on bends and uneven ground. Its members
            // need not track the camera direction to within a few degrees.
            if(!(actual>0&&actual<=100&&x*direction.x+z*direction.z>=.5f*actual))continue;
            const float rate=std::min(actual,cap);
            if(rate>std::max(nominal*1.10f,ordered+.001f))continue;
            rates[n++]=rate;
        }
        if(!n||n<std::min(others,3u)||n<=others/2||
           field<unsigned>(list,0)!=total||field<uintptr_t>(list,4)!=rows||
           field<uintptr_t>(formation,0xb9c)!=squad)return personal;
        std::sort(rates,rates+n);
        const float median=.5f*(rates[(n-1)/2]+rates[n/2]);
        return std::max(personal,median);
    }__except(EXCEPTION_EXECUTE_HANDLER){return personal;}
}

#include "rapid_pace136.h"

static void replay_record_motion147(uintptr_t actor,float x,float z,uint16_t facing);
static void apply_native_intent147(uintptr_t actor,float x,float z,uint16_t facing){
    const float target[2]={x,z};
    reinterpret_cast<NativeIntent>(base+0x3936f0)(reinterpret_cast<void*>(actor),target,facing);
}
static bool issue_native_intent(uintptr_t actor,const Intent& intent,unsigned bearing){
    float x=field<float>(actor,0x48),z=field<float>(actor,0x50);
    float target[2]={x+intent.x,z+intent.z};
    if(!std::isfinite(x)||!std::isfinite(z)||!std::isfinite(target[0])||!std::isfinite(target[1]))return false;
    unsigned heading=static_cast<unsigned short>(bearing+intent.turn);
    // Actual native API, not a copied solver: it establishes horizontal intent,
    // yaw delta, magnitude and the animation-drive flag. The original integrator
    // and caller still own collisions, terrain, actual velocity and animation.
    reinterpret_cast<NativeIntent>(base+0x3936f0)(reinterpret_cast<void*>(actor),target,heading);
    state->native_intent_flag=field<unsigned char>(actor,0x198);
    state->native_intent_magnitude=field<float>(actor,0x150);
    state->native_intent_x=field<float>(actor,0xd8);state->native_intent_z=field<float>(actor,0xe0);
    if(state->native_intent_flag!=1||!std::isfinite(state->native_intent_magnitude)||
        !std::isfinite(state->native_intent_x)||!std::isfinite(state->native_intent_z))return false;
    ++state->native_intent_calls;
    replay_record_motion147(actor,target[0],target[1],static_cast<uint16_t>(heading));
    return true;
}
