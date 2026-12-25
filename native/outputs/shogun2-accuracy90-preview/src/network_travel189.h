#pragma once

// A provider packet can contain several camera samples for one rider. Applying
// only its final pose loses short key presses and holds others for a whole
// provider interval. Transmit one movement sample per source tick and consume
// at most one per simulation tick. Never invent another step from a held bit.
namespace network181 {
constexpr unsigned travel_axes189=FORWARD|BACKWARD|LEFT|RIGHT|TURN_LEFT|TURN_RIGHT;
struct Travel189 {
    struct Step {unsigned tick{},controls{};float yaw{};};
    // Two observed three-tick windows. Drop the oldest on an exceptional
    // backlog. Keeping a longer path here makes stopping and turning worse.
    static constexpr unsigned capacity=6;
    Step steps[capacity]{};
    unsigned count{},last_sample{},applied_tick{},modifiers{};
    float yaw{};
    bool enabled{},sampled{},applied{};
    void pop(){
        if(count){
            --count;
            for(unsigned i=0;i<count;++i)steps[i]=steps[i+1];
        }
    }
    void offer(unsigned source,const coop181::Actor& row){
        if(enabled&&source<last_sample)return;
        const bool same=enabled&&source==last_sample;
        enabled=true;last_sample=source;
        yaw=row.yaw;modifiers=(row.controls&travel_axes189)?0:row.controls;
        // A tap and release inside one source tick still get one step. A
        // second mouse sample or retransmission cannot create another step.
        if(!same)sampled=false;
        if(!(row.controls&travel_axes189))return;
        const Step step{source,row.controls,row.yaw};
        if(sampled){
            if(count&&steps[count-1].tick==source)steps[count-1]=step;
            return;
        }
        if(count==capacity)pop();
        steps[count++]=step;sampled=true;
    }
    void advance(coop181::Actor& row,unsigned now){
        if(!enabled||(applied&&applied_tick==now))return;
        applied=true;applied_tick=now;
        while(count&&now-steps[0].tick>coop181::max_age)pop();
        row.controls=modifiers;row.yaw=yaw;
        if(count){
            row.controls=steps[0].controls;
            if(!row.lease.mounted()&&!(row.flags&coop181::Aim))row.yaw=steps[0].yaw;
            pop();
        }
        if(row.flags&(coop181::Crouch|coop181::AimWalk|coop181::Aim))row.controls&=~RUN;
    }
};
struct TravelGroup189 {
    Travel189 by_seat[coop181::seats]{};
    void advance(coop181::World& w){
        for(unsigned i=0;i<coop181::seats;++i)by_seat[i].advance(w.players[i],w.tick);
    }
};
static TravelGroup189 travel189;
} // namespace network181
