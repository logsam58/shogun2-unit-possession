#pragma once
#include "../../../common/coop_bridge181.h"
#include "network_actor_orders.h"
#include "network_authority181.h"
#include "network_travel189.h"

namespace network_pose181 {
static void trigger(const coop181::World&,unsigned,const coop181::Action&);
static void resolve(coop181::World&);
static void reset();
}
// Window thread -> typed native writer -> Shogun lockstep -> command tick.
// Combat, movement and AI never use the camera as a simulation authority.
namespace network181 {
using namespace coop181;
struct Snapshot {
    coop_route::Battle battle{};
    unsigned mask{},digest{},tick{},build{};
    World world{};
    unsigned epoch{},different{};
    // Local receipt for an order already appended to the native queue.
    // This is published from the shared command reader, never from the clock.
    unsigned admitted190[seats]{};
};
static Snapshot published;
static SRWLOCK lock=SRWLOCK_INIT;
static Response input;
static volatile LONG visible_lease;
static void __cdecl display(unsigned lease,unsigned active){
    InterlockedExchange(&visible_lease,active?LONG(lease):0);
}
static volatile LONG connected;
static volatile LONG qte_signature;
static void __cdecl disconnect(){
    InterlockedExchange(&connected,0);
    InterlockedExchange(&visible_lease,0);
}
static volatile LONG online;
static volatile LONG has_players;
static unsigned fingerprint;
static Group group;
static World active;
static coop_route::Battle session;
static unsigned connections[seats]{};
static unsigned epoch;
} // namespace network181
#include "network_audit181.h"
#include "phase_observe191.h"
namespace network181 {

static Snapshot read(){
    AcquireSRWLockShared(&lock);
    const Snapshot value=published;
    ReleaseSRWLockShared(&lock);
    return value;
}
// The game invokes movement and fatigue for every soldier. Check only local
// addresses here, then revalidate the snapshot under the publication lock.
static volatile LONG motion_subjects[seats],persons189[seats];
// Most callbacks are for AI troops. This is only a negative filter. An
// address match still requires the locked snapshot and full native holder,
// formation, person and mount checks. Formation volleys use a separate path.
static bool possibly_controlled189(uintptr_t actor){
    if(!actor||!has_players)return false;
    for(unsigned i=0;i<seats;++i)
        if(uintptr_t(persons189[i])==actor||uintptr_t(motion_subjects[i])==actor)return true;
    return false;
}
static bool owns_motion(uintptr_t body){
    if(!body || !has_players)return false;
    for(unsigned i=0;i<seats;++i)if(uintptr_t(motion_subjects[i])==body)return true;
    return false;
}
static bool participant(uintptr_t body,World& w,unsigned& seat){
    if(!body)return false;
    AcquireSRWLockShared(&lock);
    bool found=false;
    for(unsigned i=0;i<seats;++i)if(published.world.players[i].locomotion==body){
        seat=i;w=published.world;found=bool(w);break;
    }
    ReleaseSRWLockShared(&lock);
    return found;
}
static bool __cdecl world(World* out){
    if(!out || !InterlockedCompareExchange(&has_players,0,0))return false;
    *out=read().world;
    return bool(*out);
}
static bool __cdecl submit(const Response* value){
    if(!value || !value->cohort || !value->input.token ||
       !value->unit || !value->lease || !value->input.formation ||
       value->input.button<1 || value->input.button>2)return false;
    AcquireSRWLockExclusive(&lock);
    const auto& w=published.world;
    const auto* found=w.find(value->actor,value->unit);
    const bool valid=found && w.cohort==value->cohort && found->lease.generation==value->lease &&
        (!input.input.token || input.input.token!=value->input.token);
    if(valid)input=*value;
    ReleaseSRWLockExclusive(&lock);
    return valid;
}
// Only the local wheel needs this check. Applying an ordered command must
// remain independent of the observing player's camera and transport address.
static bool commander_slot(uintptr_t battle,unsigned& slot){
    unsigned transport{};
    return network_authority181::local_slot(battle,slot) &&
        network_authority181::transport_slot(battle,transport) && transport==slot;
}
static bool paired(uintptr_t battle){
    const auto view=read();
    return battle && view.battle.environment==battle && bool(view.world);
}
// Reuse the heading and its ordinary lifetime. Placement and real order
// feedback have priority. Never announce a link until this actor's own
// Begin has come back through the same command stream as the other seats.
static void heading(uintptr_t battle,command100::Status& value){
    if(value.placing || value.tick<value.feedback_until)return;
    using F=command100::Feedback;
    const auto snapshot=read();
    F label=F::Waiting181;
    if(battle && snapshot.battle.environment==battle){
        if(snapshot.world){
            const auto* owner=snapshot.world.find(value.actor,value.unit);
            if(owner && owner->lease.generation==value.lease)label=F::Linked181;
        }else if(snapshot.different)label=F::Mismatch181;
    }
    value.feedback=unsigned(label);
    value.feedback_until=value.tick+500;
}
static void index_subjects189(const World& w){
    for(unsigned i=0;i<seats;++i){
        InterlockedExchange(persons189+i,LONG(w.players[i].person));
        InterlockedExchange(motion_subjects+i,LONG(w.players[i].locomotion));
    }
}
static void publish(){
    Snapshot next{session,group.mask,group.digest,group.tick,group.build};
    next.epoch=epoch;next.different=audit.different;
    bool any=false;
    if(group.ready()){
        next.world=active;
        for(unsigned i=0;i<seats;++i)next.admitted190[i]=group.peers[i].last;
        for(const auto& row:active.players)any|=row.person!=0;
    }
    AcquireSRWLockExclusive(&lock);
    published=next;
    network_members181::announce(next.world);
    index_subjects189(next.world);
    if(!next.world || input.cohort!=next.world.cohort)input={};
    ReleaseSRWLockExclusive(&lock);
    InterlockedExchange(&has_players,any?1:0);
    InterlockedExchange(&online,session && group.mask?1:0);
}
static void reset(){
    if(witness191::recorder.on())witness191::recorder.end();
    network_pose181::reset();
    session={};group={};active={};travel189={};audit={};++epoch;
    std::memset(connections,0,sizeof connections);publish();
}
// The same active connection predicate as eec830. Slot and connection
// identifiers are local to the engine and never supplied by another mod.
static unsigned roster(const coop_route::Battle& battle,bool& changed){
    const auto players=battle.session+coop_native_route::roster_offset;
    unsigned count=field<unsigned>(players,0x7c0),mask=0;
    if(count<2 || count>seats)return 0;
    for(unsigned i=0;i<count;++i){
        const auto player=players+i*0xf8;
        const auto flags=field<unsigned char>(player,0xf5);
        if((flags&6)!=6 || (flags&0x10))continue;
        const auto connection=field<unsigned>(player,8);
        if((group.mask>>i&1) && connection!=connections[i])changed=true;
        for(unsigned j=0;j<i;++j)if((mask>>j&1) && connection==connections[j])return 0;
        connections[i]=connection;
        mask|=1u<<i;
    }
    return mask;
}
static bool descriptor_free(){
    const auto table=field<uintptr_t>(base,0x18d9000);
    const auto count=field<unsigned>(base,0x18d9004);
    if(!table || !count || count>4096)return false;
    for(unsigned i=0;i<count;++i)if(field<unsigned>(table+i*28,0)==descriptor)return false;
    return true;
}
static bool resolve(unsigned slot,unsigned id,unsigned unit_id,unsigned mount,Actor& row,bool zero_mount=false){
    const auto p=coop_native_route::actor_from_id(session.common,id);
    if(!p || !actor152::human(base,field<uintptr_t>(p,0)) ||
       field<uintptr_t>(p,0x28)!=session.environment || field<unsigned>(p,0x1c8)!=id ||
       !field<uintptr_t>(p,0x20c) || field<unsigned char>(p,0xf0)!=1)return false;
    const auto u=field<uintptr_t>(p,0x214);
    unsigned holder=missing;
    if(!u || field<uintptr_t>(u,0x14)!=session.environment || field<unsigned>(u,4)!=unit_id ||
       !network_authority181::holder(session.environment,u,holder) || holder!=slot)return false;
    const auto h=field<uintptr_t>(p,0x210);
    if(bool(h)!=(mount!=0 || zero_mount) || (h && !network_mount_link181(h,p,u,session.environment,mount)))return false;
    if(row.person && (row.person!=p || row.formation!=u || row.locomotion!=(h?h:p)))return false;
    row.person=p;row.formation=u;row.locomotion=h?h:p;
    return true;
}
static void clear_stale(){
    if(!group.ready()){active={};travel189={};return;}
    if(active.cohort!=group.digest){active={};travel189={};}
    active.battle=session.environment;active.common=session.common;
    active.tick=group.tick;active.cohort=group.digest;active.mask=group.mask;
    for(unsigned i=0;i<seats;++i){
        auto& p=group.peers[i];
        auto& row=active.players[i];
        if(!p.live.generation || !resolve(i,p.live.actor,p.live.unit,p.live.mount,row,p.live.zero_mount)){
            row={};p.live={};travel189.by_seat[i]={};continue;
        }
        row.lease=p.live;
        if(group.tick-row.pose_tick>12){row.controls=row.flags=0;travel189.by_seat[i]={};}
        if(group.tick-row.target_tick>6){
            row.target_body=0;row.target=row.target_unit=row.target_serial=0;
        }
    }
}
constexpr unsigned controls_mask=FORWARD|BACKWARD|LEFT|RIGHT|RUN|TURN_LEFT|TURN_RIGHT|WALK_OVERRIDE;
// The exact rider is sent alongside a mounted target. Some native horses
// have serial 0 and cannot be reconstructed from the horse ID alone.
static uintptr_t target_body(const Actor& row,const Action& a){
    const unsigned target=a.data[0],id=a.data[1];
    if(!id || id==row.lease.unit)return 0;
    const bool mounted=a.count==3;
    const unsigned actor=mounted?a.data[2]:target;
    const auto rider=coop_native_route::actor_from_id(session.common,actor);
    if(!rider || rider==row.person || !actor152::human(base,field<uintptr_t>(rider,0)) ||
       field<unsigned>(rider,0x1c8)!=actor || field<uintptr_t>(rider,0x28)!=session.environment ||
       field<unsigned char>(rider,0xf0)!=1 || field<uintptr_t>(rider,0x21c))return 0;
    const auto formation=field<uintptr_t>(rider,0x214),horse=field<uintptr_t>(rider,0x210);
    if(!formation || field<uintptr_t>(formation,0x14)!=session.environment ||
       field<unsigned>(formation,4)!=id || bool(horse)!=mounted)return 0;
    if(horse && (!network_mount_link181(horse,rider,formation,session.environment,target) ||
       field<uintptr_t>(horse,0x21c)))return 0;
    const auto body=horse?horse:rider;
    const auto one=field<uintptr_t>(row.person,0x44),two=field<uintptr_t>(body,0x44);
    if(!one || !two || one==two || field<uintptr_t>(rider,0x44)!=two ||
       field<unsigned>(one,0x10)>31 || field<unsigned>(two,0x10)>31 ||
       field<unsigned>(one,0x10)==field<unsigned>(two,0x10))return 0;
    return body;
}
static void receive(unsigned source,const Action& a){
    if(source>=seats || a.slot!=source)return;
    const bool hello=a.kind==Kind::Hello, commander=a.kind==Kind::Commander;
    const bool begin=a.kind==Kind::Begin, release=a.kind==Kind::Release;
    Actor previous=active.players[source];
    auto& p=group.peers[source];
    if(!hello && !commander && !release){
        if(!group.ready() || (!begin && !p.live.matches(a)))return;
        if(begin && !p.live.matches(a))previous={};
        if(!resolve(source,a.actor,a.unit,begin?a.data[0]:p.live.mount,previous,begin?a.count==2:p.live.zero_mount))return;
    }
    if(!group.accept(source,a))return;
    audit.accept(a);
    if(witness191::recorder.on())witness191::action(witness191::Accepted,a);
    if(hello){clear_stale();return;}
    if(commander){commander76::apply181(session.environment,source,a.data,a.count);return;}
    auto& row=active.players[source];
    auto& motion=travel189.by_seat[source];
    if(release){row={};motion={};return;}
    if(begin&&!row.lease.matches(a))motion={};
    row=previous;row.lease=p.live;
    row.delivery_ticks=group.tick-a.tick;
    if(begin)return;
    switch(a.kind){
        case Kind::Pose:{
            float yaw{},pitch{};
            std::memcpy(&yaw,a.data+1,4);std::memcpy(&pitch,a.data+2,4);
            if((a.data[0]&~controls_mask) || !std::isfinite(yaw) || !std::isfinite(pitch) ||
               std::abs(yaw)>10000 || std::abs(pitch)>4 || (a.data[3]&~63u))return;
            const bool timed=(a.data[3]&TimedTravel)!=0;
            if(timed&&(a.data[3]&HeldCharge))return;
            const bool aim_change=((a.data[3]^row.flags)&Aim)!=0;
            row.controls=a.data[0];row.yaw=yaw;row.pitch=pitch;row.flags=a.data[3]&~unsigned(TimedTravel);
            if(row.flags&(Aim|AimWalk|Crouch))row.controls&=~RUN;
            row.pose_tick=group.tick;
            // A change of aim cancels deferred footwork. Retain steps while
            // aiming, with the newest sight line and the walk speed limit.
            if(!timed||aim_change)motion={};
            if(timed && witness191::recorder.on())witness191::recorder.mark(witness191::PoseQueue,
                {source,a.tick,a.serial,a.lease,motion.count,motion.last_sample,
                 unsigned(motion.sampled),row.controls,row.flags,unsigned(aim_change)});
            if(timed)motion.offer(a.tick,row);
            break;
        }
        case Kind::Pick:{
            const auto body=target_body(row,a);
            if(!body)return;
            row.target_body=body;row.target=a.data[0];row.target_unit=a.data[1];
            row.target_serial=a.serial;row.target_tick=group.tick;
            break;
        }
        case Kind::Press:
            if(!a.data[0] || (a.data[3]!=1 && a.data[3]!=2) || a.data[4]>30000000u ||
               !a.data[2] || a.data[2]==row.lease.unit || a.data[1]==(row.lease.mounted()?row.lease.mount:row.lease.actor))return;
            // An unpossessed opposing horse may legitimately have serial zero.
            // The QTE checks the exact live pair, unit, token and camera lease
            // before accepting this pending input. No lookup or order by id 0.
            row.response={a.data[0],a.data[1],a.data[2],a.data[3],a.data[4]};
            row.response_serial=a.serial;
            break;
        case Kind::Climb:
            if(!row.lease.mounted()){motion={};row.climb_serial=a.serial;row.climb_tick=group.tick;}
            break;
        case Kind::Cheer:
            if(!manual_translation173(row.controls,row.lease.mounted()) && !(row.flags&Aim)){row.cheer_serial=a.serial;row.cheer_tick=group.tick;}
            break;
        case Kind::Volley:
            if(a.data[0]<=1)row.volley=a.data[0]?a.serial:0;
            break;
        case Kind::Shot:
            if((row.flags&Aim) && !(row.controls&RUN) && (!row.shot_serial || row.shot_tick!=group.tick))
                network_pose181::trigger(active,source,a);
            break;
        default:break;
    }
}
static void tick(uintptr_t battle,uintptr_t packets){
    __try{
        const auto b=coop_native_route::current_battle();
        if(!b || b.environment!=battle || !packets || !commander76::installed ||
           !coop_native_route::route_active || !connected || !fingerprint ||
           field<unsigned char>(battle,0x28254)){
            if(session)reset();
            return;
        }
        const auto now=field<unsigned>(battle,0x282bc);
        bool changed=!(b==session) || now<group.tick;
        unsigned mask=roster(b,changed);
        if(!(mask&(mask-1)))mask=0;
        if(changed || mask!=group.mask){
            network_pose181::reset();
            group={};active={};travel189={};session=b;audit={};++epoch;
            if(!descriptor_free()){reset();return;}
        }
        unsigned build=mix(fingerprint,commander76::update_operations?1u:0u);
        const auto qte=unsigned(InterlockedCompareExchange(&qte_signature,0,0));
        if(qte)build=mix(build,qte);
        group.advance(now,mask,build);
        clear_stale();
        if(witness191::recorder.on())witness191::reader(b,now);
        const auto batch=packets+4;
        const unsigned count=field<unsigned>(batch,coop_native_route::batch_count_offset);
        if(count<=seats && group.mask){
            for(unsigned i=0;i<count;++i){
                const auto addr=batch+i*coop_route::batch_stride;
                const auto size=field<unsigned>(addr,coop_route::batch_stride-4);
                if(!size || size>wire_bytes)continue;
                const auto* bytes=reinterpret_cast<const unsigned char*>(addr);
                const auto slot=coop_native_route::slot_at_tick(b,batch,i,bytes,size);
                if(witness191::recorder.on())witness191::records(slot,i,bytes,size);
                if(!visit(bytes,size,[slot](const Action& a){
                    ++audit.received;
                    if(a.build!=group.build)++audit.different;
                    if(slot>=seats){++audit.unattributed;return;}
                    receive(slot,a);
                }))++audit.malformed;
            }
        }
        if(witness191::recorder.on())witness191::travel();
        travel189.advance(active);
        network_pose181::resolve(active);
        publish();
        audit.trace();
        if(witness191::recorder.on()){
            if(!group.ready() || audit.different)witness191::recorder.end();
            else witness191::recorder.mark(witness191::ReaderEnd,
                {count,audit.received,audit.admitted,audit.unattributed,audit.malformed,audit.different,
                 audit.digest,active.players[0].controls,active.players[1].controls});
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){reset();}
}

// Only the game's window thread can append to the existing command stream.
// It also runs while in RTS view so a player need not possess to participate.
struct Sender {
    coop_route::Battle battle{};
    unsigned slot{missing},nonce{},serial{},hello{},tick{},mask{},echo{},epoch{};
    unsigned generation{},begin_tick{},first_begin_tick{},sent_pose{},last_controls{},last_flags{};
    unsigned begin_serial190{};
    struct Recall {
        unsigned cohort{},generation{},tick{},serial{},count{};
        unsigned words[max_words]{};
    } recall190{};
    unsigned shot[ranged181::words]{};
    uint64_t shot_at{};
    float yaw{},pitch{};
    bool waiting{},begun{},have_pose{},cheering{};
    unsigned volley{},last_shot{};
};
static Sender sender;
static void reset_sender189(){
    sender={};ranged181::waiting_view={};
}
static unsigned identity(){
    unsigned result=0;
    if(BCryptGenRandom(nullptr,reinterpret_cast<PUCHAR>(&result),sizeof result,
           BCRYPT_USE_SYSTEM_PREFERRED_RNG)!=0)return 0;
    return result;
}
static bool encode(const Action& item,unsigned char* packet,unsigned& bytes){
    if(!item.valid())return false;
    alignas(16) unsigned char context[16]{};
    reinterpret_cast<ContextConstructor>(base+0x1cc200)(context,packet,descriptor,0);
    const auto scalar=reinterpret_cast<actor_orders::WriteScalar>(base+0x3428c0);
    for(unsigned i=0;i<header_words+item.count;++i){
        const auto value=item.word(i);
        scalar(context,4,&value,sizeof value);
    }
    reinterpret_cast<NativeCleanup>(base+0x1d0d40)(context);
    bytes=field<unsigned>(uintptr_t(packet),QUEUE_CAPACITY);
    return bytes==item.size() && valid_packet(packet,bytes,descriptor);
}
static bool send(const Snapshot& view,Kind kind,const unsigned* data=nullptr,unsigned count=0){
    const auto battle=view.battle.environment;
    if(!battle || !sender.nonce || !input_window ||
       GetCurrentThreadId()!=GetWindowThreadProcessId(input_window,nullptr) ||
       sender.epoch!=view.epoch || !(sender.battle==view.battle) || !(coop_native_route::current_battle()==view.battle) ||
       count>max_words || (count&&!data))return false;
    unsigned local{};
    if(!network_authority181::transport_slot(battle,local) || local!=sender.slot ||
       !(view.mask>>local&1))return false;
    // A drop-in player may be waiting for their army or a gift. An offer
    // needs only a native connection. All gameplay still needs a proven seat.
    unsigned role{};
    if(kind!=Kind::Hello && (!network_authority181::local_slot(battle,role) || role!=local))return false;
    Action out{};
    out.build=view.build;out.slot=local;out.nonce=sender.nonce;out.cohort=view.digest;
    out.tick=view.tick;out.kind=kind;out.serial=sender.serial+1;
    if(!out.serial)++out.serial;
    if(kind!=Kind::Hello && !view.world)return false;
    if(kind!=Kind::Hello && kind!=Kind::Commander){
        const auto& id=possession_lease.identity;
        if(!network_actor_active() || !possession_lease.active || id.environment!=battle ||
           !network_actor_allowed(battle,id.unit))return false;
        out.actor=id.actor_id;out.unit=id.unit_id;out.lease=possession_lease.generation;
    }
    out.count=count;
    if(count)std::memcpy(out.data,data,count*4);
    const auto queue=field<uintptr_t>(battle,0x28048);
    if(!queue)return false;
    auto& used=field<unsigned>(queue+4,QUEUE_CAPACITY);
    constexpr unsigned budget=wire_bytes-512; // leave stock orders room
    if(witness191::recorder.on())witness191::action(witness191::Attempt,out,used,out.size());
    if(used>budget || out.size()>budget-used){
        if(witness191::recorder.on())witness191::action(witness191::Backpressure,out,used,out.size());
        return false;
    }
    alignas(16) unsigned char packet[QUEUE_CAPACITY+4]{};
    unsigned bytes{};
    if(!encode(out,packet,bytes) || used>budget || bytes>budget-used ||
       !append_packet(reinterpret_cast<unsigned char*>(queue+4),used,packet,bytes,descriptor)){
        if(witness191::recorder.on())witness191::action(witness191::Refused,out,used,bytes);
        return false;
    }
    sender.serial=out.serial;
    if(witness191::recorder.on())witness191::action(witness191::Append,out,used,bytes,packet);
    return true;
}
static bool send_command(uintptr_t battle,const unsigned* words,unsigned count){
    __try{
        const auto view=read();
        if(!battle || battle!=view.battle.environment || !words || !count || count>max_words)return false;
        // The UI may repeat the same recall from a drag, a card selection or
        // a retry. Until its echo one request is enough. A different command
        // (including Toggle), seat, lease, world or expired order starts fresh.
        auto& pending=sender.recall190;
        const bool recall=words[0]==commander76::Network181::Recall && count>1;
        const unsigned generation=commander76::exchange.wanted().generation;
        if(recall && pending.count==count && pending.generation==generation &&
           view.world && view.digest==pending.cohort && view.epoch==sender.epoch &&
           sender.battle==view.battle && sender.slot<seats && view.tick-pending.tick<=max_age &&
           newer(pending.serial,view.admitted190[sender.slot]) &&
           !std::memcmp(pending.words,words,count*sizeof(unsigned))){
            unsigned slot{};
            return input_window && GetCurrentThreadId()==GetWindowThreadProcessId(input_window,nullptr) &&
                coop_native_route::current_battle()==view.battle && commander_slot(battle,slot) && slot==sender.slot;
        }
        if(!send(view,Kind::Commander,words,count))return false;
        pending.count=0;
        if(recall){
            pending.cohort=view.digest;pending.generation=generation;
            pending.tick=view.tick;pending.serial=sender.serial;pending.count=count;
            std::memcpy(pending.words,words,count*sizeof(unsigned));
        }
        return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static volatile LONG requested_tick;
static bool needs_window(){
    if(!InterlockedCompareExchange(&online,0,0))return false;
    const auto next=LONG(read().tick+1);
    // Run on a new simulation tick even while this player remains in RTS.
    return InterlockedExchange(&requested_tick,next)!=next;
}
static void hello(){
    const auto view=read();
    if(witness191::recorder.on())witness191::window(view);
    unsigned slot=missing;
    if(!view.mask || !view.battle){reset_sender189();return;}
    if(!network_authority181::transport_slot(view.battle.environment,slot) || !(view.mask>>slot&1)){
        // No authority while a roster is incomplete. Keep the acknowledged
        // nonce and serial floor only within this exact roster lifetime.
        if(!(sender.battle==view.battle) || sender.mask!=view.mask ||
           sender.epoch!=view.epoch || sender.tick>view.tick)reset_sender189();
        return;
    }
    if(!(sender.battle==view.battle) || sender.slot!=slot || sender.mask!=view.mask ||
       sender.tick>view.tick || sender.epoch!=view.epoch || !sender.nonce){
        reset_sender189();sender.battle=view.battle;sender.slot=slot;
        sender.mask=view.mask;sender.nonce=identity();sender.epoch=view.epoch;
    }
    sender.tick=view.tick;
    if(sender.hello && sender.echo==view.digest &&
       view.tick-(sender.hello-1)<(view.world ? 32u : 4u))return;
    const unsigned data[]={version,view.mask};
    if(send(view,Kind::Hello,data,2)){sender.hello=view.tick+1;sender.echo=view.digest;}
}
static bool sending(const Snapshot& s){
    return s.world && s.battle==sender.battle && sender.slot<seats &&
           s.battle.environment==possession_lease.identity.environment;
}
static void flush_input(const Snapshot& view){
    AcquireSRWLockShared(&lock);
    const auto result=input;
    ReleaseSRWLockShared(&lock);
    const auto& id=possession_lease.identity;
    if(!result.input.token || result.lease!=possession_lease.generation ||
       result.actor!=id.actor_id || result.unit!=id.unit_id || result.cohort!=view.world.cohort)return;
    const auto& p=result.input;
    const unsigned words[]{p.token,p.enemy,p.formation,p.button,p.elapsed_us};
    if(!send(view,Kind::Press,words,5))return;
    AcquireSRWLockExclusive(&lock);
    if(input.input.token==p.token)input={};
    ReleaseSRWLockExclusive(&lock);
}
static bool release(){
    ranged181::waiting_view={};sender.waiting=false;
    auto view=read();
    if(!sender.begun || !sending(view) || sender.generation!=possession_lease.generation)return true;
    if(!send(view,Kind::Release))return false;
    sender.begun=sender.waiting=sender.have_pose=false;
    return true;
}
static void outgoing(bool blocked,unsigned travel,bool climbing=false){
    const auto view=read();
    if(!sending(view))return;
    const auto tick=view.tick,lease=possession_lease.generation;
    const auto& id=possession_lease.identity;
    if(lease!=sender.generation){
        ranged181::waiting_view={};
        sender.generation=lease;
        sender.begun=sender.have_pose=sender.waiting=sender.cheering=false;
        sender.volley=sender.last_shot=0;
    }
    const auto* echo=view.world.find(id.actor_id,id.unit_id);
    // The host can wait four native batches for its first Begin. Keep
    // sending movement during that interval. Only repeat the Begin if the
    // reader has passed it without the lease or its echo is overdue.
    const auto age=tick-sender.begin_tick;
    const bool passed=sender.slot<seats && !newer(sender.begin_serial190,view.admitted190[sender.slot]);
    if(!sender.begun || ((!echo || echo->lease.generation!=lease) && age>=5 && (passed||age>12))){
        const unsigned mount[]{id.mount_id,1};
        if(!send(view,Kind::Begin,mount,id.mount && !id.mount_id?2:1))return;
        sender.begin_serial190=sender.serial;
        if(!sender.begun)sender.first_begin_tick=tick;
        sender.begin_tick=tick;sender.begun=true;sender.have_pose=false;sender.volley=0;
    }
    // The timed answer must cross even when the exchange owns movement.
    flush_input(view);
    if(blocked)travel=0;
    unsigned flags{};
    if(!blocked){
        if(state->aiming && equipment_personal152)flags|=Aim;
        if(state->follow)flags|=Follow;
        if(walk_only173())flags|=AimWalk;
        if(personal_sneak173())flags|=Crouch;
        if((charge_physical_input148&ChargePrimary199) && charge_forward_sprint199(travel) &&
           !state->aiming && !(flags&(AimWalk|Crouch)) && (!equipment_ranged81 ||
           (equipment_slot81==equipment81::Melee && equipment_unit_melee134)))flags|=HeldCharge;
    }
    // Releasing aim or entering an exchange cancels the trigger even when
    // the command buffer cannot fit this frame's pose.
    if(!(flags&Aim)){
        ranged181::waiting_view={};sender.waiting=false;
        InterlockedExchange(&state->fire_request,0);
        if(blocked){attack_press174.clear();cheer_request.clear();}
    }
    const bool timed=!blocked&&!climbing&&!(flags&HeldCharge);
    if(timed)flags|=TimedTravel;
    const bool stepping=timed&&(travel&travel_axes189);
    float yaw=state->yaw,pitch=state->pitch;
    if(!std::isfinite(yaw)||!std::isfinite(pitch))return;
    yaw=std::remainder(yaw,6.283185307f);
    const bool change=travel!=sender.last_controls || flags!=sender.last_flags;
    if(!sender.have_pose || change || tick-sender.sent_pose>=5 ||
       (tick!=sender.sent_pose && (stepping || std::abs(yaw-sender.yaw)>.01f || std::abs(pitch-sender.pitch)>.01f))){
        unsigned payload[]={travel,0,0,flags};
        std::memcpy(payload+1,&yaw,4);std::memcpy(payload+2,&pitch,4);
        if(!send(view,Kind::Pose,payload,4))return;
        sender.last_controls=travel;sender.last_flags=flags;sender.sent_pose=tick;
        sender.have_pose=true;sender.yaw=yaw;sender.pitch=pitch;
    }
    if(blocked)return;
    const unsigned manual=equipment_personal152 &&
        command_fire_mode100==LONG(command100::FireMode::OnCommand)?1u:0u;
    if(manual!=sender.volley){
        if(!send(view,Kind::Volley,&manual,1))return;
        sender.volley=manual;
    }
    const auto now=GetTickCount64();
    if(echo && echo->shot_serial && sender.last_shot!=echo->shot_serial){
        sender.last_shot=echo->shot_serial;++state->shots_queued;
    }
    if(flags&Aim){
        if(sender.waiting && (now-sender.shot_at>350 || !ranged181::current(sender.shot)))sender.waiting=false;
        if(!sender.waiting && ranged181::intent(sender.shot)){
            sender.waiting=true;sender.shot_at=now;
        }
        if(sender.waiting && send(view,Kind::Shot,sender.shot,ranged181::words))sender.waiting=false;
    }
    if(!(flags&Aim)){
        Opponent174 target{};
        const unsigned token=attack_press174.peek(lease,id.actor_id,id.unit_id,now,target);
        if(token && target.environment==view.battle.environment && target.words[0] && target.words[3]){
            const unsigned enemy[]{target.words[1],target.words[3],target.rider_serial};
            if(send(view,Kind::Pick,enemy,target.words[5]?3:2))attack_press174.consume(token);
        }
    }
    if(cheer_request.take(lease,now))sender.cheering=true;
    if(manual_translation173(travel,id.mount!=0)||flags&Aim)sender.cheering=false;
    if(sender.cheering && send(view,Kind::Cheer))sender.cheering=false;
}
static void install(const std::string& engine,const std::string& adapter){
    unsigned h=mix(version,bridge_version);
    for(auto c:engine)h=mix(h,unsigned(c));
    for(auto c:adapter)h=mix(h,unsigned(c));
    fingerprint=h;
    commander76::holder181=network_authority181::holder;
    commander76::local_slot181=commander_slot;
    commander76::send181=send_command;
    commander76::online181=paired;
    commander76::battle_tick181=tick;
}
} // namespace network181
extern "C" __declspec(dllexport) bool __cdecl PossessionNetwork181(coop181::Link* link){
    if(!link || link->bytes!=sizeof(*link) || link->version_id!=coop181::bridge_version || !link->module_tag)return false;
    link->display=network181::display;
    link->read=network181::world;
    link->submit=network181::submit;
    link->disconnect=network181::disconnect;
    InterlockedExchange(&network181::qte_signature,LONG(link->module_tag));
    InterlockedExchange(&network181::connected,1);
    return true;
}
