#pragma once
namespace wall_entry192 {
// 385b20 builds this queue with 35a2f0 before registering the wall. The
// closest piece of wall geometry alone need not be a usable entrance.
static bool linked(uintptr_t queue,uintptr_t pipe){
    return queue&&pipe&&field<uintptr_t>(queue,0)==base+0x15de698&&
           field<uintptr_t>(queue,8)==pipe&&field<uintptr_t>(pipe,0x3c)==queue;
}
static bool portal(uintptr_t p){
    if(!p||!field<uintptr_t>(p,4)||!climb_location_getter155(p))return false;
    if(field<uintptr_t>(p,0)==base+0x15de2ac&&!field<uintptr_t>(p,0x18))return false;
    for(unsigned i:{8u,12u,16u}){
        const auto value=field<float>(p,i);
        if(!std::isfinite(value)||std::abs(value)>100000)return false;
    }
    return true;
}
static bool ready(const Wall97& wall){
    return linked(field<uintptr_t>(wall.pipe,0x3c),wall.pipe)&&
           portal(field<uintptr_t>(wall.pipe,0x28))&&portal(field<uintptr_t>(wall.pipe,0x2c));
}
static float distance2(uintptr_t actor,const Wall97& wall){
    const float dx=field<float>(wall.nodes,0x24)-field<float>(actor,0x48);
    const float dy=field<float>(wall.nodes,0x28)-field<float>(actor,0x4c);
    const float dz=field<float>(wall.nodes,0x2c)-field<float>(actor,0x50);
    return std::abs(dy)<=1.25f?dx*dx+dz*dz:INFINITY;
}
static void start_clock(ClimbEntry153& path,uintptr_t common,float yaw){
    path.yaw=yaw;path.tick=field<unsigned>(common,0x50);
    std::memcpy(path.position,reinterpret_cast<void*>(path.actor+0x48),sizeof path.position);
    path.heading=field<unsigned short>(path.actor,0x64);
}
// Repeated callbacks and paused frames never spend the approach budget.
static bool stale(ClimbEntry153& path,uintptr_t common){
    const auto actor=path.actor;
    const auto tick=field<unsigned>(common,0x50);
    if(tick==path.tick)return false;
    path.tick=tick;
    const auto dt=field<float>(base,0x15b2448);
    if(!std::isfinite(dt)||dt<=0||dt>.2f)return false;
    path.elapsed+=dt;path.stalled+=dt;
    float distance{};
    for(unsigned i=0;i<3;++i){
        const auto d=field<float>(actor,0x48+i*4)-path.position[i];distance+=d*d;
    }
    const auto heading=field<unsigned short>(actor,0x64);
    if(distance>.0025f||std::abs(int(short(heading-path.heading)))>180){
        path.stalled=0;path.heading=heading;
        std::memcpy(path.position,reinterpret_cast<void*>(actor+0x48),sizeof path.position);
    }
    return path.stalled>=2.f||path.elapsed>=8.f;
}
// 3df380 releases the path, but a soldier who already reached the waiting
// point (+11f) can remain linked. Finish the same native stop only if that
// exact personal turn survived cancellation. Never unlink a replacement.
static void cancel(uintptr_t actor,const ClimbEntry153& path,bool personal=true){
    const auto q=field<uintptr_t>(actor,0x184);
    const auto pipe=field<uintptr_t>(actor,0x3dc);
    Wall97 wall{};
    const bool waiting=personal&&q&&pipe==path.pipe&&read_wall97(actor,pipe,wall)&&
        wall.id==path.pipe_id&&wall.phase==path.phase&&linked(q,pipe);
    reinterpret_cast<void(__thiscall*)(void*,unsigned)>(base+0x3df380)(reinterpret_cast<void*>(actor),1);
    if(!waiting||field<uintptr_t>(actor,0x184)!=q||field<uintptr_t>(actor,0x18)||
       field<unsigned>(actor,0x3bc)||field<uintptr_t>(actor,0x3dc)||
       field<unsigned>(actor,0x1c8)!=path.serial||
       std::memcmp(reinterpret_cast<void*>(actor+0x420),path.goal,sizeof path.goal)||
       !linked(q,pipe))return;
    const auto prev=field<uintptr_t>(actor,0x188),next=field<uintptr_t>(actor,0x18c);
    if((prev?field<uintptr_t>(prev,0x18c):field<uintptr_t>(q,4))!=actor||
       (next&&field<uintptr_t>(next,0x188)!=actor))return;
    reinterpret_cast<void(__thiscall*)(void*,unsigned)>(base+0x3a5f00)(reinterpret_cast<void*>(actor),0);
}
// A personal climb owns one registered castle lane. The navigation goal
// on its far side is not an entrance constraint. Shogun can satisfy that
// goal using another wall entirely. Never submit that goal for a new climb.
constexpr float reach=2.3f;
// A small tolerance absorbs subtraction error at world coordinates.
constexpr float reach2=reach*reach+.0005f;
static bool reachable(uintptr_t actor,const Wall97& w){
    return distance2(actor,w)<=reach2&&ready(w);
}
static bool aimed(uintptr_t actor,float yaw,Wall97& chosen,bool report=false){
    chosen={};
    uintptr_t phase{};
    if(!std::isfinite(yaw)||!wall_world97(actor,phase))return false;
    const auto rows=field<uintptr_t>(phase,0x304),n=field<unsigned>(phase,0x300);
    if(!rows||!n||n>8192||n>field<unsigned>(phase,0x2fc))return false;
    const float x=std::sin(yaw),z=std::cos(yaw);
    float best=INFINITY;
    unsigned valid=0;
    for(unsigned i=0;i<n;++i){
        Wall97 w{};
        if(!read_wall97(actor,field<uintptr_t>(rows,i*4),w,i))continue;
        ++valid;
        if(!reachable(actor,w))continue;
        const auto last=w.nodes+72*(w.count-1);
        if(field<float>(last,0x34)<=field<float>(w.nodes,0x28))continue;
        const float dx=field<float>(w.nodes,0x24)-field<float>(actor,0x48);
        const float dz=field<float>(w.nodes,0x2c)-field<float>(actor,0x50);
        const float ux=field<float>(last,0x30)-field<float>(w.nodes,0x24);
        const float uz=field<float>(last,0x38)-field<float>(w.nodes,0x2c);
        const float ahead=dx*x+dz*z,into=ux*x+uz*z;
        // The foot can be outside the collision face. When pressed up to
        // the stones, use ascent direction even if the foot is behind us.
        if(ux*ux+uz*uz>.0001f){
            if(into<=0)continue;
        }else if(ahead<-.4f)continue;
        const float side=dx*z-dz*x;
        const float score=side*side+.12f*(dx*dx+dz*dz);
        if(score<best){chosen=w;best=score;}
    }
    if(report){InterlockedExchange(&climb_pipes154,LONG(n));InterlockedExchange(&climb_valid154,LONG(valid));}
    return chosen.pipe!=0;
}
static bool room(uintptr_t pipe){
    // A waiter occupies no space on the wall. The first two metres must
    // be free of attached climbers, including a player holding still.
    if(!field<uintptr_t>(pipe,0x18))return true;
    const float progress=field<float>(pipe,0x38);
    if(!(progress>0&&progress<=1))return false;
    const float length=reinterpret_cast<float(__thiscall*)(void*)>(base+0x3931f0)(
        reinterpret_cast<void*>(field<uintptr_t>(pipe,0x34)));
    return std::isfinite(length)&&length>0&&progress>2.f/length;
}
enum class Admission { Reject, Wait, Enter };
static Admission admission(uintptr_t actor,const Wall97& wall){
    if(!reachable(actor,wall)||field<unsigned char>(actor,0xf0)!=1||field<uintptr_t>(actor,0x18)||
       field<uintptr_t>(actor,0x210)||field<uintptr_t>(actor,0x688)||field<unsigned char>(actor,0x684)||
       field<unsigned>(actor,0x1f0)>=18)return Admission::Reject;
    // Match the closed-portal check in original queue service 3973a0.
    const auto gate=field<uintptr_t>(field<uintptr_t>(wall.pipe,0x28),0x14);
    if(gate&&(!field<uintptr_t>(gate,0)||!field<unsigned char>(field<uintptr_t>(gate,0),0x20)))
        return Admission::Reject;
    const auto q=field<uintptr_t>(actor,0x184);
    if(q&&!linked(q,wall.pipe))return Admission::Reject;
    return room(wall.pipe)?Admission::Enter:Admission::Wait;
}
// Use the same immediate admission and follow-through as 528740. The
// native call establishes heading, progress, membership and animation.
// Do not splice a waiter, manufacture a wall or write a soldier position.
static bool enter(uintptr_t actor,const Wall97& wall){
    if(admission(actor,wall)!=Admission::Enter)return false;
    const auto q=field<uintptr_t>(actor,0x184);
    if(q){
        // Retire only this soldier's own native turn on this exact lane.
        if(field<uintptr_t>(actor,0x3dc)!=wall.pipe||field<unsigned>(actor,0x3bc)!=4)return false;
        ClimbEntry153 waiting{actor,wall.pipe,wall.phase,0,field<unsigned>(actor,0x1c8),wall.id};
        std::memcpy(waiting.goal,reinterpret_cast<void*>(actor+0x420),sizeof waiting.goal);
        cancel(actor,waiting);
        if(field<uintptr_t>(actor,0x184)||field<uintptr_t>(actor,0x18))return false;
    }
    using Attach=bool(__thiscall*)(void*,uintptr_t,unsigned);
    using Continue=void(__thiscall*)(void*);
    if(!reinterpret_cast<Attach>(base+0x363f60)(reinterpret_cast<void*>(wall.pipe),actor,1)||
       field<uintptr_t>(actor,0x18)!=wall.pipe)return false;
    reinterpret_cast<Continue>(base+0x3981c0)(reinterpret_cast<void*>(actor));
    return true;
}
}
