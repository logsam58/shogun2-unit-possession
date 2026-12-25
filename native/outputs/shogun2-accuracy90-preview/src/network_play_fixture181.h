#pragma once
// Private-engine fixtures only. Each side owns a separate native session,
// unit registry, authority roster, handshake and command tick.
namespace network_fixture181 {
using P=NativeFixture100;
using Bytes=std::vector<unsigned char>;
using coop181::Action;
using coop181::Kind;
constexpr unsigned profile_id=181,mask=3,unit_id=7;
constexpr float dt=.05f;
static unsigned __fastcall identity(void* object,void*){return field<unsigned>(uintptr_t(object)-0x10,4);}
struct PoseContext {
    Bytes env=Bytes(0x28300),common=Bytes(0x200),session=Bytes(0x59800),formation=Bytes(0x1800);
    Bytes person=Bytes(0x800),horse=Bytes(0x800),config=Bytes(0x180),held=Bytes(0x68),record=Bytes(0x80);
    Bytes terrain=Bytes(0x50),surface=Bytes(0x28),cavalry=Bytes(0x20);
    uintptr_t unit_table[1]{base+0x14f2b0},passengers[1]{P::ptr(person)};
    uintptr_t index[8]{},registry[0x54/4]{},table[12]{};
    unsigned cells[4]{};
    coop181::Group group{};
    network181::TravelGroup189 travel{};
    coop181::World active{};
    unsigned slot{},serial{},tick{10};
    bool mounted{};
    unsigned person_id=81,horse_id=82;
    uintptr_t body() {return P::ptr(mounted?horse:person);}
    uintptr_t roster(){return P::ptr(session)+0x58ef4;}
    uintptr_t owner(){return roster()+slot*0xf8;}

