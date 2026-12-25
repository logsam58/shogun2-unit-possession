#pragma once
// Offline helpers used only by verify_* programs. Profiles and state below
// are test data. No claim that this hashes a complete Shogun world.
#include "phase_queue191.h"
#include <stdexcept>
namespace trial191 {
using namespace phase191;
inline void expect(bool ok,const char* reason) { if (!ok) throw std::runtime_error(reason); }
inline void ok(Result r) { expect(r==Result::Ok,"unexpected phase result"); }
inline Digest id(U32 value) {
    Bytes b{'T','E','S','T'};
    put(b,value);
    return sha(b);
}
inline Offer offer(U32 seat,U32 profile=1,U64 epoch=387) {
    Offer o{epoch,version,seat,3,1,9001,version,true,true,true,true,true,{}};
    for (unsigned i=0;i<FieldCount;++i) o.id[i]=id(100*profile+i);
    return o;
}
inline bool allow(const Pair&) { return true; }
inline Receipt receipt(const Pair& input,const Digest& digest) {
    const U32 n=input.full()?1u:0u;
    return {n,n,n*world_ms,n*world_ms,digest};
}
inline Item transaction(U32 serial,U32 n=13,unsigned char fill=37) {
    expect(n>=7 && n<=capacity,"transaction size");
    Bytes record(n,fill);
    record[0]=Byte(n); record[1]=Byte(n>>8);
    record[2]='T'; record[3]='E'; record[4]='S'; record[5]='T';
    return {serial,record};
}
// Test driver exchanges complete contributions and independent manifest
// votes. Each Writer owns one private world. The session never owns either.
struct Peers {
    Offer a,b;
    Session first,second;
    explicit Peers(U32 profile=1,U64 origin=0):
        a(offer(0,profile)),b(offer(1,profile)),first(a),second(b) {
        expect(first.open(b,origin)==Gate::Offline && second.open(a,origin)==Gate::Offline,"profile mismatch");
    }
    void send(U64 now,Bytes& x,Bytes& y) {
        ok(first.propose(now,x)); ok(second.propose(now,y));
        ok(first.sent(true)); ok(second.sent(true));
    }
    void deliver(U64 now) {
        Bytes x,y;
        send(now,x,y);
        ok(second.receive(0,x)); ok(first.receive(1,y));
    }
    template<class Validator,class Writer>
    void write(U64 now,Validator validate,Writer apply,bool reverse=false) {
        Digest x{},y{};
        ok(first.prepare(now,[&](const Pair& p){return validate(0,p);},x));
        ok(second.prepare(now,[&](const Pair& p){return validate(1,p);},y));
        expect(x==y,"manifest differs");
        auto left=[&]{
            ok(first.commit(now,1,y,[&](const Pair& p,Receipt& out){return apply(0,p,out);}));
        };
        auto right=[&]{
            ok(second.commit(now,0,x,[&](const Pair& p,Receipt& out){return apply(1,p,out);}));
        };
        if (reverse) { right(); left(); } else { left(); right(); }
        expect(first.prior()==second.prior(),"first state difference at handoff");
    }
    template<class Writer>
    void step(U64 now,Writer apply,bool reverse=false) {
        deliver(now);
        write(now,[](unsigned,const Pair&){return true;},apply,reverse);
    }
    void close() {
        ok(first.finish(1,second.phase(),second.prior()));
        ok(second.finish(0,first.phase(),first.prior()));
    }
};
}
