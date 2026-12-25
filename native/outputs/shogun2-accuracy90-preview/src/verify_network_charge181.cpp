// Production unit and contact detours on two independent campaign contexts.
// Native perception, eligibility, tasks, gait and contact queue are original.
// Grid, collision, path, routing, allocation and unit continuation are providers.
#define main unused_charge_commands181
#include "verify_native_commands100.cpp"
#undef main
#include "native_group_fixture148.h"
#include "network_charge181.h"
#include "network_play_fixture181.h"

namespace charge_test181 {
using namespace network_fixture181;
static unsigned cell_coordinates148[2]{};
static bool blocked_scene148;
static unsigned cell_calls148,collision_calls148;
static void provide_cell148(void* out){
    auto result=static_cast<unsigned*>(out);result[0]=result[1]=1;result[2]=reinterpret_cast<unsigned>(cell_coordinates148);
}
static void __fastcall cells148(void*,void*,const float*,float,unsigned,unsigned,void* out){
    provide_cell148(out);++cell_calls148;
}
static bool __fastcall collision148(void*,void*,uintptr_t,uintptr_t,unsigned){++collision_calls148;return blocked_scene148;}
static void __fastcall unused_path148(void*,void*,const void*,const void*){}
static void __fastcall unused_direct148(void*,void*,const void*,float,unsigned){}
static void __fastcall unused_point148(void*,void*){}
static float __fastcall alignment_speed149(void*,void*,unsigned){return 2.f;}
static void __fastcall omit_pose_notification(void*,void*,unsigned){}
static void* __fastcall contact_words148(void*,void*,unsigned bytes,unsigned){return words147((bytes+3)/4,0);}
static unsigned fault_count{};
static LONG CALLBACK first_fault148(EXCEPTION_POINTERS* e){
    if(e->ExceptionRecord->ExceptionCode==EXCEPTION_ACCESS_VIOLATION){auto c=e->ContextRecord;
        ++fault_count;
        std::cerr<<"Native scene provider fault rva="<<std::hex<<c->Eip-base<<" address="<<e->ExceptionRecord->ExceptionInformation[1]<<" ecx="<<c->Ecx<<" eax="<<c->Eax<<std::dec<<"\n";}
    return EXCEPTION_CONTINUE_SEARCH;
}

static unsigned successes{},rejected{},native_ticks{},callbacks{},manager_queues{};
static void __fastcall original_provider(void*,void*){++callbacks;}
void providers(P& f){
    for(const auto table:soldier_roles::human_tables)
        require(field<uintptr_t>(base+table,0x154)==base+0x3d8dd0,"Unsupported human charge entry");
    require(field<uintptr_t>(base+soldier_roles::horse_table,0x154)==base+0x459ea0,"Unsupported horse charge entry");
    DWORD old{},ignored{};
    require(VirtualProtect(f.image,0x1580000,PAGE_EXECUTE_READWRITE,&old)!=0,"Charge providers");
    f.jump(0x14f2b0,reinterpret_cast<void*>(&identity));
    f.jump(0x8c2b0,reinterpret_cast<void*>(&words147));
    f.jump(0x8c2d0,reinterpret_cast<void*>(&words147));
    f.jump(0xf04d0,reinterpret_cast<void*>(&free_words147));
    f.jump(0x9e9d0,reinterpret_cast<void*>(&words147));
    f.jump(0x3f6290,reinterpret_cast<void*>(&no_terrain_cell147));
    f.jump(0x3d8070,reinterpret_cast<void*>(&cells148));
    f.jump(0x3f5600,reinterpret_cast<void*>(&collision148));
    f.jump(0x3df290,reinterpret_cast<void*>(&unused_path148));
    f.jump(0x3de710,reinterpret_cast<void*>(&unused_direct148));
    f.jump(0x370b40,reinterpret_cast<void*>(&unused_point148));
    f.jump(0x3ddc60,reinterpret_cast<void*>(&contact_words148));
    f.jump(0x18b470,reinterpret_cast<void*>(&alignment_speed149));
    f.jump(0x37dd90,reinterpret_cast<void*>(&omit_pose_notification));
    require(VirtualProtect(f.image,0x1580000,old,&ignored)!=0,"Code protection");
    FlushInstructionCache(GetCurrentProcess(),f.image,0x1580000);
    field<float>(base,0x1a4db40+0x5c)=12;
    field<float>(base,0x1a4cfe0+0x5c)=2;
    field<float>(base,0x1a4d960+0x5c)=3;
    field<float>(base,0x15b2448)=.05f;
    original_unit_tick130=reinterpret_cast<UnitTick130>(&original_provider);
    original_charge_contact148=reinterpret_cast<ChargeContact148>(base+0x3c0bd0);
    original_charge_schedule148=reinterpret_cast<ChargeScheduled148>(base+0x3dacf0);
    possession_lease.release();
}
struct Scene:PoseContext {
    Bytes side=Bytes(32),other=Bytes(32),enemy=Bytes(0x1800),enemy_type=Bytes(0x100);
    Bytes manager=Bytes(0x200),grid=Bytes(0x40),nodes=Bytes(6*24),squad=Bytes(0x2800),mate=Bytes(0x800);
    Bytes parent=Bytes(0xa0),point=Bytes(0x100),phase=Bytes(0x2900),native_terrain=Bytes(0x100);
    Bytes opponents=Bytes(0x800*5);
    uintptr_t units[2]{P::ptr(squad),0},members[2]{},rivals[5]{},roots[1]{P::ptr(nodes)};
    uintptr_t registry_entries[64]{},bits[8]{},u=P::ptr(formation),battle=P::ptr(env);
    bool camera{};
    Scene(bool mounted_,unsigned slot_,bool camera_):PoseContext(mounted_,slot_),camera(camera_){
        const auto actor=body(),sim=P::ptr(common),peer=P::ptr(mate),team=P::ptr(side),eu=P::ptr(enemy);
        members[0]=actor;members[1]=peer;
        field<uintptr_t>(sim,0xcc)=P::ptr(manager);
        field<uintptr_t>(P::ptr(manager),4)=battle;
        field<uintptr_t>(P::ptr(manager),0x88)=uintptr_t(bits);
        field<uintptr_t>(sim,0xb8)=P::ptr(point);
        field<uintptr_t>(P::ptr(point),4)=P::ptr(native_terrain);
        field<uintptr_t>(P::ptr(point),0)=battle;
        field<uintptr_t>(sim,0xb4)=P::ptr(phase);
        field<uintptr_t>(P::ptr(phase),0)=battle;
        field<unsigned>(P::ptr(phase),0x14)=6;
        field<unsigned>(sim,0x50)=100;
        field<float>(P::ptr(config),0x2c)=7;
        field<uintptr_t>(u,0xb9c)=P::ptr(squad);
        field<unsigned>(u,0xb8c)=1;
        field<uintptr_t>(u,0xb90)=uintptr_t(units);
        field<uintptr_t>(P::ptr(squad),0)=base+0x15bb21c;
        field<uintptr_t>(P::ptr(squad),4)=battle;
        field<uintptr_t>(P::ptr(squad),0x510)=u;
        field<unsigned>(P::ptr(squad),0x18)=2;
        field<uintptr_t>(P::ptr(squad),0x1c)=uintptr_t(members);
        field<uintptr_t>(P::ptr(person),0x44)=team;
        for(const auto a:{P::ptr(person),actor,peer}){
            field<uintptr_t>(a,0x24c)=a;
            field<uintptr_t>(a,0x2ec)=battle;
            field<uintptr_t>(a,0x44)=team;
            field<unsigned>(a,0x34)=3;
            field<float>(a,0x54)=2;
        }
        if(mounted)field<unsigned>(P::ptr(person),0x1f0)=29;
        field<uintptr_t>(peer,0)=base+0x15dfec8;
        field<uintptr_t>(peer,0x20c)=P::ptr(config);
        field<uintptr_t>(peer,0x214)=u;
        field<uintptr_t>(peer,0x28)=battle;
        field<unsigned>(peer,0x1c8)=89;
        field<unsigned char>(peer,0xf0)=field<unsigned char>(peer,0xa1)=1;
        field<float>(peer,0x48)=100;
        field<float>(actor,0x94)=5;
        field<uintptr_t>(peer,0x3b4)=field<uintptr_t>(actor,0x3b4)=P::ptr(squad);
        field<unsigned>(P::ptr(other),0x10)=1;
        field<unsigned>(eu,4)=99;
        field<uintptr_t>(eu,0x10)=uintptr_t(unit_table);
        field<uintptr_t>(eu,0x14)=battle;
        field<uintptr_t>(eu,0x2c)=P::ptr(enemy_type);
        field<unsigned>(eu,0x384)=5;
        field<uintptr_t>(eu,0x388)=uintptr_t(rivals);
        for(unsigned i=0;i<5;++i){
            auto a=rivals[i]=P::ptr(opponents)+i*0x800;
            memcpy(reinterpret_cast<void*>(a),mate.data(),mate.size());
            field<uintptr_t>(a,0x214)=eu;
            field<uintptr_t>(a,0x44)=P::ptr(other);
            field<unsigned>(a,0x1c8)=slot==0&&i==0?0:90+i;
            field<float>(a,0x48)=0;
            field<float>(a,0x50)=i==0?8.f:i==1?10.f:i==2?-4.f:2.f;
            field<uintptr_t>(a,0x3b4)=0;
            field<uintptr_t>(a,0x24c)=a;
        }
        field<unsigned char>(rivals[3],0xf0)=0;
        field<float>(rivals[4],0x4c)=50;
        uintptr_t set[]={peer,rivals[1],rivals[2],rivals[3],rivals[4],rivals[0]};
        if(camera)std::swap(set[1],set[5]);
        for(unsigned i=0;i<6;++i){
            const auto node=P::ptr(nodes)+24*i;
            field<unsigned>(node,0)=8;
            field<unsigned short>(node,4)=static_cast<unsigned short>(10+i);
            field<uintptr_t>(node,0xc)=set[i];
            field<uintptr_t>(node,0x14)=i<5?node+24:0;
        }
        field<uintptr_t>(P::ptr(grid),0)=uintptr_t(roots);
        field<uintptr_t>(sim,0xa8)=P::ptr(grid);
        auto add=[&](uintptr_t a){
            const unsigned id=field<unsigned>(a,0x1c8);
            const unsigned offset=(id%32)*2;
            registry_entries[offset]=id;registry_entries[offset+1]=a;
        };
        for(unsigned i=0;i<32;++i)registry_entries[i*2]=UINT_MAX;
        add(P::ptr(person));add(P::ptr(horse));add(peer);for(auto a:rivals)add(a);
        registry[0x48/4]=uintptr_t(registry_entries);
        registry[0x4c/4]=32;
    }
    void dispatch(bool expected){
        select();publish();
        state->mode=camera?POSSESSED:IDLE;
        state->input=camera?BACKWARD:RIGHT|RUN;
        state->yaw=camera?1.4f:-2.2f;
        possessed=camera?P::ptr(person):0;
        unit=camera?u:0;
        environment=camera?battle:0;
        const auto rounding=fegetround();
        fesetround(camera?FE_UPWARD:FE_DOWNWARD);
        unit_tick130(reinterpret_cast<void*>(u),nullptr);
        require(fegetround()==(camera?FE_UPWARD:FE_DOWNWARD),"FPU controls leaked");
        fesetround(rounding);
        if(expected!=charge_native_task146(body())){
            const auto& row=active.players[slot];
            std::cerr<<"seat="<<slot<<" mount="<<mounted<<" tick="<<tick<<" camera="<<camera
                     <<" lease="<<row.lease.generation<<" live="<<network_motion181::live(active,row,slot)
                     <<" admit="<<network_charge181::admitted(active,row,slot,P::ptr(squad))
                     <<" flags="<<row.flags<<" controls="<<row.controls<<" queries="<<cell_calls148
                     <<" eligible="<<collision_calls148<<" target="<<field<uintptr_t>(body(),0x26c)
                     <<" action="<<std::hex<<field<uintptr_t>(field<uintptr_t>(body(),0),0x154)-base<<std::dec<<'\n';
            require(false,expected?"Missed native charge":"Unexpected native charge");
        }
        if(!expected)++rejected;
    }
};

static void compare(bool mounted,unsigned seat,bool distant,bool tie){
    Scene a(mounted,seat,false),b(mounted,seat,true);
    float dx{},dz{};
    for(auto* scene:{&a,&b}){
        auto& s=*scene;
        const auto actor=s.body(),peer=P::ptr(s.mate);
        const auto held=coop181::HeldCharge;
        const auto ahead=FORWARD|RUN;
        s.pose(ahead,0,0);s.dispatch(false);
        field<uintptr_t>(actor,0x2f0)=actor;
        field<uintptr_t>(actor,0x2f4)=P::ptr(s.parent);
        s.parent[0x9c]=1;
        ChargeIntent139 assignment{s.rivals[1],P::ptr(s.enemy),0,1,0,0,{}};
        charge_schedule148(reinterpret_cast<void*>(actor),nullptr,&assignment);
        require(!field<unsigned char>(actor,0x384),"Possessed actor inherited an automatic squad charge");
        const auto compatible=s.group;
        s.group.advance(s.tick,3,profile_id+1);s.dispatch(false);
        charge_schedule148(reinterpret_cast<void*>(actor),nullptr,&assignment);
        require(field<unsigned char>(actor,0x384)==1&&field<uintptr_t>(actor,0x318)==s.rivals[1],
                "Mixed session stopped a stock formation order");
        reinterpret_cast<UnitTick130>(base+0x3ca8f0)(reinterpret_cast<void*>(actor+0x2f0));
        s.group=compatible;
        s.pose(FORWARD,held,0);s.dispatch(false);
        s.pose(ahead|LEFT,held,0);s.dispatch(false);
        s.pose(ahead,held|coop181::Aim,0);s.dispatch(false);
        s.pose(ahead,held|coop181::Crouch,0);s.dispatch(false);
        s.pose(ahead,held|coop181::AimWalk,0);s.dispatch(false);
        s.pose(ahead,held,0);
        if(!s.person_id){
            s.registry[0x50/4]=0;s.dispatch(false);
            s.registry[0x50/4]=UINT_MAX;
        }
        field<float>(actor,0x94)=1;s.dispatch(false);
        field<float>(actor,0x94)=5;
        field<unsigned>(actor,0x1f0)=8;s.dispatch(false);
        field<unsigned>(actor,0x1f0)=0;
        field<float>(P::ptr(s.person),0x390)=1;s.dispatch(false);
        field<float>(P::ptr(s.person),0x390)=0;
        field<uintptr_t>(actor,0x688)=1;s.dispatch(false);
        field<uintptr_t>(actor,0x688)=0;
        field<unsigned>(s.owner(),0x9c)=0;s.dispatch(false);
        field<unsigned>(s.owner(),0x9c)=1;
        field<uintptr_t>(actor,0x3b4)=0;s.dispatch(false);
        field<uintptr_t>(actor,0x3b4)=P::ptr(s.squad);
        auto saved=s.group;
        s.group.advance(s.tick,3,profile_id+1);s.dispatch(false);s.group=saved;
        const auto old=s.active.tick;
        s.active.tick+=13;s.dispatch(false);s.active.tick=old;
        field<float>(s.rivals[0],0x50)=2;s.dispatch(false);
        field<float>(s.rivals[0],0x50)=8;
        blocked_scene148=true;s.dispatch(false);
        const auto blocks=blocks147.size();
        for(unsigned i=0;i<5;++i)s.dispatch(false);
        require(blocks==blocks147.size(),"Rejected native search leaked memory");
        blocked_scene148=false;
        if(tie)field<float>(s.rivals[1],0x50)=8;
        if(distant){
            field<float>(s.rivals[0],0x50)=36;
            field<float>(s.rivals[1],0x50)=42;
            s.dispatch(false);
            field<uintptr_t>(peer,0x2f0)=peer;
            field<uintptr_t>(peer,0x2f4)=P::ptr(s.parent);
            s.parent[0x9c]=1;
            charge_schedule148(reinterpret_cast<void*>(peer),nullptr,&assignment);
            require(network_charge181::assigned(s.active,s.active.players[seat])==P::ptr(s.enemy),
                    "Native formation task missing");
        }
        s.dispatch(true);
        require(field<uintptr_t>(actor,0x26c)==s.rivals[0]&&field<uintptr_t>(actor,0x270)==P::ptr(s.enemy),
                "Native charge acquired wrong target");
        if(mounted)require(field<uintptr_t>(P::ptr(s.person),0x250)==base+0x15e1b34,"Horse failed to propagate rider task");
        if(distant)require(field<uintptr_t>(peer,0x318)==s.rivals[1],"Peer's formation order was overwritten");
        require(!field<unsigned>(s.u,0x9ec),"Player issued a formation order");
        if(!s.camera){dx=field<float>(actor,0x274);dz=field<float>(actor,0x278);}
        else require(dx==field<float>(actor,0x274)&&dz==field<float>(actor,0x278),"Peer charge directions differed");
        unsigned calls=cell_calls148;
        for(unsigned i=0;i<8;++i)s.dispatch(true);
        require(calls==cell_calls148&&!network_motion181::prepare(actor),"Native task overwritten by movement or retargeting");
        if(!mounted){
            const auto manager=P::ptr(s.manager);
            const auto contact=[&](uintptr_t first,uintptr_t second){
                const auto rounding=fegetround(),expected=s.camera?FE_UPWARD:FE_DOWNWARD;
                fesetround(expected);
                charge_contact148(reinterpret_cast<void*>(manager),nullptr,first,second);
                require(fegetround()==expected,"Native contact leaked FP controls");
                fesetround(rounding);
                return field<unsigned>(manager,0x14);
            };
            const auto& row=s.active.players[seat];
            require(contact(actor,s.rivals[0])==0&&!network_charge181::pending(s.active,row,seat),
                    "Waiting for gait incorrectly queued contact");
            require(contact(s.rivals[0],actor)==1&&network_charge181::pending(s.active,row,seat),
                    "Incoming native contact was blocked");
            auto next=row;++next.lease.generation;
            require(!network_charge181::pending(s.active,next,seat),"A new possession inherited old charge control");
            field<unsigned>(P::ptr(s.common),0x50)=103;
            require(!network_charge181::pending(s.active,row,seat),"Expired queue retained control");
            reinterpret_cast<UnitTick130>(base+0x3e6d50)(reinterpret_cast<void*>(actor+0x250));
            ++native_ticks;
            field<float>(actor,0x1ac)=5;field<float>(actor,0x150)=1;
            require(field<unsigned>(actor,0x244)==2&&field<unsigned>(actor,0x1d0)!=16,"Missing native charge gait");
            require(contact(actor,s.rivals[1])==1,"Off-target native contact stole a personal charge");
            require(contact(actor,s.rivals[0])==2&&field<unsigned>(actor,0x1d0)==16&&
                network_charge181::pending(s.active,row,seat),"Original gait transition and queue failed");
            manager_queues+=2;
            field<unsigned char>(actor,0x258)=1;
            require(!network_motion181::prepare(actor),"Completed task lost queued alignment to manual steering");
            field<unsigned>(P::ptr(s.common),0x50)=106;
            require(!network_charge181::pending(s.active,row,seat),"Queue remained active after native aging");
            Bytes pair(0xe0);
            const auto link=P::ptr(pair);
            field<uintptr_t>(link,4)=s.battle;
            field<unsigned char>(link,0xc)=1;
            field<unsigned>(link,0x38)=2;
            field<uintptr_t>(link,0x30)=actor;
            field<uintptr_t>(link,0x34)=s.rivals[0];
            field<uintptr_t>(actor,0x688)=field<uintptr_t>(s.rivals[0],0x688)=link;
            require(network_motion181::registered(actor,s.battle)&&!network_motion181::prepare(actor),
                    "Native pair alignment lost to manual steering");
            field<unsigned char>(link,0xd1)=1;
            require(network_motion181::registered(actor,s.battle)&&!network_motion181::prepare(actor),
                    "Playing native pair lost to manual steering");
            field<uintptr_t>(s.rivals[0],0x688)=0;
            require(!network_motion181::registered(actor,s.battle),"Nonreciprocal encounter retained control");
            field<uintptr_t>(actor,0x688)=0;
            s.pose(0,0,0);s.dispatch(false);
            require(!network_charge181::get(seat).body,"Expired native task retained a personal contact claim");
        }
        ++successes;
    }
}
} // namespace charge_test181
#ifndef CHARGE181_ENTRY
#define CHARGE181_ENTRY main
#endif
int CHARGE181_ENTRY(int argc,char** argv){
    SetUnhandledExceptionFilter(&fault147);
    AddVectoredExceptionHandler(1,&charge_test181::first_fault148);
    using namespace charge_test181;
    try{
        require(argc==1||argc==2,"Supply stock or reviewed");
        const std::string profile=argc==2?argv[1]:"stock";
        require(profile=="stock"||profile=="reviewed","Invalid engine profile");
        NativeFixture100 fixture(profile=="stock"?EXPECTED_HASH:engine170::bugfix_sha);
        providers(fixture);
        for(unsigned seat:{0u,1u})for(bool mounted:{false,true}){
            compare(mounted,seat,false,false);
            compare(mounted,seat,false,true);
            compare(mounted,seat,true,false);
        }
        network181::reset();
        field<uintptr_t>(NativeFixture100::ptr(fixture.root),0x110)=NativeFixture100::ptr(fixture.env);
        require(successes==24&&cell_calls148&&collision_calls148&&callbacks==rejected+successes*9&&
                native_ticks==12&&manager_queues==24&&!fault_count,"Coverage incomplete or hidden native fault");
        while(!blocks147.empty())free_words147(*blocks147.begin());
        std::cout<<"PASS "<<profile<<" "<<successes<<" native tasks, "<<rejected<<" negative cases, "
                 <<cell_calls148<<" queries, "<<collision_calls148<<" collision checks, "<<callbacks
                 <<" production unit detours, "<<native_ticks<<" native gait entries, "<<manager_queues
                 <<" real contact queue entries. Foot, mounted, tie and distant squad assignment. "
                 <<"Grid, collision, routing and allocator are providers.\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
