#pragma once
#include "exact_replay_carrier147.h"

// The save-only view borrows stock replay metadata and keeps native command bytes intact.
namespace replay147 {
using namespace exactreplay147;
constexpr uintptr_t tick_rva=0x303430, save_rva=0xb90710;
constexpr uintptr_t assign_rva=0xb8f170, copy_rva=0xb8db10;
using NativeTick=void(__thiscall*)(void*,const unsigned char*,void*);
using NativeSave=void*(__cdecl*)(void*,const unsigned char*);
static NativeTick native_tick;
static NativeSave native_save;
using NativeCopy=void*(__thiscall*)(void*,const unsigned char*);
static NativeCopy native_assign,native_copy;
static bool installed;
static bool shared_tick181;
static SRWLOCK lock=SRWLOCK_INIT;
static uintptr_t recording_env,recorder;
static uint32_t recording_tick;
static bool capture_failed,recording;
static std::vector<Event> captured;
struct ReplaySource {
    uintptr_t owner{},ticks{},digests{};
    uint32_t count{},last_digest{};
    bool operator==(const ReplaySource& rhs) const noexcept {
        return owner==rhs.owner&&ticks==rhs.ticks&&digests==rhs.digests&&
            count==rhs.count&&last_digest==rhs.last_digest;
    }
};
static std::vector<ReplaySource> copies;
static uintptr_t playing_env;
static volatile LONG playing_tick;
// The save writer and reader share a single per-tick bound. Zero is a
// valid actor serial, so only a cleared event kind means consumed.
struct Batch {
    Event events[event_limit_per_tick]{};
    size_t count{};
    bool push(Event event) noexcept {
        if(count==event_limit_per_tick)return false;
        events[count++]=event;
        return true;
    }
};
static Batch playing;
static volatile LONG kinds185[2]{};
static_assert(unsigned(Kind::wall_mode185)<64);
static void update_hints185(const Batch& batch){
    uint32_t masks[2]{};
    for(size_t i=0;i<batch.count;++i){
        const auto kind=unsigned(batch.events[i].kind);
        if(kind&&kind<64)masks[kind/32]|=uint32_t(1)<<(kind%32);
    }
    for(unsigned i=0;i<2;++i)InterlockedExchange(&kinds185[i],LONG(masks[i]));
}
struct ViewTrack185 {
    Event previous{},current{};
    unsigned epoch{};
    uintptr_t env{};
    ULONGLONG tick_time{};
    unsigned interval_ms{};
};
static ViewTrack185 views;
static Event recorded_owner;
static unsigned view_session185;
static bool motion_kind(Kind k){return k==Kind::motion||k==Kind::mounted_motion185;}
static bool has_value(const Event& event){return event.kind!=Kind{};}
static uintptr_t playback_session;
static uint32_t last_playback_tick;
static volatile LONG playback_epoch;
static bool playback_failed;
static volatile LONG callback_tick;
// Only call while holding lock. The final results object outlives the
// battle's recorder, so retiring that address must keep the proven copies.
static void retire_recorder(){
    recording=false;
    recording_env=recorder=0;
    recording_tick=0;
    if(!playback_session)InterlockedExchange(&callback_tick,0);
}
static void clear_capture(){
    retire_recorder();
    captured.clear();
    copies.clear();
    capture_failed=false;
}
struct Calls {uintptr_t object{};uint16_t count{};};
static Calls unit_calls[2048], actor_calls[64];

struct ActorScope {uintptr_t actor{};uint16_t occurrence{};};
static thread_local ActorScope actor_scope;
struct MotionWitness {uintptr_t actor{};uint32_t proof{};};
static thread_local MotionWitness motion_witness;
struct UnitScope {uintptr_t unit{};Boundary boundary{};uint16_t occurrence{};};
static thread_local UnitScope unit_scope;

struct Exclusive {
    Exclusive(){AcquireSRWLockExclusive(&lock);}
    ~Exclusive(){ReleaseSRWLockExclusive(&lock);}
    Exclusive(const Exclusive&)=delete;
    Exclusive& operator=(const Exclusive&)=delete;
};

static bool token_available(){
    const auto registry=field<uintptr_t>(base,0x18d9000);
    const auto count=field<unsigned>(base,0x18d9004);
    if(!registry||!count||count>4096)return false;
    for(unsigned i=0;i<count;++i)if(field<uint32_t>(registry,i*28)==key)return false;
    return true;
}

static bool read_tick(const unsigned char* bytes,uint32_t tick,Batch& batch) noexcept {
    if(!bytes||!tick||tick>tick_limit)return false;
    __try{
        const auto count=read<uint32_t>(bytes+0x28024);
        if(count>block_limit)return false;
        for(uint32_t i=0;i<count;++i){
            const auto* queue=bytes+4+i*0x5004;
            if(!visit(queue,read<uint32_t>(queue+0x5000),tick,[&](Event event){return batch.push(event);}))return false;
        }
        return !batch.count||token_available();
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}

static void set_playback(uintptr_t env,uint32_t tick,const Batch& batch,bool valid_batch){
    Exclusive guard;
    const bool new_session=env!=playback_session||tick<=last_playback_tick||tick!=last_playback_tick+1;
    const bool already_failed=playback_failed;
    if(new_session){
        InterlockedIncrement(&playback_epoch);
        playback_session=env;
        playback_failed=false;
        views={};
        if(!++view_session185)++view_session185;
    }else{
        for(size_t i=0;i<playing.count;++i)if(has_value(playing.events[i]))playback_failed=true;
    }
    // A playback object can reuse an old recorder's address. Never append
    // events from a previous battle when a replay is copied or saved again.
    if(env&&(recorder||recording_env||!captured.empty()))clear_capture();
    last_playback_tick=tick;
    playing_env=env;
    Batch commands{};
    Event view{},owner{};
    if(valid_batch)for(size_t i=0;i<batch.count;++i){
        const auto& item=batch.events[i];
        if(stream(item.kind)==Stream::view){
            if(has_value(view)){valid_batch=false;view={};break;}
            view=item;
        }else if(item.kind==Kind::owner185){
            if(has_value(owner)){valid_batch=false;break;}
            owner=item;
        }else if(!commands.push(item)){valid_batch=false;break;}
    }
    playback_failed=playback_failed||!valid_batch;
    if(playback_failed&&!already_failed&&!new_session)InterlockedIncrement(&playback_epoch);
    // Recorded eye positions are a spectator track. They have no simulation
    // authority and can still be watched after an engine state mismatch.
    const auto wall=GetTickCount64();
    const unsigned delta=!views.tick_time?100u:unsigned(std::min<ULONGLONG>(wall-views.tick_time,250));
    views={views.current,valid_batch?view:Event{},view_session185,env,wall,delta};
    recorded_owner=playback_failed?Event{}:owner;
    playing=playback_failed?Batch{}:commands;
    update_hints185(playing);
    InterlockedExchange(&playing_tick,playing.count?LONG(tick):0);
    InterlockedExchange(&callback_tick,playing_tick);
    memset(unit_calls,0,sizeof unit_calls);
    memset(actor_calls,0,sizeof actor_calls);
}
static void fail_playback(){
    Exclusive guard;
    if(!playback_failed)InterlockedIncrement(&playback_epoch);
    playback_failed=true;
    recorded_owner={};
    playing={};
    InterlockedExchange(&playing_tick,0);
    InterlockedExchange(&callback_tick,0);
}
static void start_tick(uintptr_t env,const unsigned char* bytes){
    if(!env)return;
    const auto previous=field<uint32_t>(env,0x282bc);
    const auto tick=previous+1;
    const bool playback=field<unsigned char>(env,0x28254)!=0;
    const bool solo=!field<uintptr_t>(env,0x28248);
    if(playback&&solo){
        Batch batch;
        const bool valid_batch=read_tick(bytes,tick,batch);
        set_playback(env,tick,batch,valid_batch);
        return;
    }
    if(playback_session)set_playback(0,0,Batch{},true);
    InterlockedExchange(&callback_tick,0);
    if(!solo){
        // A multiplayer result can reuse the previous recorder's address.
        // Do not let an earlier solo prefix attach to a network replay.
        Exclusive guard;
        if(recording_env||recorder||!captured.empty())clear_capture();
        return;
    }
    const auto source=field<uintptr_t>(env,0x2825c);
    if(!source||!tick||tick>tick_limit){
        Exclusive guard;
        recording=false;
        return;
    }
    const auto previous_count=field<uint32_t>(source,0x14);
    // If the provider has already queued the next tick it is still the same
    // ordinal. In either case reject a recorder that has an unrelated origin.
    const bool aligned=previous_count==previous||previous_count==tick;
    Exclusive guard;
    if(recording_env!=env||recorder!=source||tick<=recording_tick){
        clear_capture();
        recorder=source;
        recording_env=env;
        capture_failed=!token_available();
    }
    recording_tick=tick;
    recording=aligned&&!capture_failed;
    memset(unit_calls,0,sizeof unit_calls);
    memset(actor_calls,0,sizeof actor_calls);
    InterlockedExchange(&callback_tick,recording?LONG(tick):0);
}
static void observe_tick181(uintptr_t env,const unsigned char* bytes){
    __try{
        start_tick(env,bytes);
#ifdef S2UP_REPLAY185_IO
        if(callback_tick&&recording&&env==recording_env)replay185::record_owner(env,unsigned(callback_tick));
#endif
    }
    __except(EXCEPTION_EXECUTE_HANDLER){}
}
static void __fastcall tick_hook(void* env,void*,const unsigned char* bytes,void* context){
    observe_tick181(reinterpret_cast<uintptr_t>(env),bytes);
    native_tick(env,bytes,context);
}

static uintptr_t motion_subject185(){
#ifdef S2UP_REPLAY_MEMBER185
    return locomotion_actor();
#else
    return possessed;
#endif
}
static bool member185(uintptr_t actor,uintptr_t formation,uintptr_t env,uintptr_t* rider){
#ifdef S2UP_REPLAY_MEMBER185
    return replay_member185(actor,formation,env,rider);
#else
    if(rider)*rider=0;
    return actor&&formation&&env&&(field<uintptr_t>(actor,0)==base+0x15dfec8||field<uintptr_t>(actor,0)==base+0x15dbfb4)&&
        field<unsigned char>(actor,0xf0)==1&&!field<uintptr_t>(actor,0x210)&&
        field<uintptr_t>(actor,0x214)==formation&&field<uintptr_t>(actor,0x28)==env&&
        field<uintptr_t>(formation,0x14)==env&&unit_member130(formation,actor);
#endif
}
static bool infantry(uintptr_t actor,uintptr_t formation,uintptr_t env){
    return member185(actor,formation,env,nullptr);
}
static bool append(uintptr_t env,uintptr_t owner,Event event) noexcept {
    Exclusive guard;
    if(!recording||env!=recording_env||owner!=recorder||event.tick!=recording_tick)return false;
    if(!valid(event)){capture_failed=true;recording=false;return false;}
    size_t here=0;
    const bool view=stream(event.kind)==Stream::view;
    for(auto row=captured.rbegin();row!=captured.rend()&&row->tick==event.tick;++row){
        if(view&&stream(row->kind)==Stream::view){*row=event;return true;}
        ++here;
    }
    if(captured.size()>=event_limit||here>=event_limit_per_tick){
        capture_failed=true;recording=false;return false;
    }
    try{captured.push_back(event);return true;}
    catch(...){capture_failed=true;recording=false;return false;}
}
// Position and velocity come from the original integrator, and facing is
// the native 16-bit bearing. Compare their exact bits when replaying a sample.
static uint32_t motion_proof(uintptr_t actor){
    uint32_t proof=2166136261u;
    for(unsigned i=0;i<3;++i){
        proof=(proof^field<uint32_t>(actor,0x48+i*4))*16777619u;
        proof=(proof^field<uint32_t>(actor,0x8c+i*4))*16777619u;
    }
    proof=(proof^field<uint16_t>(actor,0x64))*16777619u;
    return proof?proof:1;
}
static void finish_capture(uint32_t tick,uint32_t actor,uint32_t unit_id,uint16_t occurrence,uint32_t proof){
    Exclusive guard;
    for(auto sample=captured.rbegin();sample!=captured.rend()&&sample->tick==tick;++sample){
        if(sample->actor!=actor||sample->unit!=unit_id||!motion_kind(sample->kind)||
           sample->occurrence!=occurrence||sample->proof)continue;
        sample->proof=proof;
        return;
    }
}
static void finish_live_motion(uintptr_t actor) noexcept {
    if(!installed||!callback_tick||actor!=motion_subject185())return;
    __try{
        const auto env=field<uintptr_t>(actor,0x28),formation=field<uintptr_t>(actor,0x214);
        if(!env||!formation||field<unsigned char>(env,0x28254)||field<uintptr_t>(env,0x28248))return;
        if(!infantry(actor,formation,env))return;
        finish_capture(field<uint32_t>(env,0x282bc),field<uint32_t>(actor,0x1c8),field<uint32_t>(formation,4),
                       actor_scope.actor==actor?actor_scope.occurrence:0,motion_proof(actor));
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}
static void finish_play_motion(uintptr_t actor) noexcept {
    if(motion_witness.actor!=actor)return;
    const auto expected=motion_witness.proof;
    motion_witness={};
    __try{
        if(expected&&motion_proof(actor)!=expected)fail_playback();
    }__except(EXCEPTION_EXECUTE_HANDLER){fail_playback();}
}
static void capture_motion(uintptr_t actor,float x,float z,uint16_t facing) noexcept {
    if(!installed||actor!=motion_subject185())return;
    __try{
        const auto env=field<uintptr_t>(actor,0x28);
        uintptr_t rider{};
        if(!env||field<unsigned char>(env,0x28254)||field<uintptr_t>(env,0x28248)||
           !member185(actor,unit,env,&rider)||actor==rider||field<uintptr_t>(actor,0x18))return;
        Event event{field<uint32_t>(env,0x282bc),field<uint32_t>(actor,0x1c8),
                    field<uint32_t>(unit,4),x,z,facing,Kind::motion};
        if(rider){event.kind=Kind::mounted_motion185;event.source=field<uint32_t>(rider,0x1c8);}
        if(actor_scope.actor==actor)event.occurrence=actor_scope.occurrence;
        event.target=motion_proof(actor);
        append(env,field<uintptr_t>(env,0x2825c),event);
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

static bool take(uintptr_t env,uint32_t tick,uint32_t unit_id,uint32_t actor_id,Stream lane,
                 Boundary boundary,uint16_t occurrence,Event& event){
    Exclusive guard;
    if(playing_env!=env||uint32_t(playing_tick)!=tick)return false;
    for(size_t i=0;i<playing.count;++i){
        auto& item=playing.events[i];
        if(has_value(item)&&item.unit==unit_id&&(lane==Stream::formation||item.actor==actor_id)&&
           stream(item.kind)==lane&&item.boundary==boundary&&item.occurrence==occurrence){
            event=item;
            item={};
            return true;
        }
    }
    return false;
}
template<size_t Size> static uint16_t count_call(Calls (&table)[Size],uintptr_t object){
    size_t offset=((object>>4)^(object>>15))%Size;
    for(size_t i=0;i<Size;++i){
        auto& row=table[(offset+i)%Size];
        if(!row.object){row={object,1};return 1;}
        if(row.object==object&&row.count!=65535)return ++row.count;
    }
    return 0;
}
template<size_t Size>
static uint16_t scheduled_call(Calls (&table)[Size],uintptr_t object,uintptr_t env,uint32_t tick,bool playback){
    Exclusive guard;
    if(playback?(playing_env!=env||uint32_t(playing_tick)!=tick):
                (!recording||recording_env!=env||recording_tick!=tick))return 0;
    return count_call(table,object);
}
static uint16_t clock_unit(uintptr_t formation) noexcept {
    if(!callback_tick||!formation)return 0;
    uintptr_t env{};
    uint32_t tick{};
    __try{
        env=field<uintptr_t>(formation,0x14);
        if(!env)return 0;
        tick=field<uint32_t>(env,0x282bc);
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
    if(uint32_t(callback_tick)!=tick)return 0;
    return scheduled_call(unit_calls,formation,env,tick,playing_tick!=0);
}
static bool has_actor(uintptr_t env,uint32_t tick,uint32_t unit_id,uint32_t actor_id){
    Exclusive guard;
    if(playing_env!=env||uint32_t(playing_tick)!=tick)return false;
    for(size_t i=0;i<playing.count;++i){
        const auto& item=playing.events[i];
        const auto lane=stream(item.kind);
        if(item.actor==actor_id&&item.unit==unit_id&&(lane==Stream::motion||lane==Stream::gait))return true;
    }
    return false;
}
static bool actor_in_playback(uintptr_t actor) noexcept {
    if(!playing_tick||!actor)return false;
    __try{
        const auto env=field<uintptr_t>(actor,0x28),formation=field<uintptr_t>(actor,0x214);
        return env&&formation&&has_actor(env,field<uint32_t>(env,0x282bc),field<uint32_t>(formation,4),
                                         field<uint32_t>(actor,0x1c8));
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static uint16_t clock_actor(uintptr_t actor,bool playback) noexcept {
    if(!callback_tick||!actor||(!playback&&actor!=motion_subject185()))return 0;
    uintptr_t env{};
    uint32_t tick{};
    __try{
        env=field<uintptr_t>(actor,0x28);
        if(!env)return 0;
        tick=field<uint32_t>(env,0x282bc);
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
    if(uint32_t(callback_tick)!=tick)return 0;
    return scheduled_call(actor_calls,actor,env,tick,playback);
}
static void record_action(uintptr_t actor,Event event,uintptr_t expected_formation) noexcept {
    if(!installed||!callback_tick||!actor)return;
    __try{
        const auto formation=field<uintptr_t>(actor,0x214),env=field<uintptr_t>(actor,0x28);
        if(!env||!formation||formation!=expected_formation||
           field<unsigned char>(env,0x28254)||field<uintptr_t>(env,0x28248)||
           !infantry(actor,formation,env))return;
        event.tick=field<uint32_t>(env,0x282bc);
        event.unit=field<uint32_t>(formation,4);
        event.actor=field<uint32_t>(actor,0x1c8);
        append(env,field<uintptr_t>(env,0x2825c),event);
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}
static void play_motion(uintptr_t actor) noexcept {
    if(!playing_tick)return;
    __try{
        const auto env=field<uintptr_t>(actor,0x28);
        const auto formation=field<uintptr_t>(actor,0x214);
        if(!env||!formation||!field<unsigned char>(env,0x28254)||field<uintptr_t>(env,0x28248))return;
        const auto tick=field<uint32_t>(env,0x282bc);
        if(tick!=uint32_t(playing_tick))return;
        const uint16_t occurrence=actor_scope.actor==actor?actor_scope.occurrence:uint16_t(0);
        Event event;
        const auto actor_id=field<uint32_t>(actor,0x1c8),unit_id=field<uint32_t>(formation,4);
        if(!take(env,tick,unit_id,actor_id,Stream::motion,Boundary::none,occurrence,event)){
            if(!occurrence||!take(env,tick,unit_id,actor_id,Stream::motion,Boundary::none,0,event))return;
        }
        uintptr_t rider{};
        if(!member185(actor,formation,env,&rider)||actor==rider||field<uintptr_t>(actor,0x18)||
           (rider!=0)!=(event.kind==Kind::mounted_motion185)||
           (rider&&field<uint32_t>(rider,0x1c8)!=event.source)){fail_playback();return;}
        const float dx=event.target_x-field<float>(actor,0x48),dz=event.target_z-field<float>(actor,0x50);
        if(!(dx*dx+dz*dz<=4.f)||(event.target&&motion_proof(actor)!=event.target)){fail_playback();return;}
        apply_native_intent147(actor,event.target_x,event.target_z,event.facing);
        motion_witness={actor,event.proof};
    }__except(EXCEPTION_EXECUTE_HANDLER){fail_playback();}
}

static ReplaySource replay_source(uintptr_t owner) noexcept {
    __try{
        if(!owner)return {};
        const auto count=field<uint32_t>(owner,0x14);
        if(!count||count>tick_limit||field<uint32_t>(owner,0x34)!=count+1)return {};
        const auto ticks=field<uintptr_t>(owner,0x18),digests=field<uintptr_t>(owner,0x38);
        if(!ticks||!digests)return {};
        return {owner,ticks,digests,count,field<uint32_t>(digests,count*sizeof(uint32_t))};
    }__except(EXCEPTION_EXECUTE_HANDLER){return {};}
}
static bool owns_source(ReplaySource source){
    if(!source.owner||capture_failed||captured.empty())return false;
    if(source.owner==recorder)return true;
    for(const auto& copy:copies)if(source==copy)return true;
    return false;
}
// Both supported engines assign the results at 28006c -> 1d1751 -> b8f170
// and destroy the recorder at 280177. A later construction may copy those
// results, or reuse the freed recorder's address for a completely different
// replay. Keep the proof for each complete native copy, never the old lease.
static void transfer_copy(ReplaySource source,uintptr_t target,uintptr_t assigned_from=0){
    if(!target||target==source.owner||target==assigned_from)return;
    const auto destination=replay_source(target);
    Exclusive guard;
    const bool owned=owns_source(source);
    if(recorder&&(target==recorder||assigned_from==recorder))retire_recorder();
    for(auto it=copies.begin();it!=copies.end();++it){
        if(it->owner==target){copies.erase(it);break;}
    }
    if(owned&&destination.owner&&source.count==destination.count&&source.last_digest==destination.last_digest){
        try{copies.push_back(destination);}catch(...){/* The native result is still usable. */}
    }
}
static void* __fastcall assign_hook(void* target,void*,const unsigned char* source){
    const auto from=replay_source(reinterpret_cast<uintptr_t>(source));
    void* result=native_assign(target,source);
    if(result==target)transfer_copy(from,reinterpret_cast<uintptr_t>(target),reinterpret_cast<uintptr_t>(source));
    return result;
}
static void* __fastcall copy_hook(void* target,void*,const unsigned char* source){
    const auto from=replay_source(reinterpret_cast<uintptr_t>(source));
    void* result=native_copy(target,source);
    if(result==target)transfer_copy(from,reinterpret_cast<uintptr_t>(target));
    return result;
}
static bool save_snapshot(uintptr_t source,std::vector<Event>& events){
    const auto info=replay_source(source);
    Exclusive guard;
    if(!owns_source(info))return false;
    // A copy made before the final batch still has a valid, shorter native
    // timeline. Never attach the newer suffix or discard its earlier actions.
    auto end=captured.end();
    while(end!=captured.begin()&&(end-1)->tick>info.count)--end;
    if(end==captured.begin())return false;
    for(auto it=captured.begin();it!=end;++it)
        if(motion_kind(it->kind)&&(!it->target||!it->proof))return false;
    events.assign(captured.begin(),end);
    return true;
}
static bool save_prefix(const unsigned char* source,unsigned char (&copy)[0x3c]) noexcept {
    __try{
        std::memcpy(copy,source,sizeof copy);
        const auto count=read<uint32_t>(copy+0x14);
        return count&&count<=tick_limit&&read<uint32_t>(copy+0x34)==count+1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool build_view(SaveView& view,const unsigned char* copy,const std::vector<Event>& events){
    __try{
        return view.build(read<const Tick* const*>(copy+0x18),read<uint32_t>(copy+0x14),events);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static void* __cdecl save_hook(void* writer,const unsigned char* source){
    unsigned char prefix[0x3c];
    SaveView view;
    std::vector<Event> events;
    bool use_view=false;
    try{
        use_view=save_snapshot(reinterpret_cast<uintptr_t>(source),events)&&
            save_prefix(source,prefix)&&build_view(view,prefix,events);
    }catch(...){}
    if(!use_view)return native_save(writer,source);
    store(prefix+0x18,view.ticks());
    return native_save(writer,prefix);
}

static void create(){
    if(installed)return;
    const unsigned char tick_bytes[]={0xb8,0x1c,0x50,0,0,0xe8,0x76,0x8d,0x1f,1};
    const unsigned char save_bytes[]={0x83,0xec,0x74,0x53,0x55,0x56,0xe8,0xe5,7,0,0};
    const unsigned char copy_bytes[]={0x83,0xec,0x10,0x53,0x56,0x8b,0xf1,0x57,0x6a,0x0c};
    const unsigned char assign_bytes[]={0x83,0xec,0x10,0x53,0x8b,0x5c,0x24,0x18,0x56,0x8b,0xf1};
    auto* tick=reinterpret_cast<void*>(base+tick_rva);
    auto* save=reinterpret_cast<void*>(base+save_rva);
    auto* copy=reinterpret_cast<void*>(base+copy_rva);
    auto* assign=reinterpret_cast<void*>(base+assign_rva);
    if(std::memcmp(tick,tick_bytes,sizeof tick_bytes)||std::memcmp(save,save_bytes,sizeof save_bytes)||
       std::memcmp(copy,copy_bytes,sizeof copy_bytes)||std::memcmp(assign,assign_bytes,sizeof assign_bytes))return;
    struct Hook {void* target;void* detour;void** original;};
    const Hook hooks[]={
        {tick,reinterpret_cast<void*>(&tick_hook),reinterpret_cast<void**>(&native_tick)},
        {save,reinterpret_cast<void*>(&save_hook),reinterpret_cast<void**>(&native_save)},
        {copy,reinterpret_cast<void*>(&copy_hook),reinterpret_cast<void**>(&native_copy)},
        {assign,reinterpret_cast<void*>(&assign_hook),reinterpret_cast<void**>(&native_assign)},
    };
    // Commander is installed first. If its optional initialization failed,
    // preserve the standalone replay path and claim our own tick as before.
    const bool shared=commander76::installed&&commander76::engine==base&&commander76::command_batch;
    const size_t first=shared?1u:0u;
    for(size_t i=first;i<4;++i){
        const auto& hook=hooks[i];
        if(MH_CreateHook(hook.target,hook.detour,hook.original)==MH_OK)continue;
        while(i>first)MH_RemoveHook(hooks[--i].target);
        return;
    }
    if(shared){
        commander76::ReplayBatch181 expected=nullptr;
        if(!commander76::replay_batch181.compare_exchange_strong(expected,observe_tick181)){
            for(size_t i=first;i<4;++i)MH_RemoveHook(hooks[i].target);
            return;
        }
    }
    shared_tick181=shared;
    installed=true;
}

static bool disable(){
    if(!installed)return true;
    bool stopped=true;
    if(shared_tick181){
        commander76::ReplayBatch181 expected=observe_tick181;
        commander76::replay_batch181.compare_exchange_strong(expected,nullptr);
    }
    for(const auto rva:{tick_rva,save_rva,copy_rva,assign_rva}){
        if(shared_tick181&&rva==tick_rva)continue;
        const auto result=MH_DisableHook(reinterpret_cast<void*>(base+rva));
        stopped=(result==MH_OK||result==MH_ERROR_DISABLED)&&stopped;
    }
    if(stopped)installed=shared_tick181=false;
    return stopped;
}
}
static void replay_record_motion147(uintptr_t actor,float x,float z,uint16_t facing){
    replay147::capture_motion(actor,x,z,facing);
}


