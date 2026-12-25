#pragma once
// Offline fixture link only. Each endpoint is a separate process and owns
// one thread. The local harness delays complete proposals and return ballots.
// No network API or loaded game. Never use this format as a Shogun transport.
#include "phase_fixture191.h"
#include "phase_full_step191.h"
#include <iostream>
#include <sstream>
#include <string>

namespace link191 {
using namespace phase191;
using trial191::expect;
using trial191::ok;
template<class Data>
std::string hex(const Data& data) {
    const char code[]="0123456789abcdef";
    std::string text;
    text.reserve(data.size()*2);
    for (Byte n:data) {text+=code[n>>4];text+=code[n&15];}
    return text;
}
inline Bytes parse(const std::string& input) {
    expect(!(input.size()%2) && input.size()<=max_envelope*2,"frame size");
    const auto digit=[](char c) {
        if(c>='0'&&c<='9')return c-'0';
        expect(c>='a'&&c<='f',"bad digit");return c-'a'+10;
    };
    Bytes data;
    for(size_t i=0;i<input.size();i+=2)data.push_back(Byte(16*digit(input[i])+digit(input[i+1])));
    return data;
}
inline Digest digest(const std::string& text) {
    auto bytes=parse(text);
    Digest h{};
    expect(bytes.size()==h.size(),"digest length");
    std::copy(bytes.begin(),bytes.end(),h.begin());
    return h;
}
inline Bytes offer_bytes(const Offer& o) {
    Bytes h;
    for(U32 x:{U32(o.epoch),U32(o.epoch>>32),o.protocol,o.seat,o.roster,o.rate,o.session,o.support,
               U32(o.opted_in),U32(o.testing),U32(o.private_match),U32(o.multiplayer_land),U32(o.normal_speed)})
        put(h,x);
    for(const auto& id:o.id)put(h,id);
    return h;
}
inline Offer read_offer(const Bytes& h) {
    expect(h.size()==13*4+FieldCount*32,"bad offer");
    auto word=[&](U32 n){return get(h.data()+4*n);};
    Offer o{word(0)|(U64(word(1))<<32),word(2),word(3),word(4),word(5),word(6),word(7),
            word(8)==1,word(9)==1,word(10)==1,word(11)==1,word(12)==1,{}};
    for(U32 i=0;i<FieldCount;++i)std::copy_n(h.data()+52+i*32,32,o.id[i].begin());
    return o;
}
inline U64 qpc() {
    LARGE_INTEGER n{};
    expect(QueryPerformanceCounter(&n)!=0,"counter");return U64(n.QuadPart);
}
inline U64 frequency() {
    LARGE_INTEGER n{};
    expect(QueryPerformanceFrequency(&n)!=0,"frequency");return U64(n.QuadPart);
}
struct Observation {
    U32 seat,serial,changed;
    U64 qpc;
    U32 before{},held{},actual{}; // float32 longitudinal velocity bits for audit
};
template<class Model>
void serve(Model& model,const Offer& me,bool wall) {
    Session session(me);
    const U64 hz=frequency();
    std::cout<<"HELLO "<<hz<<" "<<hex(offer_bytes(me))<<std::endl;
    U64 origin{};
    U32 ordinal{};
    bool opened=false;
    std::string line;
    while(std::getline(std::cin,line)){
        expect(line.size()<=2*max_envelope+64,"line too long");
        std::istringstream input(line);
        std::string op,payload,extra;
        U64 schedule{};
        expect(bool(input>>op>>schedule>>payload) && !(input>>extra),"expected operation, time, payload");
        if(op=="O"){
            expect(!opened,"repeated handshake");
            const auto peer=read_offer(parse(payload));
            expect(session.open(peer,0)==Gate::Offline,"incompatible offers");
            opened=true;origin=qpc();
            std::cout<<"O "<<origin<<" "<<session.due()<<" "<<hex(session.configuration())<<std::endl;
            continue;
        }
        expect(opened,"no peer");
        const auto at=qpc();
        const U64 now=wall?(at-origin)*1000000/hz:schedule;
        if(op=="P"){
            const auto goal=std::stoul(payload);
            expect(goal>=ordinal && goal<=100000 && goal-ordinal<=4096,"producer range");
            // Finite last drain. A blocked item remains at the front of the
            // producer ledger with its original serial and input timestamp.
            for(U32 n=0;ordinal<goal && n<max_pending;++n){
                const auto request=model.make(me.seat,ordinal+1);
                const auto r=session.queue(now,request);
                if(r==Result::Busy)break;
                ok(r);++ordinal;
            }
            const auto depth=session.depth();
            Bytes wire;
            ok(session.propose(now,wire));ok(session.sent(true));
            std::cout<<"P "<<at<<" "<<qpc()<<" "<<ordinal<<" "<<depth<<" "<<session.depth()
                     <<" "<<hex(wire)<<std::endl;
        }else if(op=="T"){
            Bytes retransmission;
            ok(session.retry(std::stoul(payload),retransmission));
            std::cout<<"T "<<hex(retransmission)<<std::endl;
        }else if(op=="R"){
            ok(session.receive(1-me.seat,parse(payload)));
            Digest vote{};
            ok(session.prepare(now,[&](const Pair& batch){return model.validate(batch);},vote));
            std::cout<<"R "<<at<<" "<<qpc()<<" "<<hex(vote)<<std::endl;
        }else if(op=="C"){
            std::vector<Observation> effects;
            Digest snapshot{};
            const auto committed=session.commit(now,1-me.seat,digest(payload),[&](const Pair& batch,Receipt& result){
                try {
                    if(!model.apply(batch,result,effects))return false;
                }catch(const std::exception& e){
                    std::cerr<<"offline writer phase "<<batch.phase()<<" failed: "<<e.what()<<std::endl;
                    throw;
                }
                snapshot=result.state;return true;
            });
            if(committed!=Result::Ok)
                std::cerr<<"offline commit after phase "<<session.phase()<<" failed "<<U32(session.reason())<<std::endl;
            ok(committed);
            std::cout<<"C "<<at<<" "<<qpc()<<" "<<session.phase()<<" "<<session.due()
                     <<" "<<hex(snapshot)<<" "<<hex(session.prior())<<" "<<effects.size();
            for(const auto& r:effects)std::cout<<" "<<r.seat<<"/"<<r.serial<<"/"<<r.changed<<"/"<<r.qpc
                                               <<"/"<<r.before<<"/"<<r.held<<"/"<<r.actual;
            std::cout<<std::endl;
        }else if(op=="F"){
            ok(session.finish(1-me.seat,session.phase(),digest(payload)));
            const auto& m=session.metrics();
            std::cout<<"F "<<ordinal<<" "<<m.peak<<" "<<m.peak_bytes<<" "<<m.blocked
                     <<" "<<m.carry<<" "<<m.empty<<" "<<m.late<<" "<<m.releases<<std::endl;
            return;
        }else throw std::runtime_error("unknown operation");
    }
    session.disconnect();
    throw std::runtime_error("lost fixture connection before paired close");
}
} // namespace link191
