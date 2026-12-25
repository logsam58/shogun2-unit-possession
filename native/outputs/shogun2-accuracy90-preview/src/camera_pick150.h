#pragma once
// Only a direct hit on a validated soldier or its reciprocal mount counts.
// At high zoom even the closest screen samples can cross a formation rank.
static bool camera_hit_matches178(uintptr_t hit,uintptr_t actor,uintptr_t motion){
    return hit&&actor&&(hit==actor||hit==motion);
}
struct CameraSegment150 {unsigned kind{3};float start[3]{},end[3]{};};
static uintptr_t camera_segment_actor174(uintptr_t phase,const CameraSegment150& segment,uintptr_t self=0,uintptr_t mount=0){
    struct Hits150 {unsigned capacity{},count{};uintptr_t data{};} hits;
    uintptr_t result=0;bool returned=false;
    __try{
        using Query150=void(__thiscall*)(void*,void*,const void*,unsigned,unsigned,unsigned,unsigned,unsigned);
        reinterpret_cast<Query150>(base+0x158970)(reinterpret_cast<void*>(phase),&hits,&segment,0,1,0x30b,0,0);returned=true;
        if(hits.data&&hits.count<=4096&&hits.capacity>=hits.count){
            // Native 158970 returns sorted 28-byte hits. The exact center
            // may pass through our own body or mount, never another obstacle.
            for(unsigned i=0;i<hits.count;++i){
                const auto shape=field<uintptr_t>(hits.data,i*28);
                if(!shape||field<unsigned>(shape,0)!=8)break;
                const auto physical=field<uintptr_t>(shape,12),table=physical?field<uintptr_t>(physical,0):0;
                const auto getter=table?field<uintptr_t>(table,0x18):0;
                if(getter<base||getter>=base+0x1580000)break;
                using Actor150=uintptr_t(__thiscall*)(void*);
                const auto body=reinterpret_cast<Actor150>(getter)(reinterpret_cast<void*>(physical));
                if(!body)break;
                if(body==self||body==mount)continue;
                result=body;break;
            }
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){result=0;}
    if(returned&&hits.data){
        __try{using Free150=void(__cdecl*)(void*);reinterpret_cast<Free150>(base+0xf04d0)(reinterpret_cast<void*>(hits.data));}
        __except(EXCEPTION_EXECUTE_HANDLER){result=0;}
    }
    return result;
}
static uintptr_t camera_actor_ray150(uintptr_t phase,uintptr_t context,float x,float y){
    CameraSegment150 segment;
    __try{
        float target[3]{};using Unproject150=void(__thiscall*)(void*,float*,float,float,float);
        reinterpret_cast<Unproject150>(base+0x13660f0)(reinterpret_cast<void*>(context),target,x,y,1.f);
        float direction[3]{},length=0;
        for(unsigned i=0;i<3;++i){
            segment.start[i]=field<float>(context,0x60+i*4);
            if(!std::isfinite(segment.start[i])||!std::isfinite(target[i])||std::abs(segment.start[i])>100000||std::abs(target[i])>100000)return 0;
            direction[i]=target[i]-segment.start[i];length+=direction[i]*direction[i];
        }
        if(!std::isfinite(length)||length<.000001f)return 0;
        length=std::sqrt(length);
        for(unsigned i=0;i<3;++i)segment.end[i]=segment.start[i]+direction[i]*(4096.f/length);
        return camera_segment_actor174(phase,segment);
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
static uintptr_t camera_cursor_actor178(uintptr_t environment150,uintptr_t phase,uintptr_t camera){
    __try{
        if(!environment150||!phase||!camera||field<uintptr_t>(camera,0)!=base+0x15d1a74)return {};
        RECT viewport{};
        if(!input_window||!GetClientRect(input_window,&viewport)||viewport.right<200||viewport.bottom<200)
            return {};
        // A hidden cursor can leave its last valid coordinates in the
        // native mouse cache. Do not treat that stale hit as a choice.
        CURSORINFO pointer{sizeof(CURSORINFO)};
        if(!GetCursorInfo(&pointer)||!(pointer.flags&CURSOR_SHOWING)||!pointer.hCursor)return {};
        // Same normalized client coordinates and rendered context as 335260.
        using Cursor151=const float*(__cdecl*)();
        const auto cursor=reinterpret_cast<Cursor151>(base+0xbd4d70)();
        if(!cursor||!std::isfinite(cursor[0])||!std::isfinite(cursor[1])||
           cursor[0]<0||cursor[0]>1||cursor[1]<0||cursor[1]>1)return {};
        const float x=cursor[0]*2.f-1.f,y=1.f-cursor[1]*2.f;
        using Context150=uintptr_t(__thiscall*)(void*);
        const auto renderer=reinterpret_cast<Context150>(base+0x342a40)(reinterpret_cast<void*>(environment150));
        const auto table=renderer?field<uintptr_t>(renderer,0):0,getter=table?field<uintptr_t>(table,0x18):0;
        if(getter<base||getter>=base+0x1580000)return {};
        const auto context=reinterpret_cast<Context150>(getter)(reinterpret_cast<void*>(renderer));
        if(!context)return {};
        return camera_actor_ray150(phase,context,x,y);
    }__except(EXCEPTION_EXECUTE_HANDLER){return {};}
}
