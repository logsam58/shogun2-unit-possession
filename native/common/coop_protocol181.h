#pragma once
#include <array>
#include <cstdint>
#include <cstring>

// An ordinary length-delimited Shogun command with a private, unregistered
// descriptor. The stock reader skips this descriptor. The paired client reads
// it during the same command batch, before either local camera is consulted.
// No pointer, roster authority, verdict or native RNG value travels on the wire.
namespace coop181 {
constexpr unsigned seats = 8;
constexpr unsigned descriptor = 0x53325042u; // S2PB
constexpr unsigned version = 0x50420102u;
constexpr unsigned max_words = 129;
constexpr unsigned header_words = 10;
constexpr unsigned wire_bytes = 6144 - 3;
constexpr unsigned max_age = 32;
constexpr unsigned lease_ticks = 48;
constexpr unsigned handshake_ticks = 120;
constexpr unsigned missing = ~0u;
enum class Kind : unsigned {
    Hello=1, Begin, Release, Pose, Shot, Pick, Press, Cheer, Volley, Commander, Climb
};
struct Action {
    unsigned build{}, slot{missing}, nonce{}, cohort{}, serial{}, tick{};
    unsigned actor{}, unit{}, lease{};
    Kind kind{};
    unsigned count{};
    unsigned data[max_words]{};
    unsigned size() const { return 7 + 5 * (header_words + count); }
    unsigned word(unsigned i) const {
        switch(i) {
            case 0:return build;
            case 1:return slot;
            case 2:return nonce;
            case 3:return cohort;
            case 4:return serial;
            case 5:return tick;
            case 6:return actor;
            case 7:return unit;
            case 8:return lease;
            case 9:return unsigned(kind);
            default:return data[i-header_words];
        }
    }
    bool valid() const {
        if(!build || slot>=seats || !nonce || !serial || count>max_words) return false;
        if(kind==Kind::Hello) return !actor && !unit && !lease && count==2 && data[0]==version;
        if(!cohort) return false;
        if(kind==Kind::Commander) return !actor && !unit && !lease && count>=1;
        if(!unit || !lease) return false;
        switch(kind) {
            case Kind::Begin:return count==1 || (count==2 && !data[0] && data[1]==1);
            case Kind::Release:case Kind::Cheer:case Kind::Climb:return count==0;
            case Kind::Pose:return count==4;
            case Kind::Shot:return count==8;
            case Kind::Pick:return count==2 || count==3;
            case Kind::Press:return count==5;
            case Kind::Volley:return count==1;
            default:return false;
        }
    }
};
inline unsigned key(const unsigned char* p) {
    return unsigned(p[2])<<24 | unsigned(p[3])<<16 | unsigned(p[4])<<8 | unsigned(p[5]);
}
inline unsigned length(const unsigned char* p) {
    return unsigned(p[0]) | unsigned(p[1])<<8;
}
inline bool parse(const unsigned char* frame, unsigned bytes, Action& out) {
    if(!frame || bytes<7+header_words*5 || bytes>7+(header_words+max_words)*5 ||
       (bytes-7)%5 || length(frame)!=bytes || key(frame)!=descriptor || frame[6])return false;
    unsigned header[header_words]{};
    Action value{};
    value.count=(bytes-7)/5-header_words;
    for(unsigned i=0;i<header_words+value.count;++i){
        const auto* p=frame+7+5*i;
        if(*p!=4)return false; // Shogun unsigned 32-bit scalar
        std::memcpy(i<header_words ? &header[i] : &value.data[i-header_words],p+1,4);
    }
    value.build=header[0];value.slot=header[1];value.nonce=header[2];value.cohort=header[3];
    value.serial=header[4];value.tick=header[5];value.actor=header[6];value.unit=header[7];
    value.lease=header[8];value.kind=Kind(header[9]);
    if(!value.valid())return false;
    out=value;
    return true;
}
// Reject the whole malformed buffer before delivering its first decision.
// Completely unrelated descriptors are opaque, including stock movement.
template<class Visit>
inline bool visit(const unsigned char* buffer,unsigned size,Visit deliver) {
    if(!buffer || !size || size>wire_bytes)return false;
    bool any=false;
    for(unsigned pass=0;pass<2;++pass) {
        if(pass && !any)return true;
        for(unsigned pos=0;pos<size;){
            if(size-pos<7)return false;
            const auto* p=buffer+pos;
            const unsigned n=length(p);
            if(n<7 || n>size-pos)return false;
            if(key(p)==descriptor){
                Action value{};
                if(!parse(p,n,value))return false;
                any=true;
                if(pass)deliver(value);
            }
            pos+=n;
        }
    }
    return true;
}
inline bool newer(unsigned value,unsigned last){
    return value && (!last || (value!=last && value-last<0x80000000u));
}
inline unsigned mix(unsigned a,unsigned b) {
    return (a^b)*16777619u;
}

struct Lease {
    unsigned actor{},unit{},generation{},mount{},refreshed{};
    // Soldier and horse serial zero are valid. The verified lease, unit
    // and reciprocal native links establish presence independently.
    bool zero_mount{};
    bool mounted()const{return mount!=0 || zero_mount;}
    bool matches(const Action& a)const {
        return generation && actor==a.actor && unit==a.unit && generation==a.lease;
    }
};
struct Seat {
    unsigned nonce{},ack{},last{},seen{},last_lease{};
    Lease live{};
};
struct Group {
    unsigned build{},mask{},tick{},digest{};
    Seat peers[seats]{};
    bool ready()const {
        if(!digest || !mask || !(mask&(mask-1)))return false;
        for(unsigned i=0;i<seats;++i)if((mask>>i&1) && peers[i].ack!=digest)return false;
        return true;
    }
    void revise(){
        unsigned hash=mix(mix(2166136261u,mask),build);
        for(unsigned i=0;i<seats;++i)if(mask>>i&1){
            if(!peers[i].nonce){digest=0;return;}
            hash=mix(hash,peers[i].nonce);
        }
        digest=hash ? hash : 1;
    }
    void invalidate(){
        // Once the command horizon has expired, a participant who stayed
        // in the same camera may re-offer it after a fresh all-seat echo.
        // Keep the sender serial floor to reject delayed or replayed input.
        for(auto& p:peers){p.ack=0;p.live={};p.last_lease=0;}
        digest=0;
    }
    void advance(unsigned now,unsigned active,unsigned fingerprint){
        if(active>255 || !(active&(active-1)))active=0;
        if(active!=mask || build!=fingerprint || now<tick){
            *this={};mask=active;build=fingerprint;
        }
        tick=now;
        for(auto& p:peers){
            if(p.nonce && now-p.seen>handshake_ticks){p={};invalidate();}
            else if(p.live.generation && now-p.live.refreshed>lease_ticks){p.live={};p.last_lease=0;}
        }
    }
    // "source" is the connection resolved from the provider record. No payload
    // value can turn a missing tag, an inactive slot or a relay into authority.
    bool accept(unsigned source,const Action& a){
        if(!a.valid() || source!=a.slot || !(mask>>source&1) || a.build!=build ||
           tick-a.tick>max_age)return false;
        auto& p=peers[source];
        if(a.kind==Kind::Hello){
            if(a.data[1]!=mask)return false;
            if(p.nonce && p.nonce!=a.nonce)return false;
            if(!newer(a.serial,p.last))return false;
            if(!p.nonce){p.nonce=a.nonce;revise();}
            p.seen=tick;p.last=a.serial;
            if(digest && a.cohort==digest)p.ack=digest;
            return true;
        }
        if(!ready() || a.cohort!=digest || a.nonce!=p.nonce || !newer(a.serial,p.last))return false;
        p.last=a.serial;
        if(a.kind==Kind::Commander)return true;
        if(a.kind==Kind::Begin){
            if(p.live.matches(a))return p.live.mount==a.data[0] && p.live.zero_mount==(a.count==2);
            if(!newer(a.lease,p.last_lease))return false;
            for(const auto& s:peers)if(&s!=&p && s.live.generation && s.live.actor==a.actor)return false;
            p.live={a.actor,a.unit,a.lease,a.data[0],tick,a.count==2};p.last_lease=a.lease;
            return true;
        }
        if(!p.live.matches(a))return false;
        if(a.kind==Kind::Release)p.live={};
        else p.live.refreshed=tick;
        return true;
    }
};
} // namespace coop181
