#pragma once
// Validate the same rider and native horse on every peer. The passenger
// vector can contain empty slots, and a rider need not occupy slot zero.
static bool network_mount_link181(uintptr_t mount,uintptr_t person,uintptr_t formation,
                                  uintptr_t battle,unsigned mount_id){
    if(!mount||!person||!formation||!battle||person==mount||
       !actor152::human(base,field<uintptr_t>(person,0))||
       field<uintptr_t>(person,0x210)!=mount||field<uintptr_t>(person,0x214)!=formation||
       field<uintptr_t>(person,0x28)!=battle||field<unsigned char>(person,0xf0)!=1||
       !field<uintptr_t>(person,0x20c)||field<uintptr_t>(mount,0)!=base+0x15e8524||
       field<unsigned>(mount,0x1c8)!=mount_id||field<unsigned char>(mount,0xf0)!=1||
       field<uintptr_t>(mount,0x28)!=battle||field<uintptr_t>(mount,0x214)!=formation||
       field<uintptr_t>(mount,0x210)||!field<uintptr_t>(mount,0x20c)||
       field<uintptr_t>(mount,0x20c)!=field<uintptr_t>(formation,0xf9c))return false;
    const auto n=field<unsigned>(mount,0x6cc),links=field<uintptr_t>(mount,0x6d0);
    if(!links||!n||n>8)return false;
    unsigned matches=0;
    for(unsigned i=0;i<n;++i)matches+=field<uintptr_t>(links,4*i)==person;
    return matches==1;
}

static bool network_mount_transition181(uintptr_t actor,uintptr_t formation,uintptr_t battle){
    if(!actor||!formation||!battle||native_mount_clip154(actor))return true;
    const auto task=native_mount_task155(formation,battle);
    if(!task)return false;
    // Stand and Fight can keep its unit task after the rider has dismounted.
    // The other task supports both directions and owns motion until retired.
    return field<uintptr_t>(task,0)!=base+0x15c8324||field<uintptr_t>(actor,0x210)||
        !root_motion_subject(actor,false)||field<uintptr_t>(actor,0x20c)!=field<uintptr_t>(formation,0xf9c);
}

// Camera-only continuity after loss of a horse. The physical lease still
// expires immediately on *every* machine. A fresh Begin may name only the
// same human once that human actually has an independent native root.
static bool network_fallen_mount181(const PossessionIdentity& c){
    const auto& old=possession_lease.identity;
    if(!network_actor_active()||!old.mount||!network_play181()||
       !c.actor||c.actor!=old.actor||c.actor_id!=old.actor_id||c.unit!=old.unit||
       c.unit_id!=old.unit_id||c.environment!=old.environment||c.common!=old.common||
       c.phase!=old.phase||c.manager!=old.manager||c.camera!=old.camera||
       field<uintptr_t>(c.actor,0x28)!=c.environment||field<unsigned char>(c.actor,0xf0)!=1||
       field<uintptr_t>(c.actor,0x214)!=c.unit||field<unsigned>(c.actor,0x1c8)!=c.actor_id||
       field<unsigned>(c.unit,4)!=c.unit_id)return false;
    const auto horse=field<uintptr_t>(c.actor,0x210);
    if(horse&&horse!=old.mount)return false;
    if(!horse){
        // The last lease is not a lifetime guarantee. Consult the CURRENT
        // camera roster before following a detached mount's saved address.
        const auto n=field<unsigned>(c.view,0x18),rows=field<uintptr_t>(c.view,0x1c);
        if(!rows||!n||n>1000)return false;
        bool found=false;
        for(unsigned i=0;i<n;++i){
            const auto holder=field<uintptr_t>(rows,i*4);
            if(holder&&field<uintptr_t>(holder,8)==old.mount){found=true;break;}
        }
        if(!found)return false;
    }
    return field<uintptr_t>(old.mount,0)==base+0x15e8524&&
        field<unsigned>(old.mount,0x1c8)==old.mount_id&&
        field<uintptr_t>(old.mount,0x214)==old.unit&&field<uintptr_t>(old.mount,0x28)==old.environment&&
        field<unsigned char>(old.mount,0xf0)==0;
}
