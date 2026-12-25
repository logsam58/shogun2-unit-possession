// Exercise the shared action hook and its transient grade on two maps with
// opposite local inputs. The fixture supplies the native action and the final
// accumulation. Unit gait selection and speed come from the original engine.
#define MOTION181_ENTRY unused_motion_fixture181
#include "verify_network_motion181.cpp"
#undef MOTION181_ENTRY
namespace tired181 {
using namespace network_fixture181;
static unsigned updates{},actions{},paired{},fallback{};
static float grade{};
static int cost{},native{};
static void __fastcall original_action(void*,void*,int* value){++actions;*value=native;}
static void __fastcall apply(void* object,void*){
    ++updates;
    grade=field<float>(uintptr_t(object),0x1b8);
    fatigue_action_hook(object,nullptr,&cost);
}
struct Result {float incline{};int amount{};};
static Result run(PoseContext& c,unsigned input,unsigned mode,bool reload,bool owner,bool legal){
    c.pose(input,mode,0);
    auto actor=c.body();
    Bytes table(0x600);auto kv=P::ptr(table);
    field<uintptr_t>(actor,0x55c)=kv;
    field<int>(kv,0xc+0x5c)=-2;field<int>(kv,0x3cc+0x5c)=3;field<int>(kv,0x4ec+0x5c)=12;
    field<float>(actor,0x1b8)=-.75f;
    field<float>(P::ptr(c.person),0x390)=reload?1.f:0.f;
    network_actor_lease=owner?1:0;possessed=owner?P::ptr(c.person):0;
    state->mode=owner?POSSESSED:IDLE;state->input=owner?RUN|RIGHT:LEFT;state->yaw=owner?2.f:-2.f;
    state->aiming=owner?1:0;
    if(!legal)field<unsigned>(c.owner(),0x9c)=0;
    native=7;
    const auto before=updates;
    const int rounding=fegetround(),chosen=owner?FE_DOWNWARD:FE_UPWARD;
    require(!fesetround(chosen),"Fixture rounding");
    fatigue_update_hook(reinterpret_cast<void*>(actor),nullptr);
    require(fegetround()==chosen && !fesetround(rounding),"Leaked fatigue precision");
    require(updates==before+1 && updates==actions && !network_fatigue181::current &&
            field<float>(actor,0x1b8)==-.75f,"Duplicated fatigue or retained a temporary slope");
    if(!legal){
        field<unsigned>(c.owner(),0x9c)=1;
        require(cost==native && grade==-.75f,"Old owner changed native fatigue");
        ++fallback;
    }else{
        const bool moving=(input&FORWARD)!=0;
        const bool running=moving && (input&RUN) && !mode;
        const int expected=personal_fatigue_cost(moving,running,reload||(mode&coop181::Aim),native,-2,3,12);
        require(cost==expected && std::abs(grade-(moving?motion_test181::slope:0.f))<.0001f,
                "Solo gait, reload or directional fatigue differs. Got "+std::to_string(cost)+
                " at "+std::to_string(grade)+", expected "+std::to_string(expected));
        ++paired;
    }
    field<uintptr_t>(actor,0x55c)=0;
    return {grade,cost};
}
static void test(){
    original_fatigue_update=reinterpret_cast<NativeFatigueUpdate>(&apply);
    original_fatigue_action=reinterpret_cast<NativeFatigueAction>(&original_action);
    for(unsigned seat:{0u,1u})for(bool mounted:{false,true}){
        PoseContext a(mounted,seat),b(mounted,seat);
        for(unsigned move:{0u,unsigned(FORWARD),unsigned(FORWARD|RUN)})
        for(unsigned mode:{0u,unsigned(coop181::Aim),unsigned(coop181::Crouch),unsigned(coop181::AimWalk)})
        for(bool reload:{false,true})for(float hill:{-.25f,0.f,.25f}){
            motion_test181::slope=hill;
            auto first=run(a,move,mode,reload,true,true),second=run(b,move,mode,reload,false,true);
            require(first.incline==second.incline && first.amount==second.amount,"Fatigue differs on the observer");
        }
        run(a,FORWARD|RUN,0,false,true,false);
        run(b,FORWARD|RUN,0,false,false,false);
    }
}
} // namespace tired181
int main(int argc,char** argv){
    SetUnhandledExceptionFilter(&fault100);
    try{
        const std::string profile=argc==2?argv[1]:"stock";
        require(argc<=2 && (profile=="stock"||profile=="reviewed"),"Supply stock or reviewed");
        NativeFixture100 fixture(profile=="stock"?EXPECTED_HASH:engine170::bugfix_sha);
        motion_test181::fixtures(fixture);
        tired181::test();network181::reset();
        field<uintptr_t>(NativeFixture100::ptr(fixture.root),0x110)=NativeFixture100::ptr(fixture.env);
        std::cout<<"PASS "<<profile<<" "<<tired181::paired<<" shared fatigue calculations, "
                 <<tired181::fallback<<" gift fallbacks, no duplicate calls\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
