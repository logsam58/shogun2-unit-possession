// Run production save, tick and camera code without a game process.
#include "adapter.cpp"
#include <cstdio>
#include <fstream>
#include <stdexcept>

namespace test185 {
using namespace exactreplay147;
using replay185::eye_event185;
using replay185::eye_pose185;
using replay185::EyePose185;
static unsigned assertions{};
static void check(bool ok,const char* why){++assertions;if(!ok)throw std::runtime_error(why);}
static std::vector<unsigned char> image(0x18da000),environment_data(0x28350),owner_data(0x60),clone_data(0x60),batch(0x28028);
static uint32_t registry[7]{1};
static std::vector<Event> recovered;
static const Tick* const* originals;
static void* __cdecl write_stub(void* writer,const unsigned char* source){
    auto ticks=read<const Tick* const*>(source+0x18);
    check(ticks!=originals,"Missed a recorded view");
    for(uint32_t index=0;index<read<uint32_t>(source+0x14);++index){
        for(unsigned b=0;b<ticks[index]->count;++b){
            const auto& item=ticks[index]->blocks[b];
            check(visit(item.bytes,item.length,index+1,[](Event e){recovered.push_back(e);return true;}),"Bad saved event");
        }
    }
    return writer;
}
static void input(uintptr_t env,unsigned tick,const std::vector<Event>& events){
    std::fill(batch.begin(),batch.end(),0);
    auto* bytes=batch.data();
    store<uint32_t>(bytes+0x28024,1);
    unsigned length=0;
    for(const auto& e:events)if(e.tick==tick){
        unsigned char buf[frame_size];
        check(encode(buf,e),"Encoding");
        std::memcpy(bytes+4+length,buf,frame_size);
        length+=frame_size;
    }
    store<uint32_t>(bytes+4+0x5000,length);
    field<unsigned char>(env,0x28254)=1;
    field<uint32_t>(env,0x282bc)=tick-1;
    replay147::start_tick(env,bytes);
    ++field<uint32_t>(env,0x282bc);
}
static void roundtrip(){
    const auto env=uintptr_t(environment_data.data()),owner=uintptr_t(owner_data.data()),copy=uintptr_t(clone_data.data());
    base=uintptr_t(image.data());
    field<uintptr_t>(base,0x18d9000)=uintptr_t(registry);
    field<unsigned>(base,0x18d9004)=1;
    const unsigned char vanilla[7]={7,0,1,2,3,4,0};
    const Block b{7,7,vanilla};
    const Tick one{100,1,1,&b},two{100,0,0,nullptr},three{100,0,0,nullptr};
    const Tick* ticks[]{&one,&two,&three};originals=ticks;
    uint32_t digest[]{12,13,14,15};
    replay147::installed=true;
    field<uintptr_t>(env,0x2825c)=owner;
    field<const Tick* const*>(owner,0x18)=ticks;
    field<const uint32_t*>(owner,0x38)=digest;
    for(unsigned i=0;i<3;++i){
        replay147::start_tick(env,batch.data());
        ++field<unsigned>(env,0x282bc);++field<unsigned>(owner,0x14);
        field<unsigned>(owner,0x34)=i+2;
        check(replay185::capturing(env),"No recorder");
        if(i<2){
            for(unsigned f=0;f<20;++f){
                float eye[]{float(f),1.64f,0},dir[]{.3f,-.4f,.2f};
                // Reject both kinds of naval input before recording the land frame.
                const auto count=replay147::captured.size();
                replay185::observe_eye(env,7,5,eye,dir,true,false);
                replay185::observe_eye(env,7,5,eye,dir,true,true);
                check(replay147::captured.size()==count,"Unexpected naval frame in land replay");
                replay185::observe_eye(env,i,5,eye,dir,false,false);
            }
        }
        if(i==0){
            Event shot{};shot.kind=Kind::land_pose185;shot.unit=5;
            check(replay185::record(env,shot),"Serial 0");
            shot.actor=12;check(replay185::record(env,shot),"Serial 12");
        }
    }
    check(replay147::captured.size()==4,"More than one eye frame per simulation step");
    clone_data=owner_data;
    replay147::transfer_copy(replay147::replay_source(owner),uintptr_t(clone_data.data()));
    replay147::native_save=write_stub;
    replay147::save_hook(nullptr,clone_data.data());
    check(recovered.size()==4&&one.count==1&&b.length==7&&one.blocks==&b&&two.count==0&&digest[3]==15,"Original queues changed");
    check(recovered[0].target_x==19.f,"Recorded an earlier camera rather than the final eye");
    input(env,1,recovered);
    check(replay185::watching(env)&&!replay185::capturing(env)&&replay147::captured.empty(),"Replay still recording");
    check(replay147::views.current.kind==Kind::land_eye185&&replay147::views.current.actor==0,"Land track");
    Event found{};
    check(replay185::pending(Kind::land_pose185),"Missing action mask");
    check(!replay185::take(env,5,4,Kind::land_pose185,found),"Foreign actor");
    check(!replay185::take(env,4,0,Kind::land_pose185,found),"Foreign unit");
    check(replay185::peek(env,5,12,Kind::land_pose185,found)&&found.actor==12,"Out of order peek");
    check(replay185::take(env,5,12,Kind::land_pose185,found)&&found.actor==12,"Actor 12");
    check(replay185::take(env,5,0,Kind::land_pose185,found)&&found.actor==0,"Actor 0");
    check(!replay185::pending(Kind::land_pose185),"Duplicate action");
    input(env,2,recovered);
    check(!replay147::playback_failed&&replay147::views.current.kind==Kind::land_eye185&&replay147::views.current.actor==1&&
          replay147::views.current.target_x==19.f,"Second soldier lost its final land camera");
    check(!replay147::playing_tick,"View-only tick acquired simulation");
    input(env,3,recovered);
    check(!replay147::views.current.tick,"Old view persisted after exit");
    const auto epoch=replay185::epoch();
    input(env,1,recovered);
    check(epoch!=replay185::epoch()&&!replay147::views.previous.tick,"Restart used prior state");
    input(env,2,recovered);
    check(replay147::playback_failed&&replay147::views.current.kind==Kind::land_eye185&&replay147::views.current.actor==1,"Unconsumed actions must fail closed without losing camera");
    field<uintptr_t>(env,0x28248)=1;
    replay147::start_tick(env,batch.data());
    check(!replay185::watching(env)&&!replay147::playing_tick&&!replay147::recorder&&!replay147::views.current.tick,"Network inherited spectator state");
    field<uintptr_t>(env,0x28248)=0;
    registry[0]=key;
    input(env,1,recovered);
    check(replay147::playback_failed&&!replay147::views.current.tick,"Reserved key conflict");
    registry[0]=1;
    input(env,1,{});
    check(!replay147::playback_failed&&!replay147::views.current.tick,"Vanilla replay compatibility");
    Event wall{1,0,5,0,0,0,Kind::insert_member,Boundary::before_unit,0x1000001,0,1,1};
    SaveView view;
    check(view.build(ticks,3,{wall}),"Wall reentry rejected");
    wall.facing=2;check(!view.build(ticks,3,{wall}),"Bad wall flag");
    std::vector<Event> burst(event_limit_per_tick+1,recovered[1]);
    check(!view.build(ticks,3,burst),"Writer exceeded reader capacity");
    burst.pop_back();check(view.build(ticks,3,burst),"Reader capacity too small");
    unsigned char sample[frame_size];Event event;
    check(encode(sample,recovered[0]),"Encode camera");
    sample[7]=legacy_version;check(!decode(sample,frame_size,1,event),"v2 did not have cameras");
    sample[7]=wire_version;store<uint32_t>(sample+32,0x7fc00000u);
    check(!decode(sample,frame_size,1,event),"NaN eye height");
    check(!decode(sample,frame_size-1,1,event),"Truncated sample");
    check(!visit(sample,frame_size,1,[](Event){return true;}),"Corrupt private sample accepted");
}

static void legacy_rules(){
    auto v2=[](Event e){
        unsigned char frame[frame_size];Event out;
        check(encode(frame,e),"Bad v3 fixture");
        frame[7]=legacy_version;
        return decode(frame,sizeof frame,e.tick,out);
    };
    Event insert{1,8,5,0,0,1,Kind::insert_member,Boundary::before_unit,1,0,1,1};
    check(v2(insert),"Valid v2 squad insert");
    insert.facing=0;check(!v2(insert),"v2 cannot request a wall slot");
    insert.facing=1;insert.actor=0;check(!v2(insert),"v2 cannot address serial zero");
    Event gait{1,8,5,0,0,0,Kind::gait_cancel_idle,Boundary::none,110,0,0,1};
    check(v2(gait),"Valid v2 gait cancel");
    gait.facing=1;check(!v2(gait),"v2 cannot use the new gait cancel form");
    gait.facing=2;gait.source=8;gait.proof=4;
    check(!v2(gait),"v2 cannot request a lower pose");
    gait.kind=Kind::gait_mode;gait.facing=1;gait.proof=0;
    check(!v2(gait),"v2 cannot skip a mode transition");
}
static void* __fastcall native_duplicate(void* to,void*,const unsigned char* from){
    // Separate result identity with borrowed, immutable fixture arrays.
    if(to!=from)std::memcpy(to,from,0x3c);
    return to;
}
static unsigned drains{};
static void __fastcall native_drain(uintptr_t env,void*,uintptr_t packets,uintptr_t expected){
    check(packets==uintptr_t(batch.data())&&expected==drains+1,"Changed or double-dispatched command batch");
    ++drains;
    // Stock 30347a/3034ad increments before 303581 processes commands.
    auto tick=++field<unsigned>(env,0x282bc);
    check(tick==expected&&unsigned(replay147::callback_tick)==tick,"Incorrect observed tick");
    Event row{};
    if(field<unsigned char>(env,0x28254)){
        check(replay185::take(env,5,0,Kind::land_pose185,row)&&row.target==tick,"Off-by-one replay command");
    }else{
        const auto owner=field<uintptr_t>(env,0x2825c);
        field<unsigned>(owner,0x14)=tick;
        row.kind=Kind::land_pose185;row.unit=5;row.target=tick;
        check(replay185::record(env,row),"Off-by-one live command");
        // 2484da supplies digest[0] and 302f07 appends post-tick digests.
        ++field<unsigned>(owner,0x34);
    }
}
static void lifecycle(bool shared){
    const auto env=uintptr_t(environment_data.data()),owner=uintptr_t(owner_data.data());
    const unsigned char vanilla[7]={7,0,1,2,3,4,0};
    const Block b{7,7,vanilla};const Tick step{100,1,1,&b};
    const Tick* ticks[]{&step,&step,&step};originals=ticks;
    uint32_t digest[]{15,16,17,18};
    std::fill(owner_data.begin(),owner_data.end(),0);
    field<unsigned char>(env,0x28254)=0;
    field<uintptr_t>(env,0x28248)=0;field<unsigned>(env,0x282bc)=0;
    field<uintptr_t>(env,0x2825c)=owner;
    field<const Tick* const*>(owner,0x18)=ticks;
    field<const uint32_t*>(owner,0x38)=digest;field<unsigned>(owner,0x34)=1;
    replay147::native_assign=replay147::native_copy=reinterpret_cast<replay147::NativeCopy>(&native_duplicate);
    replay147::native_tick=reinterpret_cast<replay147::NativeTick>(&native_drain);
    commander76::command_batch=reinterpret_cast<commander76::CommandBatch>(&native_drain);
    commander76::replay_batch181.store(shared?replay147::observe_tick181:nullptr);
    auto drain=[=](unsigned tick){
        if(shared)commander76::native_command_batch(env,nullptr,uintptr_t(batch.data()),tick);
        else replay147::tick_hook(reinterpret_cast<void*>(env),nullptr,batch.data(),reinterpret_cast<void*>(tick));
    };
    unsigned char earlier[0x60]{},foreign[0x60]{},later[12][0x60]{};
    std::fill(batch.begin(),batch.end(),0);drains=0;
    drain(1);
    replay147::copy_hook(earlier,nullptr,owner_data.data());
    field<unsigned>(owner,0x14)=2; // Native provider has already queued this tick.
    drain(2);drain(3);
    std::vector<Event> saved;
    check(drains==3&&replay147::captured.size()==3,"Lost first or last live command");
    check(replay147::save_snapshot(uintptr_t(earlier),saved)&&saved.size()==1&&saved[0].tick==1,
          "Shorter native copy lost its completed prefix");
    replay147::assign_hook(clone_data.data(),nullptr,owner_data.data());
    check(!replay147::recorder&&!replay147::callback_tick&&!replay147::recording&&
          !replay147::save_snapshot(owner,saved),"Released recorder remained authoritative");
    for(auto& row:later)replay147::copy_hook(row,nullptr,clone_data.data());
    replay147::assign_hook(clone_data.data(),nullptr,clone_data.data());
    for(auto& row:later)
        check(replay147::save_snapshot(uintptr_t(row),saved)&&saved.size()==3,"A repeated results copy was lost");
    native_duplicate(foreign,nullptr,owner_data.data());
    replay147::copy_hook(later[0],nullptr,foreign);
    check(!replay147::save_snapshot(uintptr_t(later[0]),saved),"Reused destination inherited another replay");
    replay147::copy_hook(owner_data.data(),nullptr,foreign);
    check(!replay147::save_snapshot(owner,saved),"Reused recorder address inherited a replay");
    ++digest[3];
    check(!replay147::save_snapshot(uintptr_t(later[1]),saved),"Changed native digest accepted");
    --digest[3];
    for(unsigned i=0;i<2;++i){
        recovered.clear();
        replay147::save_hook(nullptr,clone_data.data());
        check(recovered.size()==3&&recovered.front().tick==1&&recovered.back().tick==3&&
              step.blocks==&b&&b.length==7&&b.bytes==vanilla&&digest[3]==18,"Repeated save changed the source");
    }
    if(shared){
        field<uintptr_t>(env,0x28248)=1;
        replay147::observe_tick181(env,batch.data());
        check(replay147::captured.empty()&&replay147::copies.empty()&&!replay147::callback_tick&&
              !replay147::save_snapshot(uintptr_t(later[1]),saved),"Network inherited a finalized result");
        field<uintptr_t>(env,0x28248)=0;
    }
    field<unsigned char>(env,0x28254)=1;field<unsigned>(env,0x282bc)=0;
    drains=0;
    for(const auto& e:recovered){
        unsigned char frame[frame_size];
        check(encode(frame,e),"Replay fixture encode");
        store<uint32_t>(batch.data()+0x28024,1);
        std::memcpy(batch.data()+4,frame,frame_size);
        store<uint32_t>(batch.data()+4+0x5000,frame_size);
        drain(e.tick);
    }
    check(drains==3&&!replay147::playback_failed&&replay147::captured.empty()&&replay147::copies.empty()&&
          !replay185::pending(Kind::land_pose185),"Replay handoff or final command failed");
    commander76::replay_batch181.store(nullptr);
    commander76::command_batch=nullptr;
}
static void eye(){
    const float pos[]{0,1.63f,3},next[]{1,1.65f,4},dir[]{.01f,0,-1},turned[]{-.01f,0,-1},bad[]{0,0,0};
    Event a,b;EyePose185 pose;
    check(!eye_event185(a,0,1,pos,bad,false,false),"Zero look");
    check(!eye_event185(a,0,1,pos,dir,false,true),"Land station");
    check(eye_event185(a,0,1,pos,dir,false,false)&&eye_event185(b,0,1,next,turned,false,false),"Eye samples");
    a.tick=12;b.tick=13;
    for(unsigned i=0;i<=120;++i){
        float alpha=float(i)/120;
        check(eye_pose185(a,b,alpha,pose),"Missing interpolation");
        check(std::fabs(pose.eye[0]-alpha)<.00001f&&pose.target[2]<pose.eye[2]-2.99f,"Yaw must cross the short arc");
    }
    b.actor=1;check(eye_pose185(a,b,.1f,pose)&&pose.eye[0]==next[0],"Switch blended across soldiers");
    b.actor=0;b.tick=15;check(eye_pose185(a,b,.2f,pose)&&pose.eye[0]==next[0],"Gap interpolated");
    b.tick=13;b.target_x=51;check(eye_pose185(a,b,.2f,pose)&&pose.eye[0]==51,"Jump interpolated");
    b.target_x=1;b.kind=Kind::sea_eye185;b.facing=1;check(eye_pose185(a,b,.2f,pose)&&pose.eye[0]==next[0],"Gun sight blended");
    replay185::ViewPress185 y;
    check(!y.sample(1,1,1,true,true)&&!y.sample(1,1,2,true,true),"Held Y on entry");
    check(!y.sample(1,1,3,false,true)&&y.sample(1,1,4,true,true),"Y edge");
    check(!y.sample(1,1,4,true,true)&&!y.sample(1,1,5,true,true),"Repeat Y");
    check(!y.sample(1,1,6,false,false)&&!y.sample(1,1,7,true,true),"Modal carry");
    check(!y.sample(1,2,1,true,true)&&!y.sample(2,2,2,true,true),"Reconnect or next replay");
}
static void legacy_file(const char* path){
    std::ifstream input(path,std::ios::binary);
    check(input.good(),"Legacy fixture");
    unsigned total=0,actors=0,seen[32]{};
    for(;;){
        unsigned tick=0;
        input.read((char*)&tick,4);
        if(input.eof()&&!input.gcount())break;
        unsigned char bytes[frame_size]{};
        input.read((char*)bytes,sizeof bytes);
        Event e{};
        check(input.good()&&decode(bytes,sizeof bytes,tick,e)&&bytes[7]==2,"v2 native frame");
        bool known=false;for(unsigned i=0;i<actors;++i)known|=seen[i]==e.actor;
        if(!known&&actors<32)seen[actors++]=e.actor;
        ++total;
    }
    std::printf("Verified %u v2 frames across %u actors\n",total,actors);
    check(total>0,"Empty fixture");
}
}
int main(int argc,char** argv){
    try{
        test185::roundtrip();test185::eye();test185::legacy_rules();
        test185::lifecycle(false);test185::lifecycle(true);
        if(argc==2)test185::legacy_file(argv[1]);
        std::printf("PASS replay carrier and eye, %u checks\n",test185::assertions);
        return 0;
    }catch(const std::exception& e){std::fprintf(stderr,"FAIL replay %s\n",e.what());return 1;}
}
