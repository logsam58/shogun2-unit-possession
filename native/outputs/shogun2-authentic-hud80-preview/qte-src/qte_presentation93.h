#pragma once
#include "qte_transport.h"
namespace qte {
struct Frame93 {Snapshot shown{};uint64_t battle{},lease{};double submitted{};};
inline bool frame_click93(const transport::Payload& live,const Frame93& frame,double now,bool left,bool right,bool focus,Click& click,
                          bool acknowledged_network=false){
    if(!transport::click(live,now,left,right,focus,click))return false;
    // A release cannot score. Preserve it even before the first image so
    // a fresh tap in the same simulation interval gets its own down edge.
    if(click.paused||(!left&&!right))return true;
    // Slow multiplayer frames can outlive a 50 ms poll. Only the newest
    // directly acknowledged native image gets the presenter's full 100 ms.
    const double lifetime=acknowledged_network ? .100 : .050;
    if(frame.battle!=live.anchor.battle||frame.lease!=live.lease||
       frame.shown.serial!=live.prompt.serial||frame.shown.result!=Result::Pending||frame.shown.paused||
       !std::isfinite(frame.submitted)||now<frame.submitted||now-frame.submitted>lifetime)return false;
    click.visible93=true;click.shown93=frame.shown;return true;
}
// Always track both mouse buttons, even between prompts. Pass levels for
// rearming, but only score fresh presses made against a presented image.
struct PromptInput184 {
    bool left{},right{},focused{},changed{};
    Presses184 pressed{};
    PromptInput184(bool l,bool r,bool focus,bool was_left,bool was_right,bool was_focused):
        left(l),right(r),focused(focus),changed(l!=was_left||r!=was_right),
        pressed{focus&&was_focused&&l&&!was_left,focus&&was_focused&&r&&!was_right}{}
    bool sample(const transport::Payload& live,const Frame93& frame,double now,Click& click,
                bool acknowledged_network=false)const{
        if(!changed||!frame_click93(live,frame,now,pressed.left,pressed.right,focused,click,acknowledged_network))return false;
        click.left=left;click.right=right;click.eligible=pressed;
        return true;
    }
};
class PreciseWait93 {
    HANDLE timer_{};
public:
    PreciseWait93(){timer_=CreateWaitableTimerExW(nullptr,nullptr,0x2,TIMER_MODIFY_STATE|SYNCHRONIZE);}
    ~PreciseWait93(){if(timer_)CloseHandle(timer_);}
    bool precise()const{return timer_!=nullptr;}
    void seconds(double seconds){
        if(seconds<=0)return;
        if(timer_){LARGE_INTEGER due;due.QuadPart=-LONGLONG(std::max(1.,seconds*1e7));
            if(SetWaitableTimer(timer_,&due,0,nullptr,nullptr,FALSE)){WaitForSingleObject(timer_,100);return;}}
        Sleep(DWORD(std::max(1.,std::ceil(seconds*1000.))));
    }
};
}
