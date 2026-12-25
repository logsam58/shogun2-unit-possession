// Delayed owner-to-simulation route. The separate 128-case writer/observer
// matrix continues to run unchanged in verify_network_ranged181.
#define S2UP_REPLAY_RANGED_FIXTURE185
#include "verify_network_ranged181.cpp"

int main(int argc,char** argv){
    SetUnhandledExceptionFilter(&fault100);
    try{
        const std::string profile=argc==2?argv[1]:"stock";
        require(profile=="stock"||profile=="reviewed","Supply stock or reviewed");
        shot_test181::World world(profile=="stock"?EXPECTED_HASH:engine170::bugfix_sha);
        accuracy90::Status view_status{};
        accuracy_shared90=&view_status;
        for(float step:{.05f,.1f})for(unsigned delay:{4u,6u,10u,12u})
            shot_test181::shared_clicks(world,delay,step);
        accuracy_shared90=nullptr;
        std::cout<<"PASS "<<profile<<" 32 delayed clicks, both seats, bow and matchlock, "
                 <<"one native projectile and ammo debit each, reload started.\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
