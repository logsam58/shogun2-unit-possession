// Exercise possession input through the stock run predicate, player intent,
// integrator and completed gait-speed calculation. Only world services that
// need an entire map are supplied by the test.
#define S2_PERSONAL_PACE185
#define main prior_command_test185
#include "verify_native_commands100.cpp"
#undef main
extern "C" unsigned long _tls_index;
namespace pace_test185 {
using P=NativeFixture100;
using Bytes=std::vector<unsigned char>;
#ifdef S2_READY_ENTRY188
constexpr float dt=.1f; // Use the stock cadence for the combat-ready regression.
#else
constexpr float dt=.05f;
#endif
static float fatigue[8]{},slope{};
static unsigned contacts{};
static float __fastcall scale(void*,void*){return 1.f;}
static uintptr_t __fastcall fatigue_row(void*,void*){return uintptr_t(fatigue);}
static float __fastcall height(void*,void*,const float* xz){return slope*xz[1];}
static float __fastcall probe(void*,void*,const float* xz,void*){return slope*xz[1];}
static void __fastcall empty(void*,void*){}
static void __fastcall no_contacts(void*,void*,void*,void*,unsigned){++contacts;}
static bool __fastcall no_collision(void*,void*,void*,void*){return false;}
static void __fastcall ground_only(void*,void*,void*){}
static bool __fastcall no_ability(void*,void*,unsigned){return false;}
static bool __fastcall foot(void*,void*){return true;}
static unsigned checks{};
static void check(bool b,const char* text){++checks;require(b,text);}
struct World {
    P f;
    Bytes terrain=Bytes(0x90),surface=Bytes(0x48),kind=Bytes(0x100),squad=Bytes(0x2800),other_unit=Bytes(0x1800);
    uintptr_t table[12]{},main_squad=P::ptr(squad),members[5]{},roster[5]{};
    unsigned cells[4]{};
    Bytes runners[4];
    World(){
        DWORD old{},ignored{};
        check(VirtualProtect(f.image,0x1580000,PAGE_EXECUTE_READWRITE,&old)!=0,"Private fixture image");
        f.jump(0x15c530,reinterpret_cast<void*>(&no_ability));
        f.jump(0x3d1b90,reinterpret_cast<void*>(&fatigue_row));
        f.jump(0x1804a0,reinterpret_cast<void*>(&foot));
        f.jump(0x17c0a0,reinterpret_cast<void*>(&probe));
        f.jump(0x3d4d00,reinterpret_cast<void*>(&height));
        for(const auto rva:{0x39f720u,0x39f3b0u,0x365dd0u,0x365a50u})f.jump(rva,reinterpret_cast<void*>(&empty));
        f.jump(0x384570,reinterpret_cast<void*>(&no_contacts));
        f.jump(0x39a9a0,reinterpret_cast<void*>(&no_collision));
        f.jump(0x3afb50,reinterpret_cast<void*>(&ground_only));
        check(VirtualProtect(f.image,0x1580000,old,&ignored)!=0,"Fixture protection");
        FlushInstructionCache(GetCurrentProcess(),f.image,0x1580000);
        field<unsigned long>(base,0x1cb06d0)=_tls_index;
        for(unsigned i=0;i<4;++i)field<int>(base,0x1a1ff54+i*16)=INT_MIN;
        field<float>(base,0x15b2448)=dt;
        field<float>(base,0x15b2454)=1.f/dt;
        field<float>(base,0x15de874)=-dt;
        field<uintptr_t>(base+0x15dfec8,0x88)=uintptr_t(&scale);
        const auto config=P::ptr(f.config),common=P::ptr(f.common);
        field<float>(config,0x1c)=1.5f;field<float>(config,0x20)=4.f;field<float>(config,0x6c)=2.f;
        field<uintptr_t>(common,0xa4)=P::ptr(terrain);
        field<uintptr_t>(P::ptr(terrain),0)=uintptr_t(cells);
        field<unsigned>(P::ptr(terrain),8)=1;
        field<unsigned>(P::ptr(terrain),0x14)=1;
        field<float>(P::ptr(terrain),0x24)=.001f;
        field<uintptr_t>(P::ptr(terrain),0x44)=uintptr_t(table);
        table[0]=P::ptr(surface);
        field<float>(P::ptr(surface),0x14)=1;
        for(unsigned offset:{0x6cu,0x70u})field<float>(common,offset)=-1000;
        for(unsigned offset:{0x74u,0x78u})field<float>(common,offset)=1000;
        field<float>(possessed,0x58)=.5f;
        field<float>(possessed,0x110)=1.5f;
        field<float>(possessed,0x160)=6;
        field<float>(possessed,0x104)=8;
        field<uintptr_t>(unit,0x2c)=P::ptr(kind);
        field<uintptr_t>(unit,0x14)=environment;
        field<float>(unit,0x22c)=1.f;
        field<unsigned>(unit,0x2e4)=5;
        field<unsigned>(unit,0x2bc)=5;
        field<uintptr_t>(unit,0x2c0)=uintptr_t(roster);
        roster[0]=possessed;
        for(unsigned i=0;i<4;++i){
            runners[i]=f.peer;
            const auto peer=members[i]=roster[i+1]=P::ptr(runners[i]);
            field<unsigned>(peer,0x1c8)=90+i;
            field<uintptr_t>(peer,0x3b4)=main_squad;
            field<unsigned>(peer,0x244)=1;
            field<float>(peer,0x48)=float(i)+.9f;
            field<float>(peer,0x94)=4.f;
        }
        field<unsigned>(unit,0xb70)=1;
        field<uintptr_t>(unit,0xb74)=uintptr_t(&main_squad);
        field<uintptr_t>(unit,0xb9c)=main_squad;
        field<uintptr_t>(main_squad,0)=base+0x15bb21c;
        field<uintptr_t>(main_squad,4)=environment;
        field<uintptr_t>(main_squad,0x510)=unit;
        field<uintptr_t>(main_squad,0x1c)=uintptr_t(members);
        field<float>(main_squad,0x670)=10;
        field<float>(unit,0xbb0)=1;
        field<float>(main_squad,0x2774)=1;
        fatigue[4]=1.f;
        state->yaw=0;
        state->input=FORWARD|RUN;
        join(true);
    }
    void join(bool in){
        members[4]=in?possessed:0;
        field<unsigned>(main_squad,0x18)=in?5:4;
        field<uintptr_t>(possessed,0x3b4)=in?main_squad:0;
    }
    float step(float push=0,float spread=0){
        const auto actor=possessed;
        state->heartbeat=GetTickCount64();
        field<float>(actor,0x74)=push;
        field<float>(actor,0x7c)=spread;
        ++field<unsigned>(environment,0x282bc);
        ++field<unsigned>(P::ptr(f.common),0x50);
        const float z=field<float>(actor,0x50);
        if(!prepare(actor)){
            std::cerr<<"prepare failed "<<state->error<<' '<<state->mode<<' '<<follow_failure93<<' '<<state->frame<<'\n';
            throw std::runtime_error("Missed personal motion");
        }
        check(field<unsigned char>(actor,0x198)==1,"Missing original intent");
        reinterpret_cast<Motion>(base+0x366a10)(reinterpret_cast<void*>(actor));
        finish(actor);
        check(field<unsigned char>(actor,0x198)==0,"Unconsumed intent");
        return field<float>(actor,0x50)-z;
    }
    void check_distance(float expected,const char* why,float push=0.f){
        // Start each comparison at the same coordinates with enough room to
        // reach the target. Count measured displacement over a full second.
        field<float>(possessed,0x50)=10;
        field<float>(possessed,0x4c)=10*slope;
        for(int i=0;i<30;++i)step(push);
        float m=0;
        for(int i=0;i<20;++i)m+=step(push);
        if(std::fabs(m-expected)>.002f||std::fabs(field<float>(possessed,0x1ac)-expected)>.002f){
            std::cerr<<why<<" measured "<<m<<", expected "<<expected<<", requested "<<state->requested_speed
                     <<", gait driver "<<field<float>(possessed,0x1ac)<<'\n';
            throw std::runtime_error(why);
        }
        check(std::fabs(state->effective_speed+push-expected)<.002f,"Intent and ground travel disagree");
    }
    void test(){
        const auto can_run=reinterpret_cast<UnitRunAllowed>(base+0x15cb80);
        check(can_run(reinterpret_cast<void*>(unit)),"Native run permission");
        unsigned variants{};
        for(const bool joined:{false,true}){
            join(joined);
            for(float align:{1.f,.6f,1.4f})for(float order:{1.f,.65f,1.2f})for(int follow:{0,1}){
                field<float>(main_squad,0x2774)=align;field<float>(unit,0xbb0)=order;
                state->follow=follow;
                for(const auto gait:{0u,unsigned(RUN)}){
                    state->input=FORWARD|gait;
                    for(float nearby:{0.f,4.f,-4.f}){
                        for(unsigned i=0;i<4;++i)field<float>(members[i],0x94)=nearby;
                        check_distance(gait?4.f:1.5f,"Formation altered personal movement");
                        check(field<float>(main_squad,0x2774)==align&&field<float>(unit,0xbb0)==order&&
                              field<float>(members[0],0x94)==nearby,"Player altered orders or another runner");
                        ++variants;
                    }
                }
            }
        }
        std::cout<<"PASS "<<variants<<" walk/run distances with original run permission, "
                 <<"intent, integrator and gait speed, joined and detached, Follow Me off/on\n";
        // Use a different leader rig and change its pace with Shift still held.
        Bytes other=f.config;
        field<float>(P::ptr(other),0x1c)=.9f;field<float>(P::ptr(other),0x20)=2.f;
        field<uintptr_t>(members[0],0x20c)=P::ptr(other);
        state->input=FORWARD|RUN;
        for(int i=0;i<12;++i){
            const bool active=i%2!=0;
            join(active);state->follow=active;
            field<float>(unit,0xbb0)=active?.65f:1.2f;
            field<float>(main_squad,0x2774)=active?.6f:1.4f;
            check(std::fabs(step()-.2f)<.0001f,"Follow Me changed an ongoing sprint");
        }
        field<uintptr_t>(members[0],0x20c)=P::ptr(f.config);
        // The world solver adds each contact to travel exactly once. Keep
        // pressure on for longer than acceleration, then release it.
        for(int follow:{0,1}){
            state->follow=follow;
            for(float force:{-.15f,-.32f,-.5f,-1.f,0.f}){
                check_distance(4.f+force,"Crowd pressure accumulated across ticks",force);
                check(std::fabs(step()-.2f)<.0001f,"Residual contact after clearing formation");
            }
        }
        // A fresh collision, lease change or a reversal cannot recover a
        // sprint from a prior sample. Neither can a gap in player control.
        for(int guard=0;guard<5;++guard){
            check_distance(4.f,"Ready to test interrupted sprint");
            step(-1.f);
            const auto generation=possession_lease.generation;
            if(guard==0){
                field<float>(possessed,0x94)=0;
                field<float>(possessed,0x1ac)=0;
            }
            if(guard==1)++personal_step185.generation;
            if(guard==2)++field<unsigned>(P::ptr(f.common),0x50);
            if(guard==3)state->input=BACKWARD|RUN;
            if(guard==4)state->input=FORWARD;
            step();
            const float prior=guard==0||guard==3?0.f:3.f;
            check(std::fabs(state->previous_motion_speed-prior)<.002f&&possession_lease.generation==generation,
                  "Stale acceleration carried through a discontinuity");
            state->input=FORWARD|RUN;
        }
        field<unsigned char>(unit,0x17d)=1;
        check(!can_run(reinterpret_cast<void*>(unit)),"Native running restriction ignored");
        check_distance(1.5f,"Native walk restriction bypassed");
        field<unsigned char>(unit,0x17d)=0;
        state->aiming=1;check_distance(1.5f,"Aiming allowed sprint");state->aiming=0;
        state->weapon_phase=1;check_distance(1.5f,"Weapon action allowed sprint");state->weapon_phase=0;
        fatigue[4]=.8f;check_distance(3.2f,"Fatigue lost");fatigue[4]=1.f;
        field<float>(P::ptr(surface),0x14)=.7f;check_distance(2.8f,"Surface modifier lost");
        field<float>(P::ptr(surface),0x14)=1.f;
        field<float>(unit,0x22c)=.8f;check_distance(3.2f,"Unit-wide effects lost");
        field<float>(unit,0x22c)=1.f;
        slope=.1f;check_distance(4.f*native_grade_factor(slope,3.f,1.5f),"Slope lost");slope=0;
        check_distance(4.f,"Sprint after restrictions");
        state->input=0;
        for(int i=0;i<25;++i)step();
        check(std::fabs(step())<.00001f,"Motion after releasing movement");
        check(contacts>0&&state->controlled_updates>10000&&!state->speed_modifier_errors,
              "Incomplete simulation path");
        std::cout<<"PASS native pressure and release, pace transitions, braking, identity, aim, fatigue and terrain. "
                 <<"Synthetic soldiers, contacts and terrain services. No live battle.\n";
    }

};
}
#ifndef S2_READY_ENTRY188
int main(){
    SetUnhandledExceptionFilter(&fault100);
    try{
        pace_test185::World world;
        world.test();
        auto& w=world;
        using namespace pace_test185;

        using Plan=float(__thiscall*)(void*,unsigned,unsigned);
        auto plan=reinterpret_cast<Plan>(base+0x18b310);
        unsigned failures=0;
        for(bool joined:{false,true})for(unsigned gait:{0u,1u})for(int follow:{0,1})for(float scale:{1.f,1.03f,1.2f,1.4f}){
            w.join(joined);
            field<float>(unit,0xbb0)=1;
            field<float>(w.main_squad,0x2774)=scale;
            const float order=plan(w.squad.data(),gait,0);
            const float individual=plan(w.squad.data(),gait,1);
            check(std::fabs(individual*scale-order)<.0001f,"Native formation rate fixture failed");
            state->input=FORWARD|(gait?RUN:0);state->follow=follow;
            for(unsigned i=0;i<4;++i){
                auto peer=w.members[i];
                field<unsigned>(peer,0x244)=gait;
                field<float>(peer,0x94)=field<float>(peer,0x110)=order;
                field<float>(peer,0x1ac)=order;
            }
            field<float>(possessed,0x50)=10;
            for(int i=0;i<30;++i)w.step();
            const auto start=field<float>(possessed,0x50);
            for(int i=0;i<1200;++i)w.step();
            const float distance=field<float>(possessed,0x50)-start;
            const float gap=order*60-distance;
            if(std::fabs(gap)>.01f)std::cerr<<"60s gait="<<gait<<" follow="<<follow<<" personal="<<individual
                     <<" order="<<order<<" travel="<<distance<<" gap="<<gap<<std::endl;
            failures+=std::fabs(gap)>.01f;
        }
        check(failures==0,"Possessed soldier drifted behind native order speed");
        std::cout<<"PASS 32 one-minute marches against native squad planner, synthetic moving ranks\n";
        state->input=FORWARD|RUN;
        field<float>(w.main_squad,0x2774)=1.f;
        auto pace=[&](float velocity,float cap,unsigned gait){
            for(unsigned i=0;i<4;++i){
                const auto peer=w.members[i];
                field<float>(peer,0x94)=velocity;field<float>(peer,0x110)=cap;
                field<unsigned>(peer,0x244)=gait;
            }
        };
        pace(4.12f,4.12f,1);
        field<float>(w.members[0],0x94)=6;
        field<float>(w.members[0],0x110)=6;
        w.check_distance(4.12f,"One outlier displaced the marching pace");
        field<float>(P::ptr(w.surface),0x14)=.7f;
        pace(4.12f*.7f,4.12f,1);
        w.check_distance(4.12f*.7f,"Local ground cost bypassed or doubled");
        field<float>(P::ptr(w.surface),0x14)=1;
        pace(4.12f*.8f,4.12f,1);
        fatigue[4]=.8f;w.check_distance(4.12f*.8f,"Fatigue bypassed or doubled");fatigue[4]=1;
        pace(4.8f,4.8f,1);w.check_distance(4,"Regroup burst leaked into sprint");
        pace(4.12f,4.12f,2);w.check_distance(4,"Charge leaked into sprint");
        pace(4.12f,4.12f,0);w.check_distance(4,"Mismatched gait leaked into sprint");
        pace(-4.12f,4.12f,1);w.check_distance(4,"Opposite flow altered sprint");
        pace(4.12f,4,1);w.check_distance(4,"Push bypassed native cap");
        pace(4.12f,4.12f,1);
        for(unsigned i=0;i<3;++i)field<float>(w.members[i],0x94)=0;
        w.check_distance(4,"An isolated runner changed personal speed");
        // Real steep-ground failure: the actor's personal modifiers
        // capped every peer at 3.5 * .6 * .461, despite the running
        // rank already covering about 2.02 per second after penalties.
        field<float>(P::ptr(w.f.config),0x20)=3.5f;
        field<float>(P::ptr(w.surface),0x14)=.6f;
        slope=.38975f;
        for(unsigned gait:{0u,1u}){
            const float cap=gait?3.5f:1.5f;
            const float fraction[4]={.45f,.54f,.62f,.67f};
            state->input=FORWARD|(gait?RUN:0);
            pace(0,cap,gait);
            for(unsigned i=0;i<4;++i){
                const float vx=i%2?.6f:-.6f;
                field<float>(w.members[i],0x8c)=vx*cap*fraction[i];
                field<float>(w.members[i],0x94)=.8f*cap*fraction[i];
            }
            for(int follow:{0,1}){
                state->follow=follow;
                w.check_distance(.58f*cap,"Applied personal surface and slope twice to the moving rank");
            }
            for(unsigned i=0;i<4;++i)field<float>(w.members[i],0x8c)=0;
            pace(0,cap,gait);
            w.check_distance(cap*.6f*native_grade_factor(slope,3.f,1.5f),"Stationary rank bypassed local terrain");
        }
        std::cout<<"PASS divergent ranks on steep terrain, walking and running, Follow Me off/on, stationary fallback\n";
        field<float>(P::ptr(w.f.config),0x20)=4.f;
        field<float>(P::ptr(w.surface),0x14)=1.f;
        slope=0;state->input=FORWARD|RUN;
        pace(1.56f,1.56f,0);
        state->aiming=1;w.check_distance(1.5f,"Aim inherited formation pace");state->aiming=0;
        state->weapon_phase=1;w.check_distance(1.5f,"Reload inherited formation pace");state->weapon_phase=0;
        std::cout<<"PASS "<<pace_test185::checks<<" movement checks, "<<pace_test185::contacts<<" spatial calls\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
#endif
