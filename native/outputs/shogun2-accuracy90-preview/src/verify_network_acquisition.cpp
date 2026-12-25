#define main existing_command_fixtures
#include "verify_native_commands100.cpp"
#undef main

// Only these resources and the window camera toggle are fixture providers.
// The stock gift permission and spectator-list code execute on both images.
static unsigned* spectator_list;
static unsigned spectator_allocations, spectator_releases, camera_entries;

static void* __cdecl allocate_spectator_list(unsigned count, unsigned options) {
    require(count == 1 && !options, "Unexpected spectator allocation");
    ++spectator_allocations;
    return spectator_list;
}

static void __cdecl free_spectator_list(void* block) {
    require(block == spectator_list,"Native spectator lookup freed a foreign address");
    ++spectator_releases;
}

static unsigned __fastcall unit_identity(void* id_object,void*) {
    return field<unsigned>(reinterpret_cast<uintptr_t>(id_object)-0x10,4);
}

static void __fastcall fixture_camera(void* manager,void*,unsigned active) {
    const auto owner=reinterpret_cast<uintptr_t>(manager);
    if(!active){field<uintptr_t>(owner,0x8e0)=field<uintptr_t>(owner,0x8cc);return;}
    ++camera_entries;
    const auto camera=field<uintptr_t>(owner,0x8e4);
    field<uintptr_t>(camera,0x188)=choice97.actor;
    field<uintptr_t>(owner,0x8fc)=choice97.actor;
    field<uintptr_t>(owner,0x8e0)=camera;
}

static void set_camera_pose(uintptr_t camera) {
    field<float>(camera,0xc)=8;
    field<float>(camera,0x1c)=1;
    field<float>(camera,0x5c)=1;
    field<float>(camera,0x24)=.75f;
}

// Exercise two native local-connection clients independently. ef2040 caches
// the resolved seat. f27ab0 instead resolves the session and writes its A6
// frame into a private native bit buffer. No game transport is opened.
static void verify_transport181(uintptr_t battle){
    using Cached=void(__thiscall*)(void*);
    using Emit=void(__thiscall*)(void*,unsigned);
    using Read=void*(__thiscall*)(void*,unsigned char*);
    const auto previous=field<uintptr_t>(battle,0x28248);
    const auto role=field<uintptr_t>(battle,0x281e4);
    const auto spectator=field<unsigned char>(battle,0x281e9);
    std::vector<unsigned char> storage(0x59800);
    const auto session=NativeFixture100::ptr(storage),players=session+0x58ef4;
    alignas(16) unsigned char wire[0x180c]{};
    unsigned local{},native_cases{},rejections{};
    field<uintptr_t>(battle,0x28248)=session;
    field<uintptr_t>(battle,0x281e4)=0; // No army or gift is available yet.
    field<unsigned char>(battle,0x281e9)=0;
    field<uintptr_t>(session,0x2be50)=uintptr_t(&local);
    field<uintptr_t>(session,0x2be4c)=uintptr_t(wire);
    field<unsigned>(players,0x7c0)=8;
    const auto seat=[&](unsigned i){return players+i*0xf8;};
    const auto initialize=[&]{
        for(unsigned i=0;i<8;++i){
            field<unsigned>(seat(i),8)=i*17;
            field<unsigned char>(seat(i),0xf4)=static_cast<unsigned char>(i);
            field<unsigned char>(seat(i),0xf5)=6;
        }
    };
    const auto transport=[&](unsigned expected){
        unsigned slot=77;
        const bool ok=network_authority181::transport_slot(battle,slot);
        require(ok==(expected!=UINT_MAX)&&slot==expected,"Incorrect local connection grant");
        if(!ok)++rejections;
    };
    const auto compare=[&](unsigned engine_index,unsigned allowed){
        uintptr_t wrapper[0x2c/4]{};
        wrapper[0x18/4]=session;wrapper[0x24/4]=players;wrapper[0x28/4]=UINT_MAX;
        reinterpret_cast<Cached>(base+0xef2040)(wrapper);
        require(wrapper[0x28/4]==engine_index,"Original ef2040 local slot differed");
        std::memset(wire,0,sizeof wire);
        reinterpret_cast<Emit>(base+0xf27ab0)(storage.data(),0x51);
        const unsigned bits=field<unsigned>(uintptr_t(wire),0x1800);
        if(engine_index==UINT_MAX)require(!bits,"Unresolved native connection emitted A6");
        else{
            require(bits==24,"Original A6 envelope had unexpected length");
            struct Reader { const void* data; unsigned position; unsigned char invalid; } reader{wire,0,0};
            unsigned char values[3]{};
            for(auto& value:values)reinterpret_cast<Read>(base+0xecdd10)(&reader,&value);
            require(!reader.invalid&&reader.position==24&&values[0]==0xa6&&values[1]==engine_index&&values[2]==0x51,
                    "Original A6 envelope disagreed with cached native slot");
        }
        transport(allowed);
        ++native_cases;
    };
    for(unsigned i=0;i<8;++i){
        initialize();
        local=i*17; // Connection zero is resolved by the engine as well.
        const auto player=seat(i),other=seat((i+1)%8);
        unsigned where{};
        require(!network_authority181::local_slot(battle,where),"Transport identity fabricated an ordinary army");
        compare(i,i);
        field<unsigned char>(battle,0x281e9)=1;
        field<unsigned char>(player,0xf4)=field<unsigned char>(other,0xf4)=0x88;
        require(!network_authority181::local_slot(battle,where),"Two spectators claimed a unique camera role");
        compare(i,i);
        field<unsigned char>(battle,0x281e9)=0;
        field<unsigned char>(player,0xf5)=4;
        compare(UINT_MAX,UINT_MAX); // A valid roster entry alone has no transport.
        field<unsigned char>(player,0xf5)=0x16;
        compare(i,UINT_MAX); // A disabled slot is still visible to the native lookup.
        field<unsigned char>(player,0xf5)=6;
        field<unsigned>(other,8)=local;
        compare(std::min(i,(i+1)%8),UINT_MAX); // Never guess between two active slots.
        field<unsigned char>(other,0xf5)=4;
        compare(i,i);
        local=54321;
        compare(UINT_MAX,UINT_MAX);
    }
    initialize();local=17;
    field<unsigned>(players,0x7c0)=9;transport(UINT_MAX);
    field<unsigned>(players,0x7c0)=0;transport(UINT_MAX);
    field<unsigned>(players,0x7c0)=8;
    field<unsigned char>(battle,0x28254)=1;transport(UINT_MAX);
    field<unsigned char>(battle,0x28254)=0;
    field<uintptr_t>(session,0x2be50)=0;transport(UINT_MAX);
    field<uintptr_t>(battle,0x28248)=0;transport(UINT_MAX);
    field<uintptr_t>(battle,0x28248)=previous;
    field<uintptr_t>(battle,0x281e4)=role;
    field<unsigned char>(battle,0x281e9)=spectator;
    require(native_cases==56&&rejections==37,"Native connection coverage incomplete");
    std::cout<<"PASS "<<native_cases<<" independent ef2040 and f27ab0 comparisons across all eight seats, "
             <<rejections<<" rejected grants including duplicate, missing and disabled connections.\n";
}

