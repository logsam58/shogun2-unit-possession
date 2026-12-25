#pragma once
// Generate previous-version route recordings for compatibility checks.
// The production F/A handler never calls this path planner.
namespace wall_entry192 {
static bool facing(uintptr_t actor,const Wall97& w,float d,float x,float z){
    const auto top=w.nodes+72*(w.count-1);
    if(field<float>(top,0x34)<=field<float>(w.nodes,0x28))return false;
    const float dx=field<float>(w.nodes,0x24)-field<float>(actor,0x48);
    const float dz=field<float>(w.nodes,0x2c)-field<float>(actor,0x50);
    const float ahead=dx*x+dz*z;
    // A rotated lateral offset can project a fraction of a millimetre
    // forward or back. Treat the first centimetre as level with the opening.
    if(d<.16f||ahead>.01f)return true;
    // Flush against the wall the nearest opening may be *beside* the
    // soldier. Use the actual direction of ascent in that narrow strip.
    const float ux=field<float>(top,0x30)-field<float>(w.nodes,0x24);
    const float uz=field<float>(top,0x38)-field<float>(w.nodes,0x2c);
    const float into=ux*x+uz*z;
    return ahead>=-.4f&&into>0&&2*into*into>=ux*ux+uz*uz;
}
static bool nearest(uintptr_t actor,float yaw,Wall97& chosen,bool report=false,uintptr_t exclude=0){
    chosen={};
    uintptr_t phase{};
    if(!std::isfinite(yaw)||!wall_world97(actor,phase))return false;
    const auto rows=field<uintptr_t>(phase,0x304),n=field<unsigned>(phase,0x300);
    if(!rows||!n||n>8192||n>field<unsigned>(phase,0x2fc))return false;
    const float x=std::sin(yaw),z=std::cos(yaw);
    float best=2.3f*2.3f;
    unsigned valid=0;
    for(unsigned i=0;i<n;++i){
        Wall97 w{};
        const auto pipe=field<uintptr_t>(rows,i*4);
        if(pipe==exclude||!read_wall97(actor,pipe,w,i))continue;
        ++valid;
        const float d=distance2(actor,w);
        if(!(d<=best)||(chosen.pipe&&d==best)||!facing(actor,w,d,x,z)||!ready(w))continue;
        chosen=w;best=d;
    }
    if(report){InterlockedExchange(&climb_pipes154,LONG(n));InterlockedExchange(&climb_valid154,LONG(valid));}
    return chosen.pipe!=0;
}
// A rejected solve (7) or a motionless approach may try one other entrance
// within the original reach, in the original direction. Never switch a
// queued turn, an external order, or an actor already on the wall.
static bool alternate(const ClimbEntry153& path,uintptr_t common,ClimbEntry153& other,Wall97& wall){
    const auto actor=path.actor;
    if(!path.started||path.retried||path.elapsed>=8.f||field<uintptr_t>(actor,0x184)||
       field<uintptr_t>(actor,0x18)||field<uintptr_t>(actor,0x688)||field<uintptr_t>(actor,0x210)||
       field<unsigned>(actor,0x1f0)>=18||field<unsigned>(actor,0x1c8)!=path.serial||
       std::memcmp(reinterpret_cast<void*>(actor+0x420),path.goal,sizeof path.goal)||
       !nearest(actor,path.yaw,wall,false,path.pipe)||wall.phase!=path.phase)return false;
    other={actor,wall.pipe,wall.phase,path.generation,path.serial,wall.id};
    if(!climb_goal155(field<uintptr_t>(wall.pipe,0x2c),other.goal)||
       !std::memcmp(other.goal,path.goal,sizeof path.goal))return false;
    start_clock(other,common,path.yaw);
    other.elapsed=path.elapsed;other.retried=true;
    return true;
}
}
static bool legacy_approach192(uintptr_t actor,const Wall97& wall){
    auto& e=climb_entry153;
    if(!climb_entry_live153(actor,wall)){climb_cancel200(actor);return false;}
    const auto common=possession_lease.identity.common;
    bool expired=wall_entry192::stale(e,common);
    // One original request and at most one neighboring entrance.
    for(unsigned attempt=0;attempt<2;++attempt){
        if(!expired&&!e.started){
            if(!proximity_independent200(actor)){climb_publish97(climb97::Approaching);return true;}
            float speed{},turn{};
            if(!read_native_movement(0,speed,turn)||speed<=0){climb_cancel200(actor);return climb_fail154(5);}
            unsigned char parameters[32]{};
            reinterpret_cast<void(__thiscall*)(void*,unsigned,float,unsigned)>(base+0x3ba540)(parameters,0,speed,0);
            e.started=true;
            replay_wall185::record_route(actor,e,replay_wall185::Start,speed);
            reinterpret_cast<void(__thiscall*)(void*,const void*,const void*)>(base+0x3df290)(reinterpret_cast<void*>(actor),e.goal,parameters);
            InterlockedIncrement(&climb_requests153);
        }
        const auto native=field<unsigned>(actor,0x3bc);
        InterlockedExchange(&climb_route_state154,LONG(native));
        const bool running=native>=1&&native<=5;
        if(running&&!expired){climb_publish97(climb97::Approaching);return true;}
        ClimbEntry153 other{};Wall97 adjacent{};
        if(!attempt&&(native==7||(running&&expired))&&proximity_independent200(actor)&&
           wall_entry192::alternate(e,common,other,adjacent)){
            replay_wall185::record_route(actor,e,replay_wall185::Cancel);
            wall_entry192::cancel(actor,e);
            e=other;expired=false;
            if(replay185::capturing(environment)){
                e.proof185=replay_wall185::geometry(adjacent);
                replay_wall185::record_route(actor,e,replay_wall185::Stage);
            }
            continue;
        }
        break;
    }
    climb_cancel200(actor);
    return climb_fail154(expired?10:9);
}

static bool legacy_start192(uintptr_t actor){
    climb_lease97=possession_lease.generation;
    Wall97 wall{};
    if(!wall_entry192::nearest(actor,state->yaw,wall)||!climb_begin153(actor,wall,false,replay_wall185::Stage))return false;
    return legacy_approach192(actor,wall);
}
