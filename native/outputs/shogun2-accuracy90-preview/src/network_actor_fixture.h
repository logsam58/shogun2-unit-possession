#pragma once
// Own multiplayer transport fixtures. The process never opens a socket.
static uintptr_t actor_dispatch_descriptors147;
static uintptr_t __cdecl fixture_descriptor_table147(){return actor_dispatch_descriptors147;}
static void __fastcall fixture_dispatch_profile147(void*,void*,const void*,const void*){}
static void __fastcall fixture_dispatch_profile_end147(void*,void*){}
static void __fastcall fixture_actor_order_notified147(void*,void*){}
static void __fastcall fixture_actor_idle147(void* actor,void*,const unsigned* stance){
    require(stance&&*stance==0x5d,"Stock halt did not request the native idle stance");
    const auto a=reinterpret_cast<uintptr_t>(actor);
    apply_native_intent147(a,field<float>(a,0x48),field<float>(a,0x50),0);
}
static constexpr unsigned fixture_move_key147=0x10203301,fixture_halt_key147=0x10203302;

struct ActorDelivery147 {
    NativeFixture100& fixture;
    uintptr_t actors[2];
    unsigned descriptors[8*7]{};
    unsigned registry[0x54/4]{};
    unsigned slots[8]{};
    unsigned char incoming[QUEUE_CAPACITY+8]{};
    unsigned char controller_state[2][0xa0]{};
    unsigned callback_vtable_words[0x174/4]{};
    unsigned delivered{};
    actor_orders::Stream sender;

    explicit ActorDelivery147(NativeFixture100& f,bool active):fixture(f),
        actors{NativeFixture100::ptr(f.actor),NativeFixture100::ptr(f.peer)} {
        if(!active)return;
        // Keep the original dispatch loop and actor/point readers. The normal
        // engine TLS registry and profiling facilities require game startup.
        DWORD previous{},ignored{};
        require(VirtualProtect(f.image,0x1580000,PAGE_EXECUTE_READWRITE,&previous)!=0,"Fixture-only dispatcher providers");
        f.jump(0x29c120,reinterpret_cast<void*>(&fixture_descriptor_table147));
        f.jump(0xb96990,reinterpret_cast<void*>(&fixture_dispatch_profile147));
        f.jump(0xed830,reinterpret_cast<void*>(&fixture_dispatch_profile_end147));
        require(VirtualProtect(f.image,0x1580000,previous,&ignored)!=0,"Restore fixture code protection");
        FlushInstructionCache(GetCurrentProcess(),f.image,0x1580000);
        actor_dispatch_descriptors147=base+0x18d9000;
        field<uintptr_t>(actor_dispatch_descriptors147,0)=reinterpret_cast<uintptr_t>(descriptors);
        field<unsigned>(actor_dispatch_descriptors147,4)=8;
        field<unsigned>(actor_dispatch_descriptors147,8)=0;
        for(unsigned key:{fixture_move_key147,fixture_halt_key147}){
            auto slot=descriptors+(key%8)*7;
            const bool move=key==fixture_move_key147;
            slot[0]=key;
            slot[4]=0;
            slot[5]=base+(move?0x2a75c0:0x2a7400);
            field<unsigned>(base,move?0x192d448:0x193159c)=key;
        }
        const uintptr_t stock_actor=field<uintptr_t>(actors[0],0);
        // Copy the vtable only while ingesting a command. The owner still
        // uses the original type for the normal camera/lease proof.
        memcpy(callback_vtable_words,reinterpret_cast<void*>(stock_actor),sizeof callback_vtable_words);
        callback_vtable_words[0x13c/4]=reinterpret_cast<uintptr_t>(&fixture_actor_order_notified147);
        callback_vtable_words[0x170/4]=reinterpret_cast<uintptr_t>(&fixture_actor_idle147);
        field<unsigned>(actors[0],0x1c8)=9;
        field<unsigned>(actors[1],0x1c8)=10;
        for(const auto actor:actors){
            const auto id=field<unsigned>(actor,0x1c8);
            slots[(id%4)*2]=id;slots[(id%4)*2+1]=actor;
            field<uintptr_t>(actor,0x564)=actor;
            field<uintptr_t>(actor,0x568)=reinterpret_cast<uintptr_t>(controller_state[id-9]);
        }
        registry[0x48/4]=reinterpret_cast<uintptr_t>(slots);
        registry[0x4c/4]=4;
        field<uintptr_t>(NativeFixture100::ptr(f.common),0xe0)=reinterpret_cast<uintptr_t>(registry);
    }

