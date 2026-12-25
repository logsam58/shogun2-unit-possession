// Two independent local worlds. Only the bounded replay frame passes between
// them. Grid, pathfinding, collision, routing and allocation are providers.
#define CHARGE181_ENTRY unused_network_charge181
#include "verify_network_charge181.cpp"

namespace charge_replay185 {
using namespace exactreplay147;
using P=NativeFixture100;
static unsigned scheduled{};
static void __fastcall schedule(void*,void*,const void*){++scheduled;}

struct World:charge_test181::Scene {
    unsigned recorder[32]{};
    uintptr_t people[2]{};
    World(bool riding,unsigned seat,bool playback,bool distant):Scene(riding,seat,playback){
        network181::reset();
        field<uintptr_t>(battle,0x28248)=0;
        field<unsigned char>(battle,0x28254)=playback?1:0;
        field<uintptr_t>(battle,0x2825c)=uintptr_t(recorder);
        people[0]=P::ptr(person);people[1]=P::ptr(mate);
        field<unsigned>(u,0x384)=2;
        field<uintptr_t>(u,0x388)=uintptr_t(people);
        field<unsigned>(P::ptr(squad),8)=3;
        possession_lease.release();
        state->mode=playback?IDLE:POSSESSED;
        unit=playback?0:u;environment=playback?0:battle;possessed=playback?0:people[0];
        if(distant){
            field<float>(rivals[0],0x50)=36;
            field<float>(rivals[1],0x50)=42;
            const auto peer=P::ptr(mate);
            field<uintptr_t>(peer,0x2f0)=peer;
            field<uintptr_t>(peer,0x2f4)=P::ptr(parent);
            parent[0x9c]=1;
            ChargeIntent139 assignment{rivals[1],P::ptr(enemy),0,1,0,0,{}};
            reinterpret_cast<ChargeScheduled148>(base+0x3dacf0)(reinterpret_cast<void*>(peer),&assignment);
            require(charge_formation147(peer,true,battle),"Native peer assignment failed");
        }
        field<unsigned>(battle,0x282bc)=1;
    }
    Event capture(){
        field<unsigned>(battle,0x282bc)=0;
        replay147::start_tick(battle,nullptr);
        field<unsigned>(battle,0x282bc)=1;
        Charge139 selected{};bool close=false;
        require(charge_select148(body(),selected,close)||(!close&&charge_formation_target149(body(),selected)),
                "Live personal charge selection failed");
        const ChargeIntent139 intent{selected.target,selected.target_unit,selected.forward_x,selected.forward_z,0,0,{}};
        const auto dispatch=field<uintptr_t>(field<uintptr_t>(body(),0),0x154);
        reinterpret_cast<ChargeOrder139>(dispatch)(reinterpret_cast<void*>(body()),&intent);
        require(charge_task_matches185(body(),selected),"Original task failed");
        replay_unit_scope148(u,false,2);
        record_charge185(body(),selected);
        replay_unit_scope148(0,false,0);
        require(replay147::captured.size()==1&&!replay147::capture_failed,"Missing native charge");
        Event event=replay147::captured.front(),decoded{};
        unsigned char frame[frame_size]{};
        require(encode(frame,event)&&decode(frame,sizeof frame,1,decoded),"Charge frame did not round-trip");
        require(decoded.kind==Kind::charge185&&decoded.occurrence==2&&decoded.actor==(mounted?horse_id:person_id)&&
                decoded.target==field<unsigned>(rivals[0],0x1c8)&&decoded.source==99&&decoded.facing==unsigned(mounted)&&
                decoded.proof==(mounted?person_id:0),"Wrong charge identity or boundary");
        return decoded;
    }
    void playback(Event event,bool success){
        Event owner{};
        owner.kind=Kind::owner185;owner.tick=1;owner.actor=person_id;owner.unit=field<unsigned>(u,4);
        if(mounted){owner.facing=1;owner.source=horse_id;}
        replay147::Batch batch{};
        require(valid(event)&&valid(owner)&&batch.push(owner)&&batch.push(event),"Invalid test event");
        replay147::set_playback(battle,1,batch,true);
        unit_tick130(reinterpret_cast<void*>(u),nullptr);
        require(!charge_native_task146(body()),"Consumed a charge too early");
        unit_tick130(reinterpret_cast<void*>(u),nullptr);
        if(charge_native_task146(body())!=success||replay147::playback_failed==success)
            std::cerr<<"mounted="<<mounted<<" seat="<<slot<<" task="<<charge_native_task146(body())
                     <<" expected="<<success<<" failed="<<replay147::playback_failed
                     <<" found="<<(replay148::find_soldier(u,battle,event.actor)==body())
                     <<" registered="<<squad_registered130(P::ptr(squad),u,battle)
                     <<" queried="<<charge_test181::cell_calls148<<" eligible="<<charge_test181::collision_calls148
                     <<" actor="<<event.actor<<" target="<<event.target<<" direction="<<event.target_z<<'\n';
        require(charge_native_task146(body())==success&&replay147::playback_failed!=success,
                "Wrong playback task disposition");
        if(!success)return;
        require(field<uintptr_t>(body(),0x26c)==rivals[0]&&field<uintptr_t>(body(),0x270)==P::ptr(enemy)&&
                !field<unsigned>(u,0x9ec),"Wrong replay target or formation-wide task");
        if(mounted)require(field<uintptr_t>(people[0],0x250)==base+0x15e1b34,"Native rider task was lost");
        const auto count=scheduled;
        charge_schedule148(reinterpret_cast<void*>(body()),nullptr,nullptr);
        charge_schedule148(reinterpret_cast<void*>(P::ptr(mate)),nullptr,nullptr);
        require(scheduled==count+1,"Personal assignment suppression changed peer orders");
    }
    void contacts(){
        const auto actor=body(),manager_address=P::ptr(manager);
        auto contact=[&](uintptr_t a,uintptr_t b){
            charge_contact148(reinterpret_cast<void*>(manager_address),nullptr,a,b);
            return field<unsigned>(manager_address,0x14);
        };
        require(!contact(actor,rivals[0]),"Contact skipped native charge pose");
        require(contact(rivals[0],actor)==1,"Incoming contact was suppressed");
        reinterpret_cast<UnitTick130>(base+0x3e6d50)(reinterpret_cast<void*>(actor+0x250));
        field<float>(actor,0x1ac)=5;field<float>(actor,0x150)=1;
        require(contact(actor,rivals[1])==1,"Nearby soldier stole charge");
        require(contact(actor,rivals[0])==2&&field<unsigned>(actor,0x1d0)==16,"Native contact gait was lost");
        const auto epoch=replay185::epoch();
        replay147::set_playback(battle,1,replay147::Batch{},true);
        require(epoch!=replay185::epoch()&&!replay_charge_denied185(manager_address,actor,rivals[1]),
                "A previous session held contact authority");
    }
};
static void compare(bool riding,unsigned seat,bool distant){
    World source(riding,seat,false,distant);
    const auto event=source.capture();
    auto bad=event;
    bad.target_x=1;bad.target_z=1;require(!valid(bad),"Non-unit charge vector accepted");
    bad=event;bad.source=bad.unit;require(!valid(bad),"Friendly charge accepted");
    bad=event;bad.occurrence=0;require(!valid(bad),"Unscheduled charge accepted");
    {
        World watch(riding,seat,true,distant);
        watch.playback(event,true);
        if(distant)require(field<uintptr_t>(P::ptr(watch.mate),0x318)==watch.rivals[1],"Consumed peer order");
        if(!riding)watch.contacts();
    }
    for(unsigned i=0;i<(riding?8u:7u);++i){
        World watch(riding,seat,true,distant);
        bad=event;
        switch(i){
        case 0: ++bad.target;break;
        case 1: ++bad.source;break;
        case 2: bad.target_z=-bad.target_z;break;
        case 3: field<unsigned char>(watch.rivals[0],0xf0)=0;break;
        case 4: field<float>(watch.body(),0x94)=0;break;
        case 5: field<uintptr_t>(watch.body(),0x3b4)=0;break;
        case 6: field<unsigned>(watch.body(),0x1f0)=8;break;
        case 7: ++bad.proof;break;
        }
        watch.playback(bad,false);
    }
}
}
int main(int argc,char** argv){
    SetUnhandledExceptionFilter(&fault147);
    AddVectoredExceptionHandler(1,&charge_test181::first_fault148);
    try{
        const std::string profile=argc==2?argv[1]:"stock";
        require(profile=="stock"||profile=="reviewed","Invalid profile");
        NativeFixture100 fixture(profile=="stock"?EXPECTED_HASH:engine170::bugfix_sha);
        charge_test181::providers(fixture);
        original_charge_schedule148=reinterpret_cast<ChargeScheduled148>(&charge_replay185::schedule);
        replay147::installed=true;
        for(bool mounted:{false,true})for(unsigned seat:{0u,1u})for(bool distant:{false,true})
            charge_replay185::compare(mounted,seat,distant);
        require(!charge_test181::fault_count&&charge_test181::collision_calls148,"Hidden fault or no collision checks");
        while(!blocks147.empty())free_words147(*blocks147.begin());
        std::cout<<"PASS "<<profile<<" replayed 8 foot, horse, zero-ID and distant charges, 60 refusal cases, "
                    "native contact, peer isolation, rewind. Collision, routing, path, grid and allocation are providers.\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
