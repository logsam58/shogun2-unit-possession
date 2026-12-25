#pragma once
// Native 325ca0 resolves the manager's subject through 340dd0. When a
// presentation holder disappears, 2d6210 supplies the first remaining index.
// Never interpret that index (or the actor it resolves to) as player consent.
namespace retain197 {
enum class Result { invalid, wait, restored };
static volatile LONG waits, repairs;
static bool unit_member(uintptr_t u,uintptr_t a){
    for(unsigned off:{0x384u,0x2bcu}){
        const unsigned n=field<unsigned>(u,off);
        const uintptr_t list=field<uintptr_t>(u,off+4);
        if(!n||!list||n>2000)continue;
        for(unsigned j=0;j<n;++j)if(field<uintptr_t>(list,j*4)==a)return true;
    }
    return false;
}
// Only a camera callback may repair presentation. Motion, UI, weapons and
// network simulation do not inherit permission from this check.
static Result reconcile(uintptr_t camera,bool presentation){
    __try{
        if(!state||!enabled||state->mode!=POSSESSED||state->release||state->stop||
           !possessed||!possession_lease.active||dead_view()||GetTickCount64()-state->heartbeat>500)
            return Result::invalid;
        const auto id=possession_lease.identity;
        const unsigned generation=possession_lease.generation;
        const auto a=id.actor,u=id.unit,m=id.manager,v=id.view;
        if(camera!=id.camera||a!=possessed||u!=unit||environment!=id.environment||
           state->lease_generation!=generation||state->actor_id!=id.actor_id||state->unit_id!=id.unit_id)
            return Result::invalid;
        const auto root=field<uintptr_t>(base,0x1bc8180);
        if(!root||field<uintptr_t>(root,0x110)!=id.environment||field<uintptr_t>(id.environment,8)!=id.common||
           field<uintptr_t>(id.common,0xb4)!=id.phase||field<unsigned>(id.phase,0x14)<5||field<unsigned>(id.phase,0x14)>8||
           field<uintptr_t>(id.environment,0x281fc)!=m||field<uintptr_t>(m,0x8e0)!=camera||
           field<uintptr_t>(m,0x8f8)!=v||field<uintptr_t>(camera,0)!=base+0x15d22e8||
           field<uintptr_t>(camera,0x180)!=m||field<uintptr_t>(camera,0x184)!=v||
           field<unsigned char>(id.environment,0x28254))return Result::invalid;
        const auto selected=field<uintptr_t>(id.environment,0x2826c);
        const auto owner=selected?field<uintptr_t>(selected,0x4a8):0;
        if(!owner)return Result::invalid;
        const auto group=owner+0xb0;
        const auto n=field<unsigned>(group,0x14);
        if(field<uintptr_t>(group,0)!=base+0x15c4da0||n>1||n>field<unsigned>(group,0x10))return Result::invalid;
        if(n){
            const auto members=field<uintptr_t>(group,0x18);
            if(!members||field<uintptr_t>(members,0)!=u)return Result::invalid;
        }
        if(!actor152::human(base,field<uintptr_t>(a,0))||field<unsigned>(a,0x1c8)!=id.actor_id||
           field<unsigned char>(a,0xf0)!=1||field<uintptr_t>(a,0x214)!=u||field<unsigned>(u,4)!=id.unit_id||
           field<uintptr_t>(a,0x28)!=id.environment||field<uintptr_t>(a,0x20c)!=id.config||
           field<uintptr_t>(a,0x210)!=id.mount)return Result::invalid;
        const unsigned count=field<unsigned>(v,0x18);
        const auto list=field<uintptr_t>(v,0x1c);
        if(count>1000||(count&&!list))return Result::invalid;
        const auto ca=field<uintptr_t>(camera,0x188),ma=field<uintptr_t>(m,0x8fc);
        // The engine writes these slots separately. Accept a partial update
        // only when every non-null replacement belongs to this exact view.
        bool caKnown=!ca||ca==a,maKnown=!ma||ma==a;
        unsigned index=count;uintptr_t holder=0;
        for(unsigned i=0;i<count;++i){
            const auto h=field<uintptr_t>(list,i*4);
            if(!h)continue;
            const auto actor=field<uintptr_t>(h,8);
            if(actor==a){
                if(holder)return Result::invalid;
                holder=h;index=i;
            }else if(actor&&(actor==ca||actor==ma)&&field<uintptr_t>(actor,0x214)==u&&
                     field<uintptr_t>(actor,0x28)==id.environment){
                caKnown|=actor==ca;maKnown|=actor==ma;
            }
        }
        // The unit list and the render list are independent. Never dereference
        // an old holder during a rebuild or borrow the replacement's pose.
        if(!holder&&!unit_member(u,a))return Result::invalid;
        if(!holder||(!n&&!native_routing(u)&&unsigned(routing_empty_lease154)!=generation))
            return Result::wait;
        if(!caKnown||!maKnown)return Result::invalid;
        if(!presentation)return Result::wait;
        NativeSubject motion{};
        if(!native_subject(a,u,v,true,motion))return Result::wait;
        if(motion.actor!=id.mount||motion.serial!=id.mount_id||motion.config!=id.mount_config||
           motion.holder!=id.mount_holder)return Result::invalid;
        if(!possession_lease.owns(id)||generation!=possession_lease.generation||state->release||state->stop||
           field<uintptr_t>(v,0x1c)!=list||field<unsigned>(v,0x18)!=count||
           field<uintptr_t>(list,index*4)!=holder||field<uintptr_t>(holder,8)!=a||
           field<unsigned>(a,0x1c8)!=id.actor_id||field<unsigned char>(a,0xf0)!=1||
           field<uintptr_t>(camera,0x188)!=ca||field<uintptr_t>(m,0x8fc)!=ma)return Result::invalid;
        if(holder!=id.holder||ca!=a||ma!=a){
            if(state->window_thread!=GetCurrentThreadId())return Result::wait;
            possession_lease.identity.holder=holder;
            state->actor_index=index;
            field<uintptr_t>(camera,0x188)=a;
            field<uintptr_t>(m,0x8fc)=a;
            InterlockedIncrement(&repairs);
        }
        return followed(a,false,false)?Result::restored:Result::wait;
    }__except(EXCEPTION_EXECUTE_HANDLER){return Result::invalid;}
}
static bool waiting(){
    if(reconcile(possession_lease.identity.camera,false)!=Result::wait)return false;
    InterlockedIncrement(&waits);
    return true;
}
}
