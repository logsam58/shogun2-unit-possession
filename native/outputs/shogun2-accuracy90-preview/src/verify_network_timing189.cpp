// Offline delayed input. The producer schedule and geometry are fixtures.
// The lease, pose receiver, step queue, native intent and integrator are real.
#define MOTION181_ENTRY unused_timing_motion189
#include "verify_network_motion181.cpp"

namespace timing189 {
using namespace motion_test181;
using namespace coop181;
enum class Route { Immediate, LastOnly, Timed };
struct Delivery { int at,source;unsigned controls; };
struct Result {
    std::string samples,turns;
    int bearing{},first{-1};
    float x{},z{};
};
static std::string moving(std::string s){
    s.erase(std::remove(s.begin(),s.end(),'.'),s.end());
    return s;
}
static unsigned input(int kind,int tick){
    if(tick<0)return 0;
    const unsigned gallop=tick<16?FORWARD|RUN:0;
    if(kind<=4)return gallop|(tick<kind?RIGHT:0);
    if(kind==5)return gallop|(tick<12?RIGHT:0);
    if(kind==6)return gallop|(tick<1?RIGHT:tick<2?LEFT:0);
    if(kind==7)return gallop|(tick<3?RIGHT:tick<5?LEFT:tick<8?RIGHT:tick<12?LEFT:0);
    if(kind==8)return gallop|(tick<12?(tick%2?LEFT:RIGHT):0);
    if(kind==9)return tick<1?FORWARD:0;
    if(kind==10)return tick<2?FORWARD:0;
    if(kind==11)return tick<3?FORWARD:tick<4?BACKWARD:tick<7?FORWARD:0;
    if(kind==12)return tick<5?gallop:tick<16?BACKWARD:0;
    if(kind==13)return tick<12?RIGHT:0;
    if(kind==14)return tick<1?RIGHT:0;
    return tick<3?RIGHT:tick<4?LEFT:tick<11?RIGHT:0;
}
static void admit(Context& actor,unsigned sent,unsigned bits,unsigned flags,float yaw=0.f){
    auto a=actor.message(Kind::Pose);
    a.tick=sent;a.count=4;a.data[0]=bits;a.data[3]=flags;
    std::memcpy(a.data+1,&yaw,sizeof yaw);
    network181::receive(actor.slot,a);
    require(network181::group.peers[actor.slot].last==a.serial,"Missing pose admission");
}
static void advance(Context& actor){
    actor.select();++actor.tick;
    field<unsigned>(P::ptr(actor.env),0x282bc)=actor.tick;
    field<unsigned>(P::ptr(actor.common),0x50)=actor.tick;
    network181::group.advance(actor.tick,mask,profile_id);
    network181::clear_stale();
}
static void step(Context& actor){
    network181::travel189.advance(network181::active);
    actor.publish();
}
static Result simulate(unsigned seat,bool mount,int phase,int kind,Route route,bool local,bool jitter){
    network181::reset();
    Context actor(mount,seat);
    const auto body=actor.body();
    const bool now=route==Route::Immediate,timed=route==Route::Timed;
    const int latency=now?0:seat?5:10;
    const int offset=int(actor.tick)+25;
    std::vector<Delivery> in;
    int last_at=-50;
    unsigned last=~0u;
    int first_packet=-1;
    for(int i=-12;i<=32;++i){
        const auto bits=input(kind,i-phase);
        if(last==bits&&i-last_at<5&&!(timed&&bits))continue;
        last_at=i;last=bits;
        int at=now?i:(i+12)/3*3-12+latency+1;
        if(jitter&&!now&&i>=0){
            const int changes[]={0,1,-1,0,1,0,-1,0,0,0,0};
            at+=changes[i/3];
        }
        if(bits&&first_packet<0)first_packet=at;
        in.push_back({at,i,bits});
    }
    Result out{};
    for(int i=-24;i<=40;++i){
        advance(actor);
        if(i<-12)admit(actor,actor.tick,0,0);
        for(const auto& m:in)if(m.at==i)admit(actor,offset+m.source,m.controls,timed?TimedTravel:0);
        step(actor);
        state->mode=local?POSSESSED:IDLE;
        state->yaw=local?1.42f:-.14f;
        state->input=local?RIGHT|FORWARD:LEFT;
        possessed=local?P::ptr(actor.person):0;
        InterlockedExchange(&network_actor_lease,local?1:0);
        const auto previous=field<unsigned short>(body,0x64);
        require(network_motion181::prepare(body),"Native movement yielded");
        reinterpret_cast<Motion>(base+0x367600)(reinterpret_cast<void*>(body));
        const auto current=field<unsigned short>(body,0x64);
        field<float>(body,0x1ac)=std::hypot(field<float>(body,0x8c),field<float>(body,0x94));
        const int turn=short(current-previous);
        const auto intent=actor.active.players[seat].controls;
        if((intent&network181::travel_axes189)&&out.first<0)out.first=i;
        out.bearing+=turn;
        out.turns+=turn>0?'R':turn<0?'L':'.';
        out.samples+=intent?char(128+intent):'.';
    }
    out.x=field<float>(body,0x48);out.z=field<float>(body,0x50);
    if(timed)require(out.first==first_packet,"Extra wait after the first ordered input");
    return out;
}
static bool equal_motion(const Result& a,const Result& b){
    return moving(a.samples)==moving(b.samples)&&moving(a.turns)==moving(b.turns)&&a.bearing==b.bearing;
}
static void guards(unsigned seat){
    network181::reset();
    Context actor(false,seat);
    const auto current=[&](){return actor.active.players[seat].controls;};
    advance(actor);
    const auto t=actor.tick-10;
    admit(actor,t,FORWARD,TimedTravel,.2f);
    admit(actor,t,FORWARD|RIGHT,TimedTravel,.4f);
    admit(actor,t,0,TimedTravel);
    admit(actor,t+1,LEFT,TimedTravel,.5f);
    step(actor);
    require(current()==(FORWARD|RIGHT)&&actor.active.players[seat].yaw==.4f,"Same-tick tap lost");
    step(actor);
    require(current()==(FORWARD|RIGHT),"Repeated simulation tick consumed two steps");
    advance(actor);admit(actor,t+1,RIGHT,TimedTravel,.6f);step(actor);
    require(current()==RIGHT&&actor.active.players[seat].yaw==.6f,"Late correction of pending step");
    advance(actor);admit(actor,t+1,LEFT,TimedTravel);step(actor);
    require(!current(),"Duplicate step moved twice");
    advance(actor);admit(actor,t+2,FORWARD|RUN,TimedTravel);
    admit(actor,t+3,RIGHT|RUN,TimedTravel);admit(actor,t+4,0,0);step(actor);
    require(!current(),"Blocked input left residual travel");
    advance(actor);step(actor);
    require(!current(),"Blocked input leaked into the next tick");
    advance(actor);
    admit(actor,t+5,FORWARD|RUN,TimedTravel);
    admit(actor,t+6,LEFT|RUN,TimedTravel|Aim|AimWalk,.7f);
    admit(actor,t+7,RIGHT|RUN,TimedTravel|Aim|AimWalk,.9f);step(actor);
    require(current()==LEFT&&actor.active.players[seat].flags==(Aim|AimWalk),"Aim did not replace sprint");
    require(actor.active.players[seat].yaw==.9f,"An older step displaced the sight");
    advance(actor);step(actor);
    require(current()==RIGHT&&actor.active.players[seat].yaw==.9f,"Aimed strafe lost");
    advance(actor);admit(actor,t+8,LEFT,TimedTravel);admit(actor,t+9,FORWARD|RUN,HeldCharge);step(actor);
    require(current()==(FORWARD|RUN)&&actor.active.players[seat].flags==HeldCharge,"Charge lost to movement queue");
    advance(actor);
    admit(actor,t+10,LEFT,TimedTravel);admit(actor,t+11,RIGHT,TimedTravel);
    auto release=actor.message(Kind::Release);
    network181::receive(seat,release);step(actor);
    require(!current()&&!actor.active.players[seat].person&&!network181::travel189.by_seat[seat].enabled,
            "Release left a live queue");
    network181::Travel189 bounded{};
    Actor row{};
    for(unsigned i=0;i<10;++i){
        row.controls=i<4?LEFT:RIGHT;bounded.offer(i,row);
    }
    bounded.advance(row,20);
    require(row.controls==RIGHT&&bounded.count==5,"Unbounded or stale backlog");
    bounded.advance(row,50);
    require(!row.controls&&!bounded.count,"Expired source ticks were replayed");
}
static void compare_timing(){
    unsigned cases{},baseline[2]{},horses[2]{};
    for(unsigned slot:{0u,1u}){
        guards(slot);
        for(bool mounted:{false,true})for(int phase=0;phase<3;++phase)for(int kind=1;kind<=15;++kind){
            const auto direct=simulate(slot,mounted,phase,kind,Route::Immediate,true,false);
            for(bool jitter:{false,true}){
                const auto old=simulate(slot,mounted,phase,kind,Route::LastOnly,true,jitter);
                const auto a=simulate(slot,mounted,phase,kind,Route::Timed,true,jitter);
                const auto b=simulate(slot,mounted,phase,kind,Route::Timed,false,jitter);
                ++cases;
                if(equal_motion(direct,old)){++baseline[jitter];if(mounted)++horses[jitter];}
                if(!equal_motion(a,direct)){
                    std::cerr<<"slot="<<slot<<" mount="<<mounted<<" phase="<<phase
                             <<" input="<<kind<<" jitter="<<jitter<<" bearing="<<direct.bearing<<"/"<<a.bearing<<"\n";
                    for(const auto* trace:{&direct,&a}){
                        for(unsigned char key:trace->samples)if(key!='.')std::cerr<<int(key)-128<<' ';
                        std::cerr<<" | "<<trace->turns<<std::endl;
                    }
                }
                require(equal_motion(a,direct),"Changed movement duration, direction or horse steering");
                require(a.samples==b.samples&&a.turns==b.turns&&a.bearing==b.bearing&&a.x==b.x&&a.z==b.z,
                        "Different local controls or camera changed peer simulation");
            }
        }
    }
    require(cases==360&&baseline[0]<180&&baseline[1]<180,"Expected old failure was not reproduced");
    std::cout<<cases<<" exact timed sequences incl. 180 mounted, native 3936f0 and 367600, two seats, "
             <<"independent views, 5/10 tick delay and 3-tick batches with and without jitter. "
             <<"Last-only exact: "<<baseline[0]<<"/180 steady ("<<horses[0]<<"/90 mounted), "
             <<baseline[1]<<"/180 jitter ("<<horses[1]<<"/90 mounted). ";
}
} // namespace timing189

