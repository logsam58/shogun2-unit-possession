// Exercise the production window writer and command tick across two isolated
// campaign clients. The transport provider relays the exact bytes, including
// a trailing regular order, and supplies the sender's native connection tag.
#define DELIVERY181_ENTRY previous_delivery181
#include "verify_network_delivery181.cpp"
#undef DELIVERY181_ENTRY

namespace link_fixture181 {
using namespace delivery181;
static GeneralSources181 influence;
static unsigned arrival_samples{},general_samples{};
static void __fastcall observe_influence(void*,void*){influence=shared_generals181;}
struct Client:Campaign {
    network181::Snapshot view{};
    network181::Sender writer{};
    network181::Audit proof{};
    unsigned epoch{},local{},identity[2]{},build_tag{1234},self{};
    Bytes queue=Bytes(QUEUE_CAPACITY+8);
    unsigned& size(){return field<unsigned>(P::ptr(queue),4+QUEUE_CAPACITY);}
    Client(unsigned seat,bool copied):Campaign(copied),local(seat){
        field<unsigned>(roster(),0x7c0)=2;
        field<unsigned char>(roster(),0xf4)=1;
        field<unsigned char>(roster()+0xf8,0xf4)=0x10;
        identity[0]=seat;identity[1]=1-seat;self=connection(seat);
        field<uintptr_t>(battle.session,0x2be50)=uintptr_t(&self);
        field<uintptr_t>(battle.environment,0x281e4)=uintptr_t(identity);
        field<uintptr_t>(battle.environment,0x28048)=P::ptr(queue);
        field<unsigned char>(P::ptr(formation),0xeb0)=1;
        field<uintptr_t>(P::ptr(formation),0xf9c)=P::ptr(config);
        // A real first soldier has native serial zero. This registry uses
        // UINT_MAX as its empty sentinel, as opposed to an empty key 0.
        field<unsigned>(P::ptr(human),0x1c8)=actor_index[0]=0;
        actor_registry[0x50/4]=UINT_MAX;
        fingerprint=coop181::mix(coop181::mix(build,commander76::update_operations?1:0),build_tag);
    }
    Bytes opponent=Bytes(0x800),army=Bytes(0x1800),other_held=Bytes(0x68),mount=Bytes(0x800);
    uintptr_t rider{};unsigned side_a[6]{},side_b[6]{};
    void second_unit(bool allies,bool riding){
        const auto person=P::ptr(opponent),u=P::ptr(army),horse=P::ptr(mount);
        rider=person;
        if(allies){
            field<unsigned char>(roster()+0xf8,0xf4)=2;
            if(local){identity[0]=0;identity[1]=2;}
        }
        side_b[4]=allies?0:1;
        field<uintptr_t>(P::ptr(human),0x44)=uintptr_t(side_a);
        field<unsigned>(u,4)=101;field<uintptr_t>(u,0x10)=uintptr_t(vtable);
        field<uintptr_t>(u,0x14)=battle.environment;
        field<unsigned char>(u,0xeb0)=1;field<uintptr_t>(u,0xf9c)=P::ptr(config);
        field<unsigned>(roster()+0xf8,0x9c)=1;
        field<uintptr_t>(roster()+0xf8,0xa0)=P::ptr(other_held);
        field<uintptr_t>(P::ptr(other_held),0x60)=u;
        for(auto entity:{person,horse}){
            field<uintptr_t>(entity,0)=base+(entity==horse?0x15e8524:0x15dfec8);
            field<uintptr_t>(entity,0x28)=battle.environment;field<uintptr_t>(entity,0x214)=u;
            field<uintptr_t>(entity,0x20c)=P::ptr(config);field<uintptr_t>(entity,0x44)=uintptr_t(side_b);
            field<unsigned char>(entity,0xf0)=1;
            const unsigned id=field<unsigned>(entity,0x1c8)=entity==horse?42:41;
            actor_index[id%4*2]=id;actor_index[id%4*2+1]=entity;
        }
        if(riding){
            field<uintptr_t>(person,0x210)=horse;
            field<unsigned>(horse,0x6cc)=1;field<uintptr_t>(horse,0x6d0)=uintptr_t(&rider);
        }
    }
    void select(){
        field<uintptr_t>(field<uintptr_t>(base,0x1bc8180),0x110)=battle.environment;
        network181::epoch=epoch;network181::published=view;network181::sender=writer;
        network181::travel189=travel;
        network181::index_subjects189(view.world);
        bool any=false;
        for(const auto& row:view.world.players)any|=row.person!=0;
        InterlockedExchange(&network181::has_players,any?1:0);
        network181::audit=proof;network181::input={};
        network181::qte_signature=LONG(build_tag);
        network181::session=previous;network181::group=actual;network181::active=world;
    }
    void formation_checks(){
        // Use the actual native aggregate. A moving AI peer would still block
        // the unit. Cover the mounted body and rider from either camera.
        select();
        using F=command100::Feedback;
        command100::Status msg{};
        msg.tick=1000;
        msg.lease=world.players[local].lease.generation;
        msg.actor=world.players[local].lease.actor;
        msg.unit=world.players[local].lease.unit;
        network181::heading(battle.environment,msg);
        require(msg.feedback==unsigned(F::Linked181),"Failed to display the link");
        msg.tick=msg.feedback_until;++msg.lease;
        network181::heading(battle.environment,msg);
        require(msg.feedback==unsigned(F::Waiting181),"Stale actor displayed as linked");
        msg.feedback=unsigned(F::Stopped);
        network181::heading(battle.environment,msg);
        require(msg.feedback==unsigned(F::Stopped),"Link displaced valid order feedback");
        msg.tick=msg.feedback_until;
        network181::published.world={};
        network181::published.different=1;
        network181::heading(battle.environment,msg);
        require(msg.feedback==unsigned(F::Mismatch181),"Different build ignored");
        select();
        const auto& a=world.players[1];
        const auto person=a.person,body=a.locomotion,source=a.formation;
        Bytes view=Bytes(0x40),ring=Bytes(0x40),shape=Bytes(0x800),peer=Bytes(0x800);
        const auto rider_unit=P::ptr(formation),other=P::ptr(peer);
        uintptr_t members[]{body,other};
        field<unsigned>(P::ptr(view),0x18)=2;
        field<uintptr_t>(P::ptr(view),0x1c)=uintptr_t(members);
        field<unsigned char>(body,0x384)=1;
        const auto arrived=reinterpret_cast<FormationArrival129>(base+0x14ef80);
        require(formation_owned129(person)&&formation_owned129(body)&&arrived(view.data()),
                "Shared soldier held the unit's arrival open");
        field<unsigned char>(other,0x384)=1;
        require(!formation_owned129(other)&&!arrived(view.data()),"Ignored another unfinished unit member");
        field<unsigned char>(other,0x384)=0;
        ++arrival_samples;
        const auto role=field<uintptr_t>(person,0);
        field<uintptr_t>(person,0)=base+0x15dbd68;
        field<uintptr_t>(P::ptr(ring),0)=base+0x15d352c;
        field<uintptr_t>(P::ptr(ring),0x1c)=source;
        const auto previous=field<uintptr_t>(rider_unit,0xb9c);
        field<uintptr_t>(rider_unit,0xb9c)=P::ptr(shape);
        // Real formations have a nonzero rectangle. Its nearest edge is
        // the corner (3,4) and the general at (15,20) is 20 metres away.
        field<float>(P::ptr(shape),0x650)=6.f;field<float>(P::ptr(shape),0x654)=8.f;
        field<float>(P::ptr(shape),0x658)=field<float>(P::ptr(shape),0x664)=1.f;
        field<float>(body,0x48)=15.f;field<float>(body,0x50)=20.f;
        auto verify=[&](bool expected){
            float x{},z{};
            require(possessed_general_ring67(P::ptr(ring),x,z)==expected &&
                    (!expected || (x==15.f&&z==20.f)),"Wrong shared general ring");
            uintptr_t context[]{battle.environment,rider_unit};
            auto before=original_general_morale67;
            original_general_morale67=reinterpret_cast<GeneralMoraleScan67>(&observe_influence);
            scan_general_morale67(context,nullptr);
            original_general_morale67=before;
            require(!shared_generals181.count && influence.count==unsigned(expected) &&
                    (!expected || (influence.items[0].source==source && influence.items[0].receiver==rider_unit &&
                     std::abs(influence.items[0].distance-20.f)<.001f)),"Stale or incorrect general influence "+std::to_string(expected)+" actual count "+std::to_string(influence.count)+
                    " distance "+std::to_string(influence.items[0].distance)+" native prior count "+std::to_string(shared_generals181.count));
            ++general_samples;
        };
        verify(true);
        auto& held_count=field<unsigned>(roster()+0xf8,0x9c);
        held_count=0;
        require(!formation_owned129(body)&&!arrived(view.data()),"Transfer retained arrival exemption");
        verify(false);
        held_count=1;
        ++field<unsigned>(body,0x1c8);
        require(!formation_owned129(body)&&!arrived(view.data()),"Recycled actor retained arrival exemption");
        verify(false);
        --field<unsigned>(body,0x1c8);
        verify(true);
        field<unsigned char>(body,0x384)=0;
        field<uintptr_t>(person,0)=role;
        field<float>(body,0x48)=field<float>(body,0x50)=0;
        field<uintptr_t>(rider_unit,0xb9c)=previous;
    }
    void step(unsigned tick,const std::vector<Envelope>& batch){
        select();receive(tick,3,batch,Campaign::tick);
        view=network181::read();epoch=network181::epoch;proof=network181::audit;
        require(view.battle==battle && view.tick==tick,"Did not enter native command tick");
    }
    void camera(unsigned generation,bool other=false){
        select();environment=battle.environment;possessed=P::ptr(human);unit=P::ptr(formation);
        auto& id=possession_lease.identity;
        id.environment=environment;id.common=battle.common;id.unit=unit;id.actor=possessed;
        id.unit_id=100;id.actor_id=0;id.mount=0;id.mount_id=0;
        if(other){
            id.unit_id=101;id.actor_id=41;id.actor=possessed=P::ptr(opponent);id.unit=unit=P::ptr(army);
            id.mount=field<uintptr_t>(possessed,0x210);id.mount_id=id.mount?42u:0u;
        }
        possession_lease.active=true;possession_lease.generation=generation;
        state->mode=POSSESSED;state->actor_id=id.actor_id;state->unit_id=id.unit_id;
        state->lease_generation=generation;state->follow=state->aiming=0;
        state->yaw=.2f;state->pitch=.1f;network_actor_lease=1;
        network_session181=battle.session;network_slot181=local;
    }
    void offer(){
        select();
        // Either player can be in the ordinary RTS camera.
        network_actor_lease=0;possession_lease.active=false;
        network181::hello();
        writer=network181::sender;
    }
    Envelope take(unsigned n){
        writer=network181::sender;
        const auto length=size();
        Actions list;
        const bool valid=coop181::visit(queue.data()+4,length,[&](const Action& a){
            require(a.slot==local && a.build==view.build,"Wrong local role or binary");
            list.push_back(a);
        });
        require(valid && list.size()==n,"Window input mismatch on seat "+std::to_string(local)+
            " tick "+std::to_string(view.tick)+" expected "+std::to_string(n)+" got "+std::to_string(list.size()));
        const auto env=encode(local,list,!local);
        require(!std::memcmp(queue.data()+4,env.raw.data()+3,length),"Queued bytes differ on wire");
        size()=0;return env;
    }
};
struct Pair {
    Client a{0,false},b{1,true};
    unsigned now{},checks{};
    coop_trace::Tape tape{};
    Pair(){tape.network=1;}
    void both(const std::vector<Envelope>& frames,unsigned gap=1){
        now+=gap;
        a.step(now,frames);b.step(now,frames);
        require(a.proof.digest==b.proof.digest && a.proof.admitted==b.proof.admitted &&
                a.actual.digest==b.actual.digest && bool(a.world)==bool(b.world),"Unequal ordered input");
        const auto sample=b.proof.sample();
        tape.add(0,sample,now);
        ++checks;
    }
    void idle(unsigned gap=1){both({encode(1,{},false)},gap);}
    void handshake(){
        for(unsigned pass:{0u,1u}){
            a.offer();auto host=a.take(1);
            b.offer();auto guest=b.take(1);
            both({guest,host});
            require(bool(a.world)==bool(pass),"Offer echo agreement failed");
        }
        require(a.world.cohort && a.world.mask==3 && !a.world.find(0,100),"Wrong initial agreement");
    }
    void assert_actor(unsigned seat,unsigned generation,unsigned controls){
        for(auto* client:{&a,&b}){
            const auto* actor=client->world.find(0,100);
            require(actor && actor==client->world.players+seat && actor->person==P::ptr(client->human) &&
                    actor->lease.generation==generation && actor->controls==controls,"Owner or motion mismatch");
        }
    }
    void simultaneous(bool allies,bool riding){
        for(auto* c:{&a,&b})c->second_unit(allies,riding);
        idle();handshake();
        auto enter=[&](Client& client,unsigned movement,unsigned generation){
            client.camera(generation,client.local!=0);
            const auto opponent=client.local?P::ptr(client.human):P::ptr(riding?client.mount:client.opponent);
            const auto aimed=melee_identity174(opponent);
            require(bool(aimed.words[0])==!allies,"Crosshair accepted ally or lost an opponent");
            const auto when=GetTickCount64();
            attack_press174.publish(generation,state->actor_id,state->unit_id,when,aimed);
            attack_press174.press(generation,state->actor_id,state->unit_id,when);
            network181::outgoing(false,movement);
            return client.take(allies?2:3);
        };
        auto left=enter(a,FORWARD,21);
        auto right=enter(b,BACKWARD,22);
        both({right,left});
        assert_actor(0,21,FORWARD);
        for(auto* c:{&a,&b}){
            auto first=c->world.find(0,100),second=c->world.find(41,101);
            const auto enemy=P::ptr(riding?c->mount:c->opponent);
            require(first && second && second->person==P::ptr(c->opponent) && second->locomotion==enemy &&
                    second->lease.generation==22 && second->controls==BACKWARD && second->lease.mounted()==riding,
                    "Simultaneous ownership or movement lost");
            require(first->target_body==(allies?0:enemy) && second->target_body==(allies?0:P::ptr(c->human)),
                    "A click reached the wrong player or allied unit");
            c->formation_checks();
            coop_trace::Event sample{};
            c->select();
            require(network181::Audit::participant(0,sample) && sample.value[1]==0 && sample.value[2]==100 &&
                    network181::Audit::participant(1,sample) && sample.value[1]==41 && sample.value[2]==101 &&
                    sample.value[4]==unsigned(riding),"Participant diagnostics missed a commanded soldier");
        }
        a.camera(21);
        require(network181::release(),"First player failed to release");
        auto exit=a.take(1);
        b.camera(22,true);network181::outgoing(false,FORWARD);
        both({exit,b.take(1)});
        for(auto* c:{&a,&b})require(!c->world.players[0].person && c->world.players[1].controls==FORWARD,
                                    "Partner's release interrupted the other seat");
        b.camera(22,true);
        require(network181::release(),"Partner failed to release");
        both({b.take(1)});
        require(!a.world.players[1].person && !b.world.players[1].person,"Leaked second possession");
        for(auto* c:{&a,&b}){
            c->select();
            require(!formation_owned129(P::ptr(c->opponent)),"Exit retained second arrival exemption");
        }
    }
    // Two distinct waits for manual control from an anonymized campaign.
    // Hold the echo until all calls have been made. Mouse poll frequency
    // must not dictate the size of the network block.
    void recall_bursts190(){
        idle();handshake();
        const unsigned first[]{7,8,9,8,9,7,9,9,6,10,9,8,9};
        const unsigned second[]{4,9,10,10,8,9,9,8,11,9,9,8,9,9,5,0,0,0,9,8,10};
        const unsigned recall[]{commander76::Network181::Recall,100};
        const unsigned toggle[]{commander76::Network181::Toggle,100};
        auto send=[&](const unsigned *command){
            return network181::send_command(a.battle.environment,command,2);
        };
        unsigned requested{},bytes{},emitted{};
        auto burst=[&](auto& pattern){
            const auto initial=a.writer.serial;
            unsigned before=requested;
            for(const auto n:pattern){
                a.select();
                for(unsigned i=0;i<n;++i){
                    require(send(recall),"Pending recall refused");
                    ++requested;
                }
                a.writer=network181::sender;
                // Drain the single authorized request without echoing it.
                // Keep the queue available for another 100 or more calls.
                if(a.size()){
                    const auto size=a.size();
                    unsigned count{};
                    require(coop181::visit(a.queue.data()+4,size,[&](const Action& m){
                        require(m.kind==Kind::Commander && m.data[0]==recall[0] && m.data[1]==100,
                                "Changed repeated recall");
                        ++count;
                    }),"Invalid encoded recall");
                    bytes+=size;emitted+=count;a.size()=0;
                }
                idle();
            }
            require(requested>before && a.writer.serial==initial+1,"Duplicate manual order queued");
        };
        burst(first);
        // A new delegation while a recall travels must change the action.
        a.select();require(send(toggle),"Suppressed toggle");a.take(1);
        burst(second);
        require(requested==262 && emitted==2 && bytes==134,"Unexpected repeated order volume");
        a.select();
        a.self=connection(1);
        require(!send(recall)&&!a.size(),"A cached recall crossed to another owner");
        a.self=connection(0);
        require(send(recall)&&!a.size(),"Recall was forgotten after a temporary disconnect");
        idle(coop181::max_age+1);
        a.select();
        a.size()=coop181::wire_bytes-511;
        const auto serial=network181::sender.serial;
        require(!send(recall)&&network181::sender.serial==serial,"Full queue swallowed a recall retry");
        a.size()=0;
        require(send(recall)&&a.size()==67,"Expired recall could not retry");
        const auto echo=a.take(1);
        both({echo});
        a.select();
        require(send(recall)&&a.size()==67,"Accepted order suppressed next selection");
        a.take(1);
        require(send(toggle)&&send(recall)&&a.size()==134,"Recall after toggle was suppressed");
        a.take(2);
        std::cout<<"PASS 262 recall attempts across two waits, 2 frames and 134 bytes, ownership, queue, echo, timeout and toggle\n";
    }
    void begin_gap190(){
        idle();handshake();
        const auto start=now;
        a.camera(77);
        network181::outgoing(false,FORWARD);
        const auto first=a.take(2);
        for(unsigned i=1;i<12;++i){
            idle();
            a.camera(77);
            network181::outgoing(false,FORWARD);
            require(network181::sender.first_begin_tick==start,"Retry restarted first Begin");
            a.take(1);
        }
        both({first});
        assert_actor(0,77,FORWARD);
        a.camera(77);network181::outgoing(false,FORWARD);a.take(1);
        require(network181::release(),"Release after delayed entry failed");
        both({a.take(1)});
        a.camera(78);
        network181::outgoing(false,FORWARD);
        a.take(2);
        idle(13);
        a.camera(78);
        network181::outgoing(false,FORWARD);
        auto retry=a.take(2);
        both({retry});assert_actor(0,78,FORWARD);
        std::cout<<"PASS first Begin at 12 ticks, no repeated entry while waiting, missing Begin recovered\n";
    }
    void exercise(){
        // A joining client is connected but has no camera role until the
        // army arrives. It must be able to echo without obtaining authority.
        field<uintptr_t>(b.battle.environment,0x281e4)=0;
        idle();handshake();
        b.camera(7);unsigned trial=0;
        require(!network181::send_command(b.battle.environment,&trial,1) && !b.size(),"Waiting seat issued a command");
        field<uintptr_t>(b.battle.environment,0x281e4)=uintptr_t(b.identity);
        a.offer();a.camera(7);
        const auto agreed=network181::sender;
        field<uintptr_t>(a.battle.session,0x2be50)=0;
        network181::hello();
        require(!network181::send_command(a.battle.environment,&trial,1) && !a.size(),
                "Unverified connection issued an order");
        field<uintptr_t>(a.battle.session,0x2be50)=uintptr_t(&a.self);
        network181::hello();
        require(network181::sender.nonce==agreed.nonce && network181::sender.serial==agreed.serial &&
                !a.size(),"Temporary transport outage broke the confirmed command sequence");
        a.self=connection(1);
        require(!network181::commander_slot(a.battle.environment,trial),"Wrong connection could open Commander");
        require(!network181::send(a.view,Kind::Begin,&trial,1) && !a.size(),"Wrong transport accepted a lease");
        a.self=connection(0);
        require(network181::commander_slot(a.battle.environment,trial)&&trial==0,"Rightful commander lost the wheel");
        require(network_actor_allowed(a.battle.environment,P::ptr(a.formation)),"Host lost own unit");
        network181::outgoing(false,FORWARD|RUN);
        auto start=a.take(2); // Begin and Pose. The prior echo is current.
        both({start});assert_actor(0,7,FORWARD|RUN);
        // Capacity leaves reserved space for ordinary game commands.
        a.camera(7);a.size()=coop181::wire_bytes-511;
        require(!network181::release() && network181::sender.begun,"Full queue lost release");
        a.size()=0;
        coop181::Response press{a.world.cohort,7,0,100,{3344,42,6,1,520000}};
        require(network181::submit(&press) && !network181::submit(&press),"Duplicate or missing frame submission");
        network181::outgoing(true,FORWARD);
        both({a.take(2)});assert_actor(0,7,0);
        require(b.world.players[0].response.token==3344,"Prompt lock swallowed its own response");
        a.camera(7);
        require(network181::release(),"Release retry lost");
        auto end=a.take(1);both({end});
        require(!a.world.find(0,100),"Release still controlled");
        both({start});require(!a.world.find(0,100),"Delayed command revived an old lease");
        // Camera on the wrong side cannot move a unit even with a valid peer.
        b.camera(8);
        unsigned raw[]{FORWARD,0,0,0};
        require(!network181::send(b.view,Kind::Pose,raw,4) && !b.size(),"Foreign order escaped");
        for(auto* client:{&a,&b}){
            field<unsigned>(client->roster()+0xf8,0x9c)=1;
            field<unsigned>(client->roster(),0x9c)=0;
        }
        b.camera(8);
        require(network_actor_allowed(b.battle.environment,P::ptr(b.formation)),"Recipient lacks permission");
        network181::outgoing(false,BACKWARD);
        both({b.take(2)});assert_actor(1,8,BACKWARD);
        idle(13);assert_actor(1,8,0);
        idle(36);require(!b.world.find(0,100),"Lease expired without a heartbeat");
        b.camera(8);network181::outgoing(false,LEFT);
        both({b.take(2)});assert_actor(1,8,LEFT);
        idle(coop181::handshake_ticks+1);
        require(!a.world && !b.world,"Missing participant still enabled shared play");
        handshake();
        b.camera(8);network181::outgoing(false,RIGHT);
        both({b.take(2)});assert_actor(1,8,RIGHT);
        const auto old=a.world.cohort;
        for(auto* client:{&a,&b})field<unsigned>(client->roster()+0xf8,8)=9001;
        idle();
        require(!a.world && !b.world && a.epoch!=a.writer.epoch,"Connection replacement retained stale identity");
        for(auto* client:{&a,&b})field<unsigned>(client->roster()+0xf8,8)=connection(1);
        idle();handshake();
        require(a.world.cohort!=old,"A new occupant inherited the old cohort");
        now=0;idle();require(!a.world,"Retried campaign battle retained active lease");
        handshake();
        std::ostringstream os;
        tape.emit_agreement(os);
        require(tape.shared_samples && tape.agreement_samples==checks &&
                os.str().find("\"acknowledged\":3")!=std::string::npos,"Agreement audit not written");
    }
};
static void exercise(P& fixture,const std::string& profile){
    providers(fixture);commander76::installed=1;
    coop181::Link link{coop181::bridge_version,sizeof(coop181::Link)};
    auto old=link;old.version_id=coop181::version;old.module_tag=1234;
    require(!PossessionNetwork181(&old)&&!old.read,"Prior World ABI accepted");
    require(!PossessionNetwork181(&link),"Missing QTE identity accepted");
    link.module_tag=1234;
    require(PossessionNetwork181(&link)&&link.disconnect,"Bridge failed");
    input_window=CreateWindowExW(0,L"STATIC",L"Private input fixture",WS_POPUP,0,0,64,64,
                                 nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    require(input_window!=nullptr,"No private message window");
    require(MH_Initialize()==MH_OK,"Arrival fixture setup");
    create_formation_arrival129();
    require(MH_EnableHook(MH_ALL_HOOKS)==MH_OK,"Arrival fixture enable");
    Pair pair;
    pair.exercise();
    {Pair delayed;delayed.recall_bursts190();}
    {Pair delayed;delayed.begin_gap190();}
    unsigned checkpoints=pair.checks;
    for(bool same_side:{false,true})for(bool mounted:{false,true}){
        Pair next;next.simultaneous(same_side,mounted);checkpoints+=next.checks;
    }
    require(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK,"Arrival fixture teardown");
    require(arrival_samples==8 && general_samples==32,"Incomplete shared formation cases");
    std::cout<<"PASS "<<arrival_samples<<" native arrival groups and "<<general_samples<<" morale/ring ownership checks\n";
    link.disconnect();require(!network181::connected,"QTE teardown left a live agreement");
    network181::reset();commander76::installed=0;network_actor_lease=0;
    DestroyWindow(input_window);input_window=nullptr;
    field<uintptr_t>(P::ptr(fixture.root),0x110)=P::ptr(fixture.env);
    std::cout<<"PASS "<<profile<<", "<<checkpoints<<" paired checkpoints, zero ID, native writer, "
             <<"echo, retry, timed response, gift, expiry, rejoin, replacement, battle restart, simultaneous allied and opposing possession\n";
}
} // namespace link_fixture181
int main(int argc,char** argv){
    SetUnhandledExceptionFilter(&fault100);
    try{
        const std::string profile=argc==2?argv[1]:"stock";
        require(argc<=2 && (profile=="stock"||profile=="reviewed"),"Specify stock or reviewed");
        NativeFixture100 fixture(profile=="stock"?EXPECTED_HASH:engine170::bugfix_sha,true);
        link_fixture181::exercise(fixture,profile);
        return 0;
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