    void emit(int millimeters, bool halt, bool run, bool full){
        require(possession_lease.active&&possessed&&followed(possessed,false,false),"Movement sender has no lease");
        const auto queue=NativeFixture100::ptr(fixture.queue);
        require(!field<unsigned>(queue+4,QUEUE_CAPACITY),"Fixture queue was not drained");
        auto& used=field<unsigned>(queue+4,QUEUE_CAPACITY);
        if(full)used=QUEUE_CAPACITY;
        bool accepted;
        if(halt) {
            accepted=sender.update(environment,possessed,possession_lease.generation,nullptr);
        } else {
            const float x=field<float>(possessed,0x48)+float(millimeters)*.001f;
            const float z=field<float>(possessed,0x50);
            const auto common=NativeFixture100::ptr(fixture.common);
            const auto generation=possession_lease.generation;
            actor_orders::Point point{};
            require(actor_orders::ground_point(environment,common,x,z,point)&&point.x==x&&point.z==z&&
                    std::abs(point.y-(x*.1f+z*.2f))<.0001f&&!point.surface&&!point.surface_id,
                    "Native ground builder did not produce the ordinary terrain representation");
            const auto bad=sender.move_on_ground(environment,common,possessed,generation,
                      std::numeric_limits<float>::infinity(),z,3.f);
            require(bad==actor_orders::MoveResult::InvalidGround&&used==(full?QUEUE_CAPACITY:0),
                    "Movement accepted non-finite ground coordinates or wrote to the queue");
            accepted=sender.move_on_ground(environment,common,possessed,generation,x,z,run?6.f:3.f)
                     ==actor_orders::MoveResult::Sent;
        }
        if(full){
            require(!accepted&&sender.moving&&used==QUEUE_CAPACITY,"Queue backpressure lost a pending stop");
            used=0;
        }else require(accepted,"Native actor order not serialized");
        const unsigned bytes=used;
        require(!bytes||(bytes>=7&&bytes<=128),"Unexpected actor-order byte length");
        constexpr char hex[]="0123456789abcdef";
        std::cout<<"wire ";
        if(!bytes)std::cout<<'-';
        for(unsigned i=0;i<bytes;++i){unsigned value=field<unsigned char>(queue,4+i);std::cout<<hex[value>>4]<<hex[value&15];}
        std::cout<<'\n'<<std::flush;
        field<unsigned>(queue+4,QUEUE_CAPACITY)=0;
    }

    void consume(const std::string& hex){
        if(hex=="-")return;
        require(hex.size()>=14&&hex.size()<=256&&hex.size()%2==0,"Fixture frame length invalid");
        const unsigned bytes=unsigned(hex.size()/2);
        for(unsigned i=0;i<bytes;++i){
            const auto c=hex.substr(i*2,2);
            require(c.find_first_not_of("0123456789abcdef")==std::string::npos,"Fixture frame is not hexadecimal");
            incoming[4+i]=static_cast<unsigned char>(std::stoul(c,nullptr,16));
        }
        require(unsigned(incoming[4])+unsigned(incoming[5])*256==bytes,"Fixture frame does not fill tick");
        const auto address=reinterpret_cast<uintptr_t>(incoming);
        field<unsigned>(address,0x5004)=bytes;
        uintptr_t tables[2];
        for(unsigned i=0;i<2;++i){tables[i]=field<uintptr_t>(actors[i],0);field<uintptr_t>(actors[i],0)=reinterpret_cast<uintptr_t>(callback_vtable_words);}
        const auto common=NativeFixture100::ptr(fixture.common);
        using Dispatch=void(__thiscall*)(void*,void*);
        reinterpret_cast<Dispatch>(base+0x3043c0)(incoming,reinterpret_cast<void*>(common));
        for(unsigned i=0;i<2;++i)field<uintptr_t>(actors[i],0)=tables[i];
        ++delivered;
    }

    void step() {
        // The fixture supplies planar integration. Its only target and speed
        // come from the original dispatcher's installed native actor task.
        for(auto actor:actors){
            const auto task=field<uintptr_t>(actor,0x56c);
            const float x=field<float>(actor,0x48),z=field<float>(actor,0x50);
            if(task==base+0x15dd7ac){
                const float target=field<float>(actor,0x58c);
                const float speed=field<float>(actor,0x5ac);
                require(std::isfinite(target)&&speed>0&&speed<=100,"Native move task lost its target/speed");
                apply_native_intent147(actor,target,z,0);
                field<float>(actor,0x48)=x+std::clamp(target-x,-speed*.1f,speed*.1f);
            }else if(task==base+0x15dd698&&!field<unsigned char>(actor,0x57c)){
                const auto actor_table=field<uintptr_t>(actor,0);
                field<uintptr_t>(actor,0)=reinterpret_cast<uintptr_t>(callback_vtable_words);
                using TaskStep=void(__thiscall*)(void*);
                reinterpret_cast<TaskStep>(base+0x3825a0)(reinterpret_cast<void*>(actor+0x56c));
                reinterpret_cast<TaskStep>(base+0x3a9da0)(reinterpret_cast<void*>(actor+0x56c));
                field<uintptr_t>(actor,0)=actor_table;
                require(field<unsigned char>(actor,0x57c)==1,"Native halt task did not complete");
            }
        }
    }
};