    PoseContext(bool riding,unsigned seat):slot(seat),mounted(riding){
        // The guest scenarios exercise native zero on foot and on the mount.
        // A valid ID is defined by the registry's empty key, not its sign.
        if(seat==1)(mounted?horse_id:person_id)=0;
        for(unsigned i=0;i<4;++i)index[i*2]=UINT_MAX;
        registry[0x50/4]=UINT_MAX;
        const auto battle=P::ptr(env),simulation=P::ptr(common),u=P::ptr(formation);
        field<uintptr_t>(battle,8)=simulation;
        field<uintptr_t>(battle,0x28248)=P::ptr(session);
        field<unsigned>(roster(),0x7c0)=2;
        for(unsigned i:{0u,1u}){
            field<unsigned char>(roster()+i*0xf8,0xf5)=6;
            field<unsigned char>(roster()+i*0xf8,0xf4)=static_cast<unsigned char>(i*16);
            field<unsigned>(roster()+i*0xf8,8)=131+i;
        }
        field<unsigned>(owner(),0x98)=field<unsigned>(owner(),0x9c)=1;
        field<uintptr_t>(owner(),0xa0)=P::ptr(held);
        field<uintptr_t>(P::ptr(held),0x60)=u;
        field<uintptr_t>(u,0x10)=uintptr_t(unit_table);
        field<uintptr_t>(u,0x14)=battle;
        field<unsigned>(u,4)=unit_id;
        field<float>(u,0x22c)=1;
        field<uintptr_t>(u,0x2c)=P::ptr(record);
        field<uintptr_t>(u,0x2ac)=P::ptr(cavalry);
        field<unsigned>(P::ptr(cavalry),0x10)=mounted?1:0;
        field<unsigned>(P::ptr(record),0x1c)=mounted?1:0;
        field<unsigned>(P::ptr(record),0x20)=1;
        field<uintptr_t>(u,0xf9c)=P::ptr(config);
        field<float>(P::ptr(config),0x1c)=2;
        field<float>(P::ptr(config),0x20)=6;
        field<float>(P::ptr(config),0x6c)=2.f;
        field<uintptr_t>(simulation,0xa4)=P::ptr(terrain);
        field<uintptr_t>(P::ptr(terrain),0)=uintptr_t(cells);
        field<unsigned>(P::ptr(terrain),8)=1;
        field<unsigned>(P::ptr(terrain),0x14)=1;
        field<float>(P::ptr(terrain),0x24)=.001f;
        field<uintptr_t>(P::ptr(terrain),0x44)=uintptr_t(table);
        table[0]=P::ptr(surface);
        field<float>(P::ptr(surface),0xc)=field<float>(P::ptr(surface),0x14)=1.f;
        for(unsigned off:{0x6cu,0x70u})field<float>(simulation,off)=-1000;
        for(unsigned off:{0x74u,0x78u})field<float>(simulation,off)=1000;
        for(const auto entity:{P::ptr(person),P::ptr(horse)}){
            const bool is_horse=entity==P::ptr(horse);
            field<uintptr_t>(entity,0)=base+(is_horse?0x15e8524:0x15dfec8);
            field<unsigned>(entity,0x1c8)=is_horse?horse_id:person_id;
            field<unsigned char>(entity,0xa1)=field<unsigned char>(entity,0xf0)=1;
            field<uintptr_t>(entity,0x28)=battle;
            field<uintptr_t>(entity,0x214)=u;
            field<uintptr_t>(entity,0x20c)=P::ptr(config);
            field<float>(entity,0x58)=.5f;
            field<float>(entity,0x110)=10;
            field<float>(entity,0x160)=40;
            field<float>(entity,0x104)=20;
            const auto id=field<unsigned>(entity,0x1c8);
            index[(id%4)*2]=id;index[(id%4)*2+1]=entity;
        }
        if(mounted){
            field<uintptr_t>(P::ptr(person),0x210)=body();
            field<unsigned>(body(),0x6cc)=1;
            field<uintptr_t>(body(),0x6d0)=uintptr_t(passengers);
        }
        registry[0x48/4]=uintptr_t(index);
        registry[0x4c/4]=4;
        field<uintptr_t>(simulation,0xe0)=uintptr_t(registry);
        select();
        network181::group.advance(tick,mask,profile_id);
        for(unsigned serial_id:{1u,2u})for(unsigned i:{0u,1u}){
            Action handshake{};
            handshake.kind=Kind::Hello;handshake.slot=i;handshake.nonce=10+i;
            handshake.tick=tick;handshake.build=profile_id;handshake.serial=serial_id;
            handshake.cohort=network181::group.digest;handshake.count=2;
            handshake.data[0]=coop181::version;handshake.data[1]=mask;
            network181::receive(i,handshake);
        }
        require(network181::group.ready(),"Both peers must acknowledge before simulation");
        serial=2;
        auto begin=message(Kind::Begin);
        begin.count=1;begin.data[0]=mounted?horse_id:0;
        if(mounted&&!horse_id){begin.count=2;begin.data[1]=1;}
        network181::receive(slot,begin);
        const auto& row=network181::active.players[slot];
        require(row.locomotion==body()&&row.lease.mounted()==mounted&&row.lease.actor==person_id,
                "Native unit ownership or rider resolution failed");
        publish();
    }
    Action message(Kind kind){
        Action a{};
        a.slot=slot;a.nonce=10+slot;a.cohort=network181::group.digest;a.kind=kind;
        a.tick=tick;a.serial=++serial;a.build=profile_id;a.lease=19;a.actor=person_id;a.unit=unit_id;
        return a;
    }
    void select(){
        field<uintptr_t>(field<uintptr_t>(base,0x1bc8180),0x110)=P::ptr(env);
        network181::session={P::ptr(env),P::ptr(session),P::ptr(common)};
        network181::active=active;network181::group=group;network181::travel189=travel;
    }
    void publish(){
        group=network181::group;active=network181::active;travel=network181::travel189;
        network181::publish();
    }
    void pose(unsigned controls,unsigned flags,float yaw){
        select();++tick;
        field<unsigned>(P::ptr(env),0x282bc)=tick;
        network181::group.advance(tick,mask,profile_id);
        network181::clear_stale();
        auto a=message(Kind::Pose);
        a.count=4;a.data[0]=controls;a.data[3]=flags;
        std::memcpy(a.data+1,&yaw,sizeof yaw);
        network181::receive(slot,a);
        publish();
        require(active.players[slot].pose_tick==tick,"The stock registry or production pose admission failed");
    }
};
} // namespace network_fixture181
