#pragma once
#include <optional>
#include "ordered_bridge181.h"

// Included by the QTE module after its native ports. Camera ownership controls
// publication and input only. Either PC can be completely in overhead view.
namespace coop_melee181 {
using coop181::World;
constexpr unsigned count=coop181::seats, none=coop181::missing;
constexpr uint64_t marker=0x53324d5000000000ull;
static coop181::Link link{coop181::bridge_version,sizeof(coop181::Link)};
static SRWLOCK access=SRWLOCK_INIT;
struct Meter {
    transport::Payload data{};
    unsigned actor{},unit{},seat{none};
    bool submitted{};
};
static bool same_prompt(const Snapshot& a,const Snapshot& b){
    return a.active && b.active && a.serial==b.serial && a.action==b.action &&
           a.opponent==b.opponent && a.opponent_unit==b.opponent_unit;
}
static bool same_meter(const Meter& a,const Meter& b){
    return a.seat==b.seat && a.actor==b.actor && a.unit==b.unit &&
           a.data.lease==b.data.lease && a.data.anchor.battle==b.data.anchor.battle &&
           same_prompt(a.data.prompt,b.data.prompt);
}
// Local feedback only. The ordered response is still the sole source of
// the decision. Keep the submitted frame from moving or showing a false
// timeout while it waits in the game's command queue.
static void hold_frame(Meter& m,const Snapshot& shown){
    m.submitted=true;
    m.data.prompt=shown;
    m.data.prompt.paused=m.data.anchor.paused;
    m.data.anchor.horizon=m.data.anchor.simulation;
}
struct Contact {
    uint32_t address{},cohort{},slot{},other{none},ordinal{},start_tick{};
    uint64_t generation{};
    NativeActor first{},second{};
    ClockFrame clock{};
    unsigned other_lease{};
    bool busy{},removed{},returning{};
    std::optional<OrderedBridge181> ordered;
};
static Contact contacts[count];
static EncounterAdmission admission_by_seat[count];
static Meter meters[count];
static unsigned last_pick[count]{},orders[count]{},round;
static volatile LONG live{};
struct Scope {
    Contact* contact{};
    const World* world{};
    effective::Capture samples[16]{};
    unsigned used{};
    bool updating{};
};
static __declspec(thread) Scope* current;

static void connect(HMODULE movement){
    wchar_t path[MAX_PATH]{};
    auto bytes=GetModuleFileNameW(module,path,MAX_PATH);
    require(bytes && bytes<MAX_PATH,"Cannot identify loaded QTE component");
    const auto digest=hash_file(path);
    require(digest.size()==64,"Cannot verify loaded QTE component");
    unsigned tag=coop181::bridge_version;
    for(unsigned char c:digest)tag=coop181::mix(tag,c);
    link.module_tag=tag?tag:1;
    auto fn=reinterpret_cast<coop181::Connect>(GetProcAddress(movement,"PossessionNetwork181"));
    if(!fn)fn=reinterpret_cast<coop181::Connect>(GetProcAddress(movement,"_PossessionNetwork181"));
    require(fn&&fn(&link)&&link.read&&link.submit&&link.display&&link.disconnect,"Multiplayer modules are incompatible");
}
static void stop(){
    if(link.disconnect)link.disconnect();
}
static bool held(const coop181::Actor& a,const NativeActor& actor) {
    return a.person && a.locomotion==actor.address && a.formation==actor.unit &&
           (a.lease.mounted()?a.lease.mount:a.lease.actor)==actor.serial && a.lease.unit==actor.unit_serial;
}
static unsigned seat_of(const World& w,const NativeActor& actor){
    for(unsigned i=0;i<count;++i)if(held(w.players[i],actor))return i;
    return none;
}
static bool valid_pair(const Contact& c,const World& w){
    if(c.cohort!=w.cohort || c.slot>=count || !c.ordered ||
       !held(w.players[c.slot],c.first) ||
       w.players[c.slot].lease.generation!=c.ordered->gate.pending_key().pair.lease)return false;
    if(c.other!=none && (!held(w.players[c.other],c.second) ||
        w.players[c.other].lease.generation!=c.ordered->duel.second.pair.lease))return false;
    return true;
}
// Only simulation workers touch the bridge itself. Publish small immutable
// snapshots for the local renderer and for collision/foreign-release checks.
static void discard(Contact& c){
    if(!c.address)return;
    for(auto seat:{c.slot,c.other})if(seat<count)
        admission_by_seat[seat].removed(c.address,c.generation,c.clock);
    meters[c.slot]={};
    if(c.other<count)meters[c.other]={};
    c={};InterlockedDecrement(&live);
}
static void removed(uint32_t address,uint64_t generation){
    if(!live)return;
    AcquireSRWLockExclusive(&access);
    for(auto& c:contacts)if(c.address==address && c.generation==generation){
        if(c.busy)c.removed=true;else discard(c);
    }
    ReleaseSRWLockExclusive(&access);
}
static bool conflict(uint32_t witness,uint32_t actor=0){
    if(!live)return false;
    struct Held {uint32_t address;NativeActor a,b;};
    Held pairs[count]{};unsigned n=0;
    AcquireSRWLockShared(&access);
    for(const auto& c:contacts)if(c.address && c.address!=witness && c.second.address && !c.removed)
        pairs[n++]={c.address,c.first,c.second};
    ReleaseSRWLockShared(&access);
    for(unsigned i=0;i<n;++i){
        const auto& p=pairs[i];
        if(actor ? reservation::preserve_release(reader(),engine,p.address,witness,actor,p.a,p.b)
                 : reservation::overlaps(reader(),engine,p.address,witness,p.a,p.b))return true;
    }
    return false;
}
static bool score(uint32_t self,uint32_t a,uint32_t b,uint32_t pair){
    auto* scope=current;
    if(!scope)return false;
    const auto& c=*scope->contact;
    effective::Capture sample{};
    if(effective::capture(reader(),engine,c.address,c.generation,self,a,b,pair,sample) &&
       effective::belongs(reader(),engine,sample) &&
       (sample.a.actor==c.first.address || sample.b.actor==c.first.address)){
        unsigned index=0;
        while(index<scope->used && (scope->samples[index].a.actor!=sample.a.actor ||
              scope->samples[index].b.actor!=sample.b.actor))++index;
        if(index<16){
            scope->samples[index]=sample;
            if(index==scope->used)++scope->used;
        }
    }
    return true;
}
static bool powers(void*,uint32_t a,uint32_t b,float& own,float& rival){
    if(!current)return false;
    for(unsigned i=0;i<current->used;++i){
        const auto& s=current->samples[i];
        if((s.a.actor==a&&s.b.actor==b)||(s.a.actor==b&&s.b.actor==a))
            return effective::powers(s,native_score,native_mitigation,a,b,own,rival,nullptr);
    }
    return false;
}
static uint32_t prepare(void*,uint32_t address){return native_prepare(reinterpret_cast<void*>(address));}
static bool protect_approach(uint32_t a,uint32_t b){
    if(!current || !current->updating)return false;
    const auto& c=*current->contact;
    if(!c.returning || !c.second.address || !c.ordered || !c.ordered->retired ||
       !((a==c.first.address && b==c.second.address)||(b==c.first.address && a==c.second.address)))return false;
    uint8_t playing{};uint32_t left{},right{};
    return reader().get(c.address+0xd1,playing) && !playing &&
        reader().get(a+0x688,left) && reader().get(b+0x688,right) &&
        left==c.address && right==c.address &&
        reservation::owns(reader(),engine,c.address,c.first) &&
        reservation::owns(reader(),engine,c.address,c.second);
}
static uint32_t update(void*,uint32_t address){
    if(!current || current->contact->address!=address)return native_update(reinterpret_cast<void*>(address));
    current->updating=true;
    uint32_t result{};
    __try{result=native_update(reinterpret_cast<void*>(address));}
    __finally{current->updating=false;}
    return result;
}
static uint32_t routed(void*,uint32_t address,const NativeActor&,const NativeActor&,const NativeVerdict&,
                       const NativePlan*){return prepare(nullptr,address);}
static uint32_t retarget(void*,uint32_t address,const NativeVerdict& result,const NativePlan* plans){
    uint32_t stage{};
    return retarget::rebuild(address,result,plans,retarget_ports,stage);
}
static bool reserve(void*,const WitnessKey& key,const NativeActor& p,const NativeActor& enemy){
    if(!current || !key.valid())return false;
    auto& c=*current->contact;
    if(!same_actor(c.first,p) || !held(current->world->players[c.slot],p))return false;
    AcquireSRWLockExclusive(&access);
    bool ok=!c.removed;
    for(const auto& other:contacts)if(other.address && &other!=&c &&
        (other.first.address==enemy.address || other.second.address==enemy.address ||
         other.first.address==p.address || other.second.address==p.address))ok=false;
    const auto rival=seat_of(*current->world,enemy);
    const auto second=rival<count?current->world->players[rival].lease.generation:0;
    if(ok && rival<count)ok=rival!=c.slot && !contacts[rival].address &&
        admission_by_seat[rival].allowed(c.cohort,second,c.clock.tick);
    if(ok)ok=admission_by_seat[c.slot].acquire(key,c.clock.tick);
    if(ok && rival<count){
        WitnessKey mirror{key.address,key.generation,{c.cohort,second,enemy.serial,p.serial,enemy.unit_serial,p.unit_serial}};
        ok=admission_by_seat[rival].acquire(mirror,c.clock.tick);
    }
    if(ok){c.second=enemy;c.other=rival;c.other_lease=second;}
    ReleaseSRWLockExclusive(&access);
    return ok;
}
static uint32_t pick(void*,const Owner&,uint32_t token,NativeActor& target){
    if(!current)return 0;
    const auto& c=*current->contact;
    const auto& row=current->world->players[c.slot];
    if(!row.target_serial || last_pick[c.slot]==row.target_serial)return 0;
    if(token){
        if(token!=row.target_serial || target.serial!=row.target || target.unit_serial!=row.target_unit ||
           target.address!=row.target_body)return 0;
        last_pick[c.slot]=token;
        return token;
    }
    SelectionInput input{};
    if(!selection_input(reader(),c.address,engine,input))return 0;
    for(unsigned i=0;i<input.count;++i){
        uint32_t a{};NativeActor candidate{};
        if(reader().get(input.begin+i*4,a) && actor_identity(reader(),a,c.address,engine,candidate,true) &&
           candidate.address==row.target_body && candidate.serial==row.target &&
           candidate.unit_serial==row.target_unit){target=candidate;break;}
    }
    // As in solo, a tap on a different encounter cannot pick a substitute.
    return row.target_serial;
}
static bool replay(uint32_t caller,uint32_t context,uint32_t begin,uint32_t end,
                   uint32_t flags,uint32_t extra,NativeVerdict& out){
    return current && current->contact->ordered && current->contact->ordered->gate.try_replay(
        current->contact->address,caller,context,begin,end,flags,extra,out);
}
static void show(const duel181::Side& side,const World& w,double age,double dt,double rate){
    if(!side.required())return;
    const auto& a=w.players[side.seat];
    const double now=wall();
    Meter m{};
    m.actor=a.lease.actor;m.unit=a.lease.unit;m.seat=side.seat;
    auto& data=m.data;
    data.pid=GetCurrentProcessId();data.enabled=1;data.occupied=1;
    data.lease=a.lease.generation;
    data.prompt=side.view(age,rate==0);
    data.anchor={marker|w.cohort,now,age,age+dt,rate,true,rate==0};
    data.published_wall=now;
    AcquireSRWLockExclusive(&access);
    auto& prior=meters[side.seat];
    if(!side.done() && same_meter(prior,m)){
        // Repeated preparation/update callbacks within one battle tick
        // must not restart the displayed interval.
        if(prior.data.anchor.simulation==age && prior.data.anchor.speed==rate)
            data.anchor.wall=prior.data.anchor.wall;
        if(prior.submitted)hold_frame(m,prior.data.prompt);
    }
    prior=m;
    ReleaseSRWLockExclusive(&access);
}
static bool local_meter(const World& w,const observation::PossessionPrefix& p,Meter& m){
    if(!p.ready || p.mode!=2 || p.release || p.stop || !p.lease_generation)return false;
    bool found=false;
    for(unsigned i=0;i<count;++i){
        const auto& a=w.players[i];
        if(a.person && a.lease.generation==p.lease_generation && a.lease.actor==p.actor_id &&
           a.lease.unit==p.unit_id){
            AcquireSRWLockShared(&access);m=meters[i];ReleaseSRWLockShared(&access);
            found=m.actor==p.actor_id && m.unit==p.unit_id && m.data.lease==p.lease_generation &&
                  m.data.anchor.battle==(marker|w.cohort);
            break;
        }
    }
    return found;
}
// A possession write can overlap the 8 ms publication poll. Leave the last
// verified frame alone for one missed poll if its exact witness is still
// present. This neither republishes it nor allows a click without a fresh read.
static bool busy_frame(const World& w,const transport::Payload& previous,double now){
    if(previous.anchor.battle!=(marker|w.cohort) || !previous.lease ||
       !previous.prompt.active || previous.prompt.result!=Result::Pending ||
       now<previous.published_wall || now-previous.published_wall>=.016)return false;
    bool retain=false;
    AcquireSRWLockShared(&access);
    for(unsigned i=0;i<count && !retain;++i){
        const auto& a=w.players[i];
        const auto& m=meters[i];
        retain=a.person && a.lease.generation==previous.lease && a.lease.actor==m.actor &&
             a.lease.unit==m.unit && m.data.lease==previous.lease &&
             m.data.anchor.battle==previous.anchor.battle && m.data.prompt.result==Result::Pending &&
             same_prompt(m.data.prompt,previous.prompt);
    }
    ReleaseSRWLockShared(&access);
    return retain;
}
// Called under the ordinary publication coordinator. Only this local stage
// reads the camera lease. A passive observer has the same simulated exchange.
static bool publish_local(){
    if(!link.read)return false;
    World w{};Meter m{};observation::PossessionPrefix p{};
    const bool active=link.read(&w);
    const bool coherent=active && possession_snapshot93(p);
    if(active && possession && !coherent){
        transport::Payload previous{};
        if(transport::read(publication,previous) && busy_frame(w,previous,wall()))return true;
    }
    if(!coherent || !local_meter(w,p,m)){
        link.display(0,0);
        if(!active)return false;
        transport::publish(publication,{});
        return true;
    }
    auto& data=m.data;
    data.published_wall=wall();
    if(delivery_clock.speed==0 && delivery_clock.battle){
        data.anchor.paused=true;data.anchor.speed=0;data.prompt.paused=true;
    }
    if(coop_melee_trace.on()){
        coop_trace::Event event{};
        event.network=1;event.kind=coop_trace::Prompt;event.tick=w.tick;
        event.value[0]=unsigned(data.prompt.serial);event.value[1]=unsigned(data.prompt.result);
        event.value[2]=data.prompt.active;event.value[3]=unsigned(data.prompt.action);
        event.value[4]=m.actor;event.value[5]=data.prompt.opponent;
        static coop_trace::Event previous{};
        if(std::memcmp(event.value,previous.value,sizeof event.value)){
            previous=event;coop_melee_trace.write(event);
        }
    }
    link.display(unsigned(data.lease),1);
    transport::publish(publication,data);
    return true;
}
static bool paired(const transport::Payload& data){
    return (data.anchor.battle>>32)==(marker>>32);
}
static bool press(const transport::Payload& data,const Click& click){
    const Presses184 fresh{click.left&&click.eligible.left,click.right&&click.eligible.right};
    const auto& seen=click.shown93;
    if(!link.submit || !link.read || !click.visible93 || !click.focused || click.paused || !fresh.any() ||
       !paired(data) || click.battle!=data.anchor.battle || click.serial!=seen.serial ||
       !same_prompt(data.prompt,seen) || seen.paused || data.prompt.paused || data.anchor.paused ||
       seen.result!=Result::Pending || data.prompt.result!=Result::Pending ||
       !std::isfinite(seen.response_elapsed) || seen.response_elapsed<0 ||
       seen.response_elapsed>=response_deadline(data.prompt))return false;
    observation::PossessionPrefix p{};World w{};Meter meter{};
    if(!link.read(&w) || !possession_snapshot93(p) || !local_meter(w,p,meter) ||
       data.anchor.battle!=meter.data.anchor.battle || data.lease!=p.lease_generation ||
       !same_prompt(meter.data.prompt,seen) || meter.data.prompt.result!=Result::Pending ||
       meter.data.prompt.paused || meter.submitted || meter.seat>=count)return false;
    coop181::Response r{w.cohort,p.lease_generation,p.actor_id,p.unit_id,
        {unsigned(click.serial),seen.opponent,seen.opponent_unit,unsigned(fresh.answer(seen.action)),
         unsigned(std::llround(seen.response_elapsed*1e6))}};
    if(!link.submit(&r))return false;
    AcquireSRWLockExclusive(&access);
    auto& local=meters[meter.seat];
    if(same_meter(meter,local) && local.data.prompt.result==Result::Pending)
        hold_frame(local,seen);
    ReleaseSRWLockExclusive(&access);
    return true;
}
static uint32_t process(Contact& c,const World& w,bool updating,const NativeClock& clock) {
    const auto seat=c.slot;
    const auto& player=w.players[seat];
    const unsigned lease=player.lease.generation;
    c.clock={c.cohort,clock.tick,0,clock.step,clock.speed};
    if(c.returning){
        // Once the selector has consumed the decision, native playback
        // survives an exit or gift even if another player remains possessed.
        // Rebuild can return a still-aligning stock witness. Continue original
        // preparation on its next update, without rerunning the role selector.
        if(waiting_for_alignment(c.address))return prepare(nullptr,c.address);
        return updating?update(nullptr,c.address):prepare(nullptr,c.address);
    }
    if(!lease || !held(player,c.first) || c.cohort!=w.cohort)return 1;
    Owner own{w.cohort,lease,uint32_t(w.battle),c.first,true};
    if(!c.ordered){
        BridgeCalls ports{nullptr,prepare,update,routing,facing_ready,retarget,powers,
                          retain_selected_pair,routed,reserve,pick};
        c.ordered.emplace(reader(),selection_ports.calls(),ports,engine);
    }
    auto& pair=*c.ordered;
    if(!pair.duel.first.required()){
        if(pair.gate.occupied() && pair.gate.pending_key().pair.lease!=lease)return 1;
        AcquireSRWLockExclusive(&access);
        const bool allow=admission_by_seat[seat].matches(c.address,c.generation) ||
            admission_by_seat[seat].allowed(w.cohort,lease,clock.tick);
        ReleaseSRWLockExclusive(&access);
        const auto answer=pair.gate.prepare(c.address,c.generation,own,allow);
        if((answer&255)!=0)return answer;
        if(!pair.gate.occupied()){c.returning=true;return answer;}
        if(!pair.gate.snapshot().active)return answer;
        const auto rival=seat_of(w,c.second);
        if(rival!=c.other || (rival<count && w.players[rival].lease.generation!=c.other_lease) ||
           !pair.start(seat,rival,c.other_lease,clock.tick,clock.step,c.ordinal))return 1;
    }
    if(!valid_pair(c,w) || !pair.valid() || clock.tick<pair.duel.start_tick)return 1;
    auto& duel=pair.duel;
    const double age=duel.age(clock.tick);
    if(age>MaximumResponseSeconds95+duel181::maximum_transit+1)return 1;
    for(auto* side:{&duel.first,&duel.second})if(side->required()){
        side->advance(age,w.players[side->seat],duel.interval);
        show(*side,w,age,clock.step,clock.speed);
    }
    if(!duel.complete())return 0;
    const auto answer=pair.finish();
    c.returning=true;
    return answer;
}
static unsigned involved(const World& w,uint32_t witness,NativeActor& found){
    // Filter the small pre-prepare vector first. No score, RNG, selection or
    // additional role evaluation for the many unrelated native encounters.
    auto r=reader();unsigned n{};
    if(!r.get(witness+0x24,n) || n<2 || n>5)return none;
    uint32_t candidates[5]{};
    if(!r.get(witness+0x10,candidates))return none;
    unsigned seat=none;
    for(unsigned i=0;i<count;++i){
        const auto& actor=w.players[i];
        if(!actor.person)continue;
        bool member=false;
        for(unsigned j=0;j<n;++j)if(candidates[j]==actor.locomotion)member=true;
        NativeActor body{};
        if(!member || !actor_identity(r,actor.locomotion,witness,engine,body,true) || !held(actor,body))continue;
        // The native charge has already won this contact on every machine.
        // Its task may be marked done between queueing and preparation.
        if(stock_charge_task140(r,body.address) || stock_charge_jump140(r,body))return none;
        // A targeted member gets first refusal. Resolve ties in roster order.
        if(seat==none || (actor.target_serial && !w.players[seat].target_serial)){seat=i;found=body;}
    }
    return seat;
}
static bool handle(uint32_t witness,uint64_t gen,bool updating,uint32_t& answer){
    if(!link.read || !witness || !gen || current)return false;
    World w{};
    const bool online=link.read(&w);
    if(!online && !live)return false;
    uint32_t env{};
    if(!reader().get(witness+4,env))return false;
    const bool participating=online && w.battle==env;
    NativeActor selected{};
    const auto seat=participating&&!updating?involved(w,witness,selected):none;
    Contact* slot=nullptr;
    bool blocked=false,retired=false;
    AcquireSRWLockExclusive(&access);
    if(participating && round!=w.cohort){
        round=w.cohort;
        for(unsigned i=0;i<count;++i)orders[i]=last_pick[i]=0;
    }
    for(auto& c:contacts){
        if(!c.address)continue;
        const bool same=c.address==witness && c.generation==gen;
        if(!participating || w.cohort!=c.cohort || (c.address==witness && !same)){
            if(same && !c.returning)retired=true;
            if(c.busy)c.removed=true;else discard(c);
            continue;
        }
        if(same){slot=&c;break;}
        if(seat!=none && (seat==c.slot || seat==c.other))blocked=true;
    }
    if(!slot && !retired && !blocked && seat!=none){
        auto& c=contacts[seat];
        if(!c.address){
            c={};c.slot=seat;c.generation=gen;c.address=witness;c.cohort=w.cohort;
            c.first=selected;c.start_tick=w.tick;c.ordinal=++orders[seat];slot=&c;
            InterlockedIncrement(&live);
        }else blocked=true;
    }
    const bool busy=slot&&slot->busy;
    if(slot)slot->busy=true;
    ReleaseSRWLockExclusive(&access);
    if(!slot){
        if(retired || blocked || (participating && conflict(witness))){answer=1;return true;}
        if(!participating)return false;
        answer=updating?update(nullptr,witness):prepare(nullptr,witness);
        return true;
    }
    if(busy){answer=0;return true;}
    Scope scope{};scope.contact=slot;scope.world=&w;
    NativeClock clock{};
    current=&scope;answer=1;
    __try{
        if(battle_clock(reader(),env,engine,clock) && clock.common==w.common)
            answer=process(*slot,w,updating,clock);
    }__finally{
        current=nullptr;
        AcquireSRWLockExclusive(&access);
        slot->busy=false;
        uint8_t playing{};
        if(!slot->removed && slot->returning && reader().get(slot->address+0xd1,playing) && playing)
            for(auto id:{slot->slot,slot->other})if(id<count)
                admission_by_seat[id].started(slot->address,slot->generation);
        if(slot->removed || (answer&255))discard(*slot);
        else if(slot->returning){
            // Presentation is released independently from native playback.
            // Keep a short completion frame for both attack and defense.
            for(auto seat_id:{slot->slot,slot->other})if(seat_id<count){
                auto& m=meters[seat_id];
                if(m.data.prompt.active && wall()-m.data.published_wall>.4)m={};
            }
        }
        ReleaseSRWLockExclusive(&access);
    }
    return true;
}
} // namespace coop_melee181