int main(int argc,char** argv){
    SetUnhandledExceptionFilter(&fault100);
    try{
        const std::string profile=argc==2?argv[1]:"stock";
        require(profile=="stock"||profile=="reviewed","Supply stock or reviewed");
        NativeFixture100 fixture(profile=="stock"?EXPECTED_HASH:engine170::bugfix_sha,true);
        require(network_motion181::step_seconds190()==.1f && field<float>(base,0x15de874)==-.1f,
                "Mapped engine duration before provider overrides");
        motion_test181::fixtures(fixture);
        for(float seconds:{.05f,.1f}){
            field<float>(base,0x15b2448)=seconds;
            field<float>(base,0x15b2454)=1.f/seconds;
            field<float>(base,0x15de874)=-seconds;
            std::cout<<seconds<<" s steps: ";
            timing189::compare_timing();
        }
        for(unsigned seat:{0u,1u})for(bool riding:{false,true})
            motion_test181::motion_phases191(seat,riding,profile=="reviewed");
        std::cout<<"191: 4 paired runs, 512 contributions per client, 256 full steps, 288 BCQ poses.\n";
        network181::reset();
        field<uintptr_t>(NativeFixture100::ptr(fixture.root),0x110)=NativeFixture100::ptr(fixture.env);
        InterlockedExchange(&network_actor_lease,0);
        std::cout<<"PASS "<<profile<<" timing, taps, duplicate, block, aim, charge, release and expiry.\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