int main(int argc,char** argv) {
    SetUnhandledExceptionFilter(&fault100);
    try {
        actor_orders::Steering steering;
        require(steering.renew(FORWARD,0,0,0,false,0,0),"First movement input was delayed");
        steering.begin_attempt(0);
        require(!steering.renew(LEFT,0,0,0,false,8,0)&&steering.renew(LEFT,0,0,0,false,16,1),
                "Failed MOVE attempt should retry with the latest input on a new tick");
        steering.accepted(FORWARD,0,3,0,0);
        require(!steering.renew(FORWARD,0,0,0,false,399,4)&&steering.renew(FORWARD,0,0,0,false,400,5),
                "Missing native task retried too early or never retried");
        require(!steering.renew(FORWARD,0,1,0,true,1000,11)&&steering.renew(FORWARD,0,1.5f,0,true,1000,11),
                "Healthy native task restarted before its lookahead was consumed");
        require(!steering.renew(LEFT,0,0,0,true,8,0)&&!steering.renew(FORWARD,.3f,0,0,true,8,0)&&
                !steering.renew(FORWARD|RUN,0,0,0,true,8,0), "Same-tick changes must not replace the queued MOVE");
        require(steering.renew(FORWARD|RUN,0,0,0,true,16,1)&&steering.renew(LEFT,0,0,0,true,16,1)&&
                steering.renew(FORWARD,.3f,0,0,true,16,1),"Changed gait, direction or camera turn waited past a new tick");
        steering.begin_attempt(UINT_MAX);
        require(!steering.renew(LEFT,0,0,0,true,8,UINT_MAX)&&steering.renew(LEFT,0,0,0,true,16,0),
                "Native tick wrap prevented further movement");
        for (unsigned cadence : {16u,33u,50u,100u,200u}) {
            steering={};
            unsigned emitted=0, prior_tick=UINT_MAX;
            for (unsigned now=0; now<10000; now+=8) {
                const unsigned tick=now/cadence;
                const unsigned input=(now/8)%2 ? FORWARD : LEFT|RUN;
                const float yaw=float((now/8)%2)*.35f;
                if (!steering.renew(input,yaw,0,0,true,now,tick)) continue;
                require(tick!=prior_tick,"Movement churn on the same native tick");
                steering.begin_attempt(tick);
                steering.accepted(input,yaw,3,0,now);
                prior_tick=tick;
                ++emitted;
            }
            require(emitted==(10000-8)/cadence+1,"Latest movement was skipped on a new tick");
            std::cout<<"PASS changing input at 8 ms samples and "<<cadence<<" ms native ticks: "
                     <<emitted<<" MOVE requests, previously 1250.\n";
        }
        for (float speed : {3.f, 6.f}) {
            steering={};
            unsigned emitted=0;
            for (uint64_t now=0; now<10000; now+=10) {
                const float x=speed*float(now)*.001f;
                if (steering.renew(FORWARD,0,x,0,true,now,unsigned(now/50))) {
                    steering.begin_attempt(unsigned(now/50));
                    steering.accepted(FORWARD,0,x+actor_orders::Steering::lead,0,now);
                    ++emitted;
                }
            }
            require(emitted>=18&&emitted<=42,"Held movement still restarts at the old 100 ms cadence");
            std::cout<<"PASS steering "<<speed<<" m/s: "<<emitted<<" MOVE requests in 10s, previous cadence 100.\n";
        }
        require(argc==1||argc==2,"Pass stock or reviewed");
        const std::string profile=argc==2 ? argv[1] : "stock";
        require(profile=="stock"||profile=="reviewed","Invalid engine profile");
        // A seat change writes a real Hello. Its scalar writer needs the
        // engine context, including the packet pointer at offset four.
        // The capture-only Writer100 stores a byte count there instead.
        NativeFixture100 fixture(profile=="reviewed"?engine170::bugfix_sha:EXPECTED_HASH,true);
        using P=NativeFixture100;
        DWORD bytes_before{};
        require(VirtualProtect(fixture.image,0x1580000,PAGE_EXECUTE_READWRITE,&bytes_before)!=0,
                "Cannot provide fixture-only native allocator");
        fixture.jump(0x8c2b0,reinterpret_cast<void*>(&allocate_spectator_list));
        // In this private image the unused body of the replaced allocator
        // also hosts the fixture unit's identity thunk. Production requires
        // an engine code address for each virtual identity method.
        constexpr unsigned fixture_identity = 0x8c2c0;
        fixture.jump(fixture_identity,reinterpret_cast<void*>(&unit_identity));
        fixture.jump(0xf04d0,reinterpret_cast<void*>(&free_spectator_list));
        DWORD ignored{};
        require(VirtualProtect(fixture.image,0x1580000,bytes_before,&ignored)!=0,"Restore native code protection");
        FlushInstructionCache(GetCurrentProcess(),fixture.image,0x1580000);

        std::vector<unsigned char> session(0x59700),held(0x68),host_held(0x68),overhead(0x200);
        std::vector<unsigned char> retained(0x1800);
        unsigned spectator_entry{};
        spectator_list=&spectator_entry;
        const auto battle=P::ptr(fixture.env),native_unit=P::ptr(fixture.actor_unit);
        const auto manager=P::ptr(fixture.manager),camera=P::ptr(fixture.camera);
        const auto foot=P::ptr(fixture.actor),other=P::ptr(fixture.peer);
        const auto player_table=P::ptr(session)+0x58ef4,observer=player_table+0xf8;
        const auto rts=P::ptr(overhead);
        unsigned identity[]{0,1};
        const uintptr_t id_vtable[]{base + fixture_identity};
        field<uintptr_t>(battle,0x28248)=P::ptr(session);
        field<uintptr_t>(battle,0x281e4)=reinterpret_cast<uintptr_t>(identity);
        field<uintptr_t>(native_unit,0x14)=battle;
        field<uintptr_t>(native_unit,0x10)=reinterpret_cast<uintptr_t>(id_vtable);
        field<unsigned>(player_table,0x7c0)=2;
        field<unsigned char>(player_table,0xf4)=1;
        field<unsigned char>(player_table,0xf5)=4;
        field<unsigned char>(observer,0xf4)=0x88;
        field<unsigned char>(observer,0xf5)=6;
        for(const auto player:{player_table,observer}){
            field<unsigned>(player,0x98)=1;
            field<uintptr_t>(player,0xa0)=P::ptr(held);
        }
        field<uintptr_t>(P::ptr(held),0x60)=native_unit;
        const auto retained_unit=P::ptr(retained);
        field<unsigned>(retained_unit,4)=8;
        field<uintptr_t>(retained_unit,0x10)=reinterpret_cast<uintptr_t>(id_vtable);
        field<uintptr_t>(retained_unit,0x14)=battle;
        field<uintptr_t>(retained_unit,0xf9c)=P::ptr(fixture.config);
        field<unsigned char>(retained_unit,0xeb0)=1;
        field<uintptr_t>(P::ptr(host_held),0x60)=retained_unit;
        field<uintptr_t>(manager,0)=base+0x15d26fc;
        field<uintptr_t>(manager,0x8cc)=rts;
        field<uintptr_t>(manager,0x8e4)=camera;
        field<uintptr_t>(manager,0x8f8)=P::ptr(fixture.view);
        field<uintptr_t>(rts,0)=base+0x15d1a74;
        field<unsigned char>(other,0xf0)=0;
        set_camera_pose(rts);
        set_camera_pose(manager);
        input_window=CreateWindowExW(0,L"STATIC",L"Owned possession entry fixture",WS_POPUP,0,0,64,64,
                                     nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        require(input_window!=nullptr,"Create a private hidden fixture window");
        original_toggle=reinterpret_cast<Toggle>(&fixture_camera);
        state->camera_callback_thread=GetCurrentThreadId();
        state->ready=1;
        unsigned trials=0;
        const auto attempt=[&](unsigned expected){
            possession_lease.release();
            InterlockedExchange(&network_actor_lease,0);
            possessed=0;
            field<uintptr_t>(manager,0x8e0)=rts;
            state->acquisition_error=99;
            state->heartbeat=GetTickCount64();state->mode=ARMED;state->acquire=1;
            const auto calls=camera_entries;
            enter_selected_soldier();
            require(state->acquisition_error==expected,
                    "Unexpected production acquisition result "+std::to_string(state->acquisition_error));
            if(!expected){
                require(camera_entries==calls+1&&state->mode==POSSESSED&&possessed==foot&&
                        network_actor_active()&&possession_lease.active&&!possession_lease.identity.mount,
                        "Authorized foot soldier did not acquire the possession camera and lease");
            }else{
                require(camera_entries==calls&&state->mode==IDLE&&!possession_lease.active,
                        "Rejected candidate changed the camera or retained a lease");
            }
            require(!field<unsigned>(P::ptr(fixture.queue)+4,QUEUE_CAPACITY),"F9 emitted an actor movement packet");
            ++trials;
        };
        field<unsigned>(foot,0x1c8)=91;
        for(unsigned repeat=0;repeat<12;++repeat){
            field<unsigned char>(battle,0x281e9)=0;
            field<uintptr_t>(battle,0x281e4)=reinterpret_cast<uintptr_t>(identity);
            field<unsigned>(player_table,0x9c)=1;
            field<unsigned>(observer,0x9c)=0;
            attempt(0); // An ordinary player with a locally controlled unit.
            field<unsigned>(player_table,0x9c)=0;
            field<unsigned>(observer,0x9c)=1;
            attempt(17); // The donor's native held-unit list no longer contains that unit.
            field<unsigned>(player_table,0x9c)=1;
            field<uintptr_t>(player_table,0xa0)=P::ptr(host_held);
            attempt(17); // Another owned unit never authorizes the donated one.
            fixture.units[0]=retained_unit;
            field<uintptr_t>(foot,0x214)=retained_unit;
            field<uintptr_t>(other,0x214)=retained_unit;
            attempt(0); // Host who gifted a unit can still enter a retained one.
            fixture.units[0]=native_unit;
            field<uintptr_t>(foot,0x214)=native_unit;
            field<uintptr_t>(other,0x214)=native_unit;
            field<unsigned>(player_table,0x9c)=0;
            field<uintptr_t>(player_table,0xa0)=P::ptr(held);
            field<unsigned char>(battle,0x281e9)=1;
            field<uintptr_t>(battle,0x281e4)=0; // Spectator lookup uses its own record.
            attempt(0);
            field<unsigned>(observer,0x9c)=0;
            attempt(17); // Spectating alone grants no unit control.
            field<unsigned>(observer,0x9c)=1;
            field<unsigned char>(observer,0xf4)=0x18;
            attempt(17); // Foreign/ordinary identity never substitutes for the special spectator.
            field<unsigned char>(observer,0xf4)=0x88;
            field<unsigned char>(player_table,0xf4)=0x99;
            field<unsigned char>(player_table,0xf5)=6;
            attempt(17); // Multiple spectator records are ambiguous in the private test.
            field<unsigned char>(player_table,0xf4)=1;
            field<unsigned char>(player_table,0xf5)=4;
            field<unsigned>(observer,0x9c)=2;
            attempt(17); // Invalid native list count is refused.
            field<unsigned>(observer,0x9c)=1;
            field<unsigned>(foot,0x1c8)=0;
            attempt(11); // Unmatched native movement still reserves ID zero.
            field<unsigned>(foot,0x1c8)=91;
            field<unsigned char>(foot,0xf0)=0;
            attempt(11);
            field<unsigned char>(foot,0xf0)=1;
        }
        require(spectator_allocations>=48,"Expected actual native spectator permission calls");

        // Exercise the native lookup separately from the production gate.
        // The stock function examines its own list, never the other player's.
        const auto native_permission = [&] {
            using Permission = bool(__thiscall*)(void*,void*);
            return reinterpret_cast<Permission>(base+0x11011c0)(
                reinterpret_cast<void*>(P::ptr(fixture.root)+0x10c),reinterpret_cast<void*>(native_unit));
        };
        unsigned checks=0;
        const auto seats = [&](unsigned expected_local,unsigned expected_holder) {
            unsigned local=42,owner=42;
            const auto have_local=network_authority181::local_slot(battle,local);
            const auto have_owner=network_authority181::holder(battle,native_unit,owner);
            require(have_local==(expected_local!=UINT_MAX)&&local==expected_local,
                    "Wrong local seat or stale result at case "+std::to_string(checks));
            require(have_owner==(expected_holder!=UINT_MAX)&&owner==expected_holder,
                    "Wrong unit holder or stale result at case "+std::to_string(checks));
            ++checks;
        };
        const auto revoke = [&](bool allow_hello=false) {
            require(network_actor_active()&&possession_lease.active,"Missing active network lease");
            network_actor_stream.generation=possession_lease.generation;
            network_actor_stream.moving=true;
            state->input=FORWARD;
            network_actor_frame(input_window);
            auto& queued=field<unsigned>(P::ptr(fixture.queue)+4,QUEUE_CAPACITY);
            if(allow_hello){
                require(queued&&state->order_error!=191,"Missing native Hello during seat change");
                // The new transport may announce itself without a camera,
                // but no control, movement or stop from the old lease.
                coop181::Action only{};
                require(coop181::parse(fixture.queue.data()+4,queued,only)&&only.size()==queued&&
                        only.kind==coop181::Kind::Hello&&only.slot==0,"Seat change sent gameplay");
                queued=0;
            }
            require(!network_actor_active()&&!possession_lease.active&&state->mode==IDLE&&!possessed&&
                    !state->input&&!network_actor_stream.moving&&!field<unsigned>(P::ptr(fixture.queue)+4,QUEUE_CAPACITY),
                    "Lost authority kept issuing orders, sent a foreign HALT or retained the lease");
        };

        field<unsigned>(player_table,0x9c)=1;
        seats(1,UINT_MAX);
        require(native_permission(),"Expected the spectator's native list to contain the contested unit");
        attempt(17);
        field<unsigned char>(battle,0x281e9)=0;
        field<uintptr_t>(battle,0x281e4)=reinterpret_cast<uintptr_t>(identity);
        seats(0,UINT_MAX);
        require(native_permission(),"Expected the donor's native list to contain the contested unit");
        attempt(17);
        field<unsigned>(observer,0x9c)=0;
        seats(0,0);
        attempt(0);
        field<unsigned>(observer,0x9c)=1;
        revoke(); // Gift in progress. No last command from the donor.
        field<unsigned>(player_table,0x9c)=0;
        seats(0,1);
        require(!native_permission(),"Donor retained native authority after gifting");
        attempt(17);
        field<unsigned char>(battle,0x281e9)=1;
        field<uintptr_t>(battle,0x281e4)=0;
        seats(1,1);
        attempt(0);
        field<unsigned>(observer,0x9c)=0;
        field<unsigned>(player_table,0x9c)=1;
        seats(1,0);
        revoke(); // Returned units are no longer controlled by the spectator.

        // Ordinary campaign seats use both nibbles. Use opposing sides with
        // identical low nibbles and let either roster position hold the unit.
        field<unsigned char>(battle,0x281e9)=0;
        field<uintptr_t>(battle,0x281e4)=reinterpret_cast<uintptr_t>(identity);
        identity[0]=1;identity[1]=2;
        for(unsigned own=0;own<2;++own){
            const auto local=own?observer:player_table;
            const auto other_slot=own?player_table:observer;
            field<unsigned char>(local,0xf4)=0x12;
            field<unsigned char>(other_slot,0xf4)=0x02;
            field<unsigned char>(local,0xf5)=6;
            field<unsigned char>(other_slot,0xf5)=6;
            field<unsigned>(local,0x9c)=1;
            field<unsigned>(other_slot,0x9c)=1;
            field<uintptr_t>(local,0xa0)=P::ptr(held);
            field<uintptr_t>(other_slot,0xa0)=P::ptr(host_held);
            seats(own,own);
            require(native_permission(),"Original permission rejected the opposing side or reordered seat");
            attempt(0);
            identity[0]=0;
            seats(1-own,own);
            require(!native_permission(),"The other side inherited the opposing unit");
            revoke();
            attempt(17);
            identity[0]=1;
            field<unsigned char>(other_slot,0xf4)=0x12;
            seats(UINT_MAX,own);
            attempt(17);
            field<unsigned char>(other_slot,0xf4)=0x02;
        }

        // Joining, missing or disabled seats, and invalid rosters fail closed.
        field<uintptr_t>(battle,0x281e4)=0;
        seats(UINT_MAX,1);attempt(17);
        field<uintptr_t>(battle,0x281e4)=reinterpret_cast<uintptr_t>(identity);
        identity[0]=16;seats(UINT_MAX,1);attempt(17);identity[0]=1;
        identity[1]=16;seats(UINT_MAX,1);attempt(17);identity[1]=2;
        field<unsigned char>(observer,0xf5)=0x16;
        seats(UINT_MAX,UINT_MAX);attempt(17);
        field<unsigned char>(observer,0xf5)=6;
        field<unsigned>(player_table,0x7c0)=0;
        seats(UINT_MAX,UINT_MAX);attempt(17);
        field<unsigned>(player_table,0x7c0)=9;
        seats(UINT_MAX,UINT_MAX);attempt(17);
        field<unsigned>(player_table,0x7c0)=2;
        field<uintptr_t>(player_table,0xa0)=0;
        seats(1,UINT_MAX);attempt(17);
        field<uintptr_t>(player_table,0xa0)=P::ptr(host_held);
        field<unsigned>(player_table,0x98)=4097;
        seats(1,UINT_MAX);attempt(17);
        field<unsigned>(player_table,0x98)=1;
        field<unsigned char>(battle,0x28254)=1;
        seats(UINT_MAX,UINT_MAX);attempt(17);
        field<unsigned char>(battle,0x28254)=0;
        field<unsigned>(native_unit,4)=UINT_MAX;
        seats(1,UINT_MAX);attempt(17);
        field<unsigned>(native_unit,4)=7;
        field<uintptr_t>(native_unit,0x14)=0;
        seats(1,UINT_MAX);attempt(17);
        field<uintptr_t>(native_unit,0x14)=battle;
        const uintptr_t foreign_vtable[]{reinterpret_cast<uintptr_t>(&unit_identity)};
        field<uintptr_t>(native_unit,0x10)=reinterpret_cast<uintptr_t>(foreign_vtable);
        seats(1,UINT_MAX);attempt(17);
        field<uintptr_t>(native_unit,0x10)=reinterpret_cast<uintptr_t>(id_vtable);
        // The native held identity, not an object address, is authoritative.
        // A distinct wrapper with a duplicate id still makes a gift ambiguous.
        field<unsigned>(retained_unit,4)=7;
        seats(1,UINT_MAX);attempt(17);
        field<unsigned>(retained_unit,4)=8;
        field<uintptr_t>(P::ptr(host_held),0x60)=0;
        field<uintptr_t>(P::ptr(host_held),0x64)=retained_unit;
        field<uintptr_t>(retained_unit,0x1e0)=reinterpret_cast<uintptr_t>(id_vtable);
        field<unsigned>(retained_unit,0x1d4)=8;
        seats(1,1);attempt(0); // f332a0's alternate held-id representation.
        field<unsigned>(retained_unit,0x1d4)=7;
        seats(1,UINT_MAX);revoke();
        field<uintptr_t>(P::ptr(host_held),0x64)=0;
        field<uintptr_t>(P::ptr(host_held),0x60)=retained_unit;
        const auto last_seat=player_table+7*0xf8;
        field<unsigned>(player_table,0x7c0)=8;
        std::memcpy(reinterpret_cast<void*>(last_seat),reinterpret_cast<const void*>(observer),0xf8);
        field<unsigned char>(observer,0xf5)=0;
        field<unsigned>(observer,0x9c)=UINT_MAX; // Inactive slots are ignored by f14e30.
        seats(7,7);attempt(0);
        field<unsigned>(last_seat,0x9c)=0;
        seats(7,UINT_MAX);revoke();
        field<unsigned>(player_table,0x7c0)=2;
        field<unsigned char>(observer,0xf5)=6;
        field<unsigned>(observer,0x9c)=1;
        seats(1,1);attempt(0);
        field<uintptr_t>(battle,0x28248)=0;
        seats(UINT_MAX,UINT_MAX);revoke();
        field<uintptr_t>(battle,0x28248)=P::ptr(session);
        seats(1,1);attempt(0);
        // A native actor serial may be zero when the registry uses a
        // different empty key. Only the paired protocol can express that ID.
        const auto common=P::ptr(fixture.common);
        uintptr_t registry[0x54/4]{},entries[]{0,foot,UINT_MAX,0};
        registry[0x48/4]=uintptr_t(entries);registry[0x4c/4]=2;registry[0x50/4]=UINT_MAX;
        field<uintptr_t>(common,0xe0)=uintptr_t(registry);
        unsigned local_connection=161;
        field<unsigned>(player_table,8)=160;
        field<unsigned>(observer,8)=local_connection;
        field<uintptr_t>(P::ptr(session),0x2be50)=uintptr_t(&local_connection);
        field<unsigned>(foot,0x1c8)=0;
        attempt(11);
        network181::session={battle,P::ptr(session),common};
        network181::group.advance(51,3,181);
        for(unsigned serial:{1u,2u})for(unsigned slot:{0u,1u}){
            coop181::Action hello{};
            hello.kind=coop181::Kind::Hello;hello.slot=slot;hello.nonce=11+slot;
            hello.tick=51;hello.build=181;hello.serial=serial;hello.cohort=network181::group.digest;
            hello.count=2;hello.data[0]=coop181::version;hello.data[1]=3;
            network181::receive(slot,hello);
        }
        network181::publish();
        unsigned local_slot{};
        require(network181::paired(battle)&&network_authority181::transport_slot(battle,local_slot)&&
                local_slot==1&&coop_native_route::actor_from_id(common,0)==foot,
                "Zero actor missing from acknowledged native session");
        attempt(0);
        require(possession_lease.identity.actor_id==0,"Network acquisition rewrote native serial zero");
        require(network_owner181(),"Matching paired role lost camera authority");
        // The multiplayer detour forwards idle soldiers to the game, so neither
        // solo prepare() nor a first-person matrix is available to drain release.
        // Keep the native slot/permission and production window entry path here.
        const auto saved_thread=state->window_thread;
        foreground178=input_window;
        native_window_proc=&DefWindowProcW;
        state->window_thread=GetCurrentThreadId();
        const auto leave190=[&](){
            require(network_owner181()&&native_permission(),"Missing guest ownership before return");
            state->heartbeat=GetTickCount64();
            InterlockedExchange(&state->release,1);
            network_idle190(input_window,GetTickCount64());
            require(state->release&&network_actor_active()&&possessed,"Idle drain stole an active release");
            network_actor_frame(input_window);
            require(!state->release&&state->mode==IDLE&&!network_actor_active()&&!possessed,
                    "Active guest failed to return to RTS");
            field<uintptr_t>(manager,0x8e0)=rts;
            fixture.clear_queue();
        };
        const auto post190=[&](){
            state->heartbeat=GetTickCount64();
            weapon_window_proc(input_window,WM_KEYDOWN,VK_F9,0);
            post_possession_entry182(GetCurrentThreadId());
            MSG message{};
            require(state->mode==ARMED && state->acquire && entry_pending &&
                    PeekMessageW(&message,input_window,ENTER_SOLDIER_MESSAGE,ENTER_SOLDIER_MESSAGE,PM_REMOVE),
                    "Fresh guest press did not post entry");
            return message;
        };
        const auto apply190=[&](const MSG& msg){
            weapon_window_proc(input_window,msg.message,msg.wParam,msg.lParam);
        };
        const auto entered190=[&](){
            require(!state->acquire&&!state->release&&network_actor_active()&&state->mode==POSSESSED&&
                    possessed==foot&&network_owner181()&&!entry_pending,"Guest failed to re-enter the selected unit");
            fixture.clear_queue();
        };
        for(bool spectator:{false,true}){
            field<unsigned char>(battle,0x281e9)=spectator?1:0;
            field<unsigned char>(observer,0xf4)=spectator?0x88:0x12;
            field<uintptr_t>(battle,0x281e4)=spectator?0:reinterpret_cast<uintptr_t>(identity);
            field<unsigned char>(player_table,0xf4)=0x02;
            for(unsigned key:{0u,unsigned(VK_F10),unsigned(VK_ESCAPE),unsigned(VK_INSERT),unsigned(WM_KILLFOCUS)}){
                leave190();
                if(key==WM_KILLFOCUS)weapon_window_proc(input_window,WM_KILLFOCUS,0,0);
                else if(key)weapon_window_proc(input_window,WM_KEYDOWN,key,0);
                require(bool(state->release)==bool(key),"Fixture cancellation key not observed");
                network_actor_frame(input_window);
                apply190(post190());entered190();
            }
            leave190();
            state->release=1; // A second release arrived after returning to RTS.
            network_actor_stream.moving=true;
            network_idle190(input_window,GetTickCount64());
            require(state->release,"An unsent stop was discarded");
            network_actor_stream={};
            state->camera_callback_thread=0;state->camera_input_thread=0;
            request_possession();
            require(state->mode==ARMED&&state->acquire&&!state->release,"Fresh Deck request blocked");
            InterlockedExchange(&entry_attempted,1);
            deck_entry_dispatch181=GetCurrentThreadId();enter_selected_soldier();deck_entry_dispatch181=0;
            entered190();
            leave190();
            request_possession();
            post_possession_entry182(GetCurrentThreadId());
            require(state->mode==ARMED&&!entry_pending,"Unverified camera entered");
            const auto began=entry_scope190.began;
            network_idle190(input_window,began+1499);
            require(state->mode==ARMED,"Transient camera absence cancelled too early");
            network_idle190(input_window,began+1500);
            require(state->mode==IDLE&&!state->acquire&&state->acquisition_error==181,"Orphaned camera request latched");
            state->camera_input_thread=GetCurrentThreadId();
            apply190(post190());entered190();
            leave190();
            const auto cancelled=post190();
            weapon_window_proc(input_window,WM_KEYDOWN,VK_ESCAPE,0);
            network_actor_frame(input_window);
            require(!state->release&&!state->acquire&&state->mode==IDLE&&!entry_pending,
                    "Cancelled entry survived in overhead");
            const auto next=post190();
            apply190(cancelled);
            require(state->mode==ARMED&&entry_pending&&!possessed,"Old delivery consumed a new press");
            apply190(next);entered190();
            leave190();
            const auto orphan=post190();
            entry_scope190.battle={}; // Press queued before the provider was published.
            network_idle190(input_window,GetTickCount64());
            require(state->mode==IDLE&&!entry_pending&&!state->acquire,"No-session request blocked a new battle");
            apply190(orphan);
            require(!possessed,"Menu key became a first entry");
            const auto stale=post190();
            field<uintptr_t>(battle,0x28248)=0;
            apply190(stale);
            require(state->mode==IDLE&&!possessed&&state->acquisition_error==181,"Entry crossed sessions");
            field<uintptr_t>(battle,0x28248)=P::ptr(session);
            apply190(post190());entered190();
            leave190();
            const auto transferred=post190();
            field<unsigned>(observer,0x9c)=0;
            apply190(transferred);
            require(state->mode==IDLE&&!possessed&&state->acquisition_error==17,"Retired gift authorized entry");
            field<unsigned>(observer,0x9c)=1;
            apply190(post190());entered190();
        }
        // A co-op guest may start as a spectator and receive several units
        // before seeing a soldier camera or camera input. Select only one
        // gifted formation. Exercise both hotkeys and both held-list orders.
        std::vector<unsigned char> gifts(2*0x68);
        const auto both=P::ptr(gifts);
        const auto group=field<uintptr_t>(field<uintptr_t>(battle,0x2826c),0x4a8)+0xb0;
        unsigned first_entries=0;
        for(bool reversed:{false,true})for(unsigned key:{unsigned(VK_F9),unsigned(VK_CAPITAL)}){
            leave190();
            field<unsigned>(player_table,0x9c)=0;
            field<unsigned>(observer,0x98)=field<unsigned>(observer,0x9c)=2;
            field<uintptr_t>(observer,0xa0)=both;
            field<uintptr_t>(both,reversed?0xc8:0x60)=native_unit;
            field<uintptr_t>(both,reversed?0x60:0xc8)=retained_unit;
            state->camera_input_thread=state->camera_callback_thread=0;
            state->heartbeat=GetTickCount64();
            weapon_window_proc(input_window,WM_KEYDOWN,key,0);
            require(state->mode==ARMED&&state->acquire&&!entry_pending,"First guest key was blocked");
            land_camera193::observe(camera);
            require(!state->camera_callback_thread,"Foreign camera established land affinity");
            for(unsigned units:{0u,1u}){
                field<unsigned>(group,0x14)=units;
                field<unsigned>(group,0x2c)=field<unsigned>(group,0x28)=1;
                land_camera193::observe(rts);
                require(!single_land193(group)&&!state->camera_callback_thread,"Ship selection established land affinity");
            }
            field<unsigned>(group,0x2c)=field<unsigned>(group,0x28)=0;
            field<unsigned>(group,0x14)=2;
            land_camera193::observe(rts);
            field<unsigned>(group,0x14)=1;
            require(!state->camera_callback_thread,"Multiple selections established land affinity");
            ++camera_callback_depth;
            land_camera193::observe(rts);
            --camera_callback_depth;
            require(!state->camera_callback_thread,"Nested camera established land affinity");
            state->camera_input_thread=GetCurrentThreadId()+1;
            land_camera193::observe(rts);
            state->camera_input_thread=0;
            require(!state->camera_callback_thread,"Conflicting camera owner ignored");
            land_camera193::observe(rts);
            require(state->camera_callback_thread==GetCurrentThreadId()&&!possessed&&!entry_pending,
                    "Gifted guest did not recognize the first ordinary overhead frame");
            post_possession_entry182(GetCurrentThreadId());
            MSG message{};
            require(entry_pending&&PeekMessageW(&message,input_window,ENTER_SOLDIER_MESSAGE,
                    ENTER_SOLDIER_MESSAGE,PM_REMOVE),"First guest key did not reach the camera");
            apply190(message);entered190();
            ++first_entries;
        }
        field<unsigned>(player_table,0x9c)=1;
        field<unsigned>(observer,0x98)=field<unsigned>(observer,0x9c)=1;
        field<uintptr_t>(observer,0xa0)=P::ptr(held);
        std::cout<<"PASS "<<first_entries<<" first gifted entries from overhead, F9 and Caps, "
                 <<"two held units in either order and 16 rejected camera observations.\n";
        // Drive the real command handler without flushing to the game.
        // Inspect the handoff after each message, as a fast writer would.
        const auto old_window=commander76::input_window;
        commander76::input_window=nullptr;
        const auto prior=commander76::exchange.wanted();
        const auto prior_info=commander76::exchange.state();
        commander76::exchange.enter({battle,common,0,native_unit,7});
        const auto granted=commander76::exchange.wanted();
        commander76::State delegated{};
        delegated.available=delegated.possessed=delegated.formation=delegated.network181=true;
        delegated.generation=granted.generation;
        commander76::exchange.publish(delegated);
        unsigned calls=0,events=0;
        const auto deliver190=[&](unsigned message,WPARAM key,LPARAM flags=0){
            require(commander_window76(input_window,message,key,flags),"Commander event not consumed");
            ++events;
            const auto changes=commander76::exchange.receive(granted.generation);
            calls+=changes.after.count;
        };
        for(unsigned order:{'Q','E','Z','C'}){
            commander_input76.count=0;
            deliver190(WM_KEYDOWN,order);
            deliver190(WM_KEYDOWN,order,1L<<30);
            for(unsigned i=0;i<80;++i)deliver190(WM_MOUSEMOVE,1,0);
            deliver190(WM_KEYUP,order);
            require(commander_input76.count==3&&
                    commander_input76.pending[1].message==WM_MOUSEMOVE&&
                    commander_input76.pending[2].message==WM_KEYUP,"Lost placement or key-up");
        }
        commander_input76.count=0;
        commander76::input_window=old_window;
        commander76::exchange.leave();
        if(prior.generation){
            commander76::exchange.enter(prior);
            auto restored=prior_info;restored.generation=commander76::exchange.wanted().generation;
            commander76::exchange.publish(restored);
        }
        std::cout<<"Commander placement "<<events<<" events, "<<calls<<" recall requests.\n";
        require(events==332&&calls==4,"Commander placement repeated recall");
        field<unsigned char>(battle,0x281e9)=0;
        field<unsigned char>(observer,0xf4)=0x12;
        field<uintptr_t>(battle,0x281e4)=reinterpret_cast<uintptr_t>(identity);
        state->camera_input_thread=0;state->camera_callback_thread=GetCurrentThreadId();
        state->window_thread=saved_thread;
        foreground178=nullptr;native_window_proc=nullptr;
        std::cout<<"PASS ordinary and gifted guest RTS reentry, no matrix, active release, pending stop, "
                 <<"stale session, lost gift, Deck window entry, cancellation and timer.\n";

        local_connection=160;
        require(!network_owner181()&&native_permission(),"A role and transport mismatch retained control");
        revoke(true);
        attempt(17);
        local_connection=161;
        attempt(0);
        field<uintptr_t>(P::ptr(session),0x2be50)=0;
        require(!network_owner181()&&native_permission(),"Missing transport retained a paired camera");
        revoke();
        attempt(17);
        field<uintptr_t>(P::ptr(session),0x2be50)=uintptr_t(&local_connection);
        attempt(0);
        network181::reset();
        attempt(11);
        verify_transport181(battle);
        require(spectator_releases==spectator_allocations,"Native spectator lookup leaked its temporary list");
        std::cout<<"PASS "<<checks<<" roster cases, opposing seats, gift overlap, return and active lease revocation.\n";
        DestroyWindow(input_window);
        input_window=nullptr;
        std::cout<<"PASS "<<trials<<" actual " << profile << " production entry cases; native permission, "
                 <<"spectator selection and donor checks used. Camera construction is a private fixture provider.\n";
        return 0;
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
