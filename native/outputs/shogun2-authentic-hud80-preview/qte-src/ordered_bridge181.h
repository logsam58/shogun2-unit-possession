#pragma once
#include "qte_duel181.h"
#include "qte_native_bridge.h"

namespace qte {
// An admitted native pair is still owned by the same NativeBridge used in
// solo. Only the input clock changes. No native address is a network identity.
struct OrderedBridge181 {
    NativeBridge gate;
    duel181::Exchange duel{};
    bool retired{};

    OrderedBridge181(Reader r,SelectionCalls selection,BridgeCalls calls,uint32_t engine)
        :gate(r,selection,calls,engine,{0,5,true},true,true,true){}
    bool start(unsigned primary,unsigned rival,unsigned lease,unsigned tick,double step,unsigned order){
        auto& b=gate;
        const auto key=b.pending_key();
        if(!key.valid() || !b.gate_.occupied() || !b.snapshot().active ||
           !b.identities_valid() || !b.strict_ || !b.prepared_mode_)return false;
        return duel.begin(key.pair,b.snapshot().action,b.own_facts_,b.enemy_facts_,
                          primary,rival,lease,tick,step,order);
    }
    bool valid()const{
        return !retired && gate.occupied() && gate.gate_.occupied() &&
            same_pair(gate.key_.pair,duel.first.pair) && gate.identities_valid();
    }
    uint32_t finish(){
        auto& b=gate;
        if(retired || !duel.complete() || !valid() ||
           !b.calls_.retarget || !b.native_.attacker_address || !b.native_.defender_address)return 1;
        // Retarget exactly once using the originally selected roles and
        // plans. Only a locally recomputed, completed meter can reach here.
        retired=true;
        const bool attacks=b.native_.attacker_address==b.player_.address;
        if(attacks!=attacking(duel.first.score.action))return 1;
        auto result=b.native_;
        result.outcome=duel.hit()?5u:0u;
        if(!b.replay_.arm(b.input_,result))return 1;
        const auto answer=b.calls_.retarget(b.calls_.context,b.key_.address,result,b.plans_);
        const bool consumed=b.replay_.finish();
        b.gate_.removed(b.key_.address,b.key_.generation);
        return consumed ? answer : 1u;
    }
};
} // namespace qte
