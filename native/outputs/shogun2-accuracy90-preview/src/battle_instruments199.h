#pragma once
// Stock ui/battle ui/layout. Keep BattleRadar and BattleHudBalanceOfPower
// alive under their native parents. Shogun owns the map, fog, pings, side
// colours and balance calculation. No second world scan or overlay texture.
namespace instruments199 {
struct Point {float x{},y{};};
struct Item {
    uintptr_t object{},parent{},name{};
    unsigned restore{},show{};
};
struct Anchor {
    uintptr_t object{};
    Point original{},applied{};
    bool moved{};
};
struct Panel {
    uintptr_t root{},top{},strip{},holder{},group{},radar{},meter{};
    Item items[96]{};
    unsigned count{};
    Anchor map{},balance{};
    bool hidden{};
};
static Panel panel;
static bool component(uintptr_t p){
    if(!p)return false;
    const auto table=field<uintptr_t>(p,0);
    return table==base+0x16e2aac||table==base+0x1704cdc;
}
static bool named(uintptr_t p,const char* id){
    const auto len=field<unsigned>(p,0x88),cap=field<unsigned>(p,0x8c);
    const auto name=field<uintptr_t>(p,0x90);
    return len==std::strlen(id)&&name&&cap>=len&&cap<=4096&&
           !std::memcmp(reinterpret_cast<const void*>(name),id,len+1);
}
static uintptr_t child(uintptr_t parent,const char* id,uintptr_t match=0){
    const auto n=field<unsigned>(parent,0x9c),children=field<uintptr_t>(parent,0xa0);
    if(!children||n>128)return 0;
    for(unsigned i=0;i<n;++i){
        const auto p=field<uintptr_t>(children,i*4);
        if((!match||match==p)&&component(p)&&field<uintptr_t>(p,0x94)==parent&&
           (!id||named(p,id)))return p;
    }
    return 0;
}
static bool path(Panel& p,uintptr_t root){
    p.root=root;
    // Normally root -> layout -> speed_timer_strip. The native UI can
    // also install the strip directly at the top level.
    p.strip=child(root,"speed_timer_strip");
    if(p.strip)p.top=p.strip;
    else{
        p.top=child(root,"layout");
        if(!p.top)p.top=child(root,"veneer_DY");
        if(!p.top)return false;
        p.strip=child(p.top,"speed_timer_strip");
    }
    if(!p.strip)return false;
    p.meter=child(p.strip,"kill_ratio_PH");
    p.holder=child(p.strip,"radar_holder");
    if(!p.holder||!p.meter||!child(p.meter,"fill_enemy")||!child(p.meter,"fill_player"))return false;
    p.group=child(p.holder,"radar_group");
    if(!p.group)return false;
    p.radar=child(p.group,"radar");
    return p.radar!=0;
}
static bool add(Panel& p,uintptr_t parent,uintptr_t object,bool show){
    if(!component(object)||field<uintptr_t>(object,0x94)!=parent||p.count>=96)return false;
    unsigned v=field<unsigned char>(object,0xf5);
    if(v>1)return false;
    p.items[p.count++]={object,parent,field<uintptr_t>(object,0x90),v,unsigned(show)};
    return true;
}
static bool capture(Panel& p,uintptr_t root){
    if(!path(p,root))return false;
    // The outermost widget is already saved by the first-person interface.
    // Preserve the game-requested value, not the suppressed value on screen.
    if(!add(p,root,p.top,true))return false;
    bool saved=false;
    for(unsigned i=0;i<saved_widget_count;++i)if(saved_widgets[i].object==p.top){
        p.items[0].restore=saved_widgets[i].visible;saved=true;break;
    }
    if(!saved)return false;
    for(auto parent:{p.top==p.strip?uintptr_t(0):p.top,p.strip,p.holder,p.group}){
        if(!parent)continue;
        const auto n=field<unsigned>(parent,0x9c),children=field<uintptr_t>(parent,0xa0);
        if(!n||!children||n>96-p.count)return false;
        for(unsigned i=0;i<n;++i){
            const auto widget=field<uintptr_t>(children,i*4);
            const bool show=widget==p.strip||widget==p.holder||widget==p.group||
                widget==p.radar||widget==p.meter||(parent==p.group&&widget&&named(widget,"radar_border"));
            if(!add(p,parent,widget,show))return false;
        }
    }
    p.map.object=p.group;p.balance.object=p.meter;
    return true;
}
static bool point(uintptr_t p,Point& xy){
    reinterpret_cast<float*(__thiscall*)(void*,Point*)>(base+0xf955b0)(reinterpret_cast<void*>(p),&xy);
    return std::isfinite(xy.x)&&std::isfinite(xy.y)&&std::abs(xy.x)<32768&&std::abs(xy.y)<32768;
}
static void move(uintptr_t p,Point xy){
    reinterpret_cast<void(__thiscall*)(void*,const Point*)>(base+0xf920a0)(reinterpret_cast<void*>(p),&xy);
}
static Point local(uintptr_t p){return {field<float>(p,0xa4),field<float>(p,0xa8)};}
static bool equal(Point a,Point b){return std::abs(a.x-b.x)<.25f&&std::abs(a.y-b.y)<.25f;}
static void position(Anchor& a,Point target){
    Point at{};
    if(!point(a.object,at))return;
    const Point before=local(a.object);
    if(!a.moved||!equal(before,a.applied))a.original=before;
    if(!equal(at,target)){
        move(a.object,target);
        a.applied=local(a.object);a.moved=true;
    }
}
static void undo(Anchor& a){
    if(!a.moved||!equal(local(a.object),a.applied))return;
    Point parent{};
    if(point(field<uintptr_t>(a.object,0x94),parent))move(a.object,{parent.x+a.original.x,parent.y+a.original.y});
}
static void visible(const Item& item,unsigned value){
    if(field<unsigned char>(item.object,0xf5)!=value)
        original_ui_visible(reinterpret_cast<void*>(item.object),value);
}
// Validate from the current root down. A removed parent invalidates the
// entire branch even when a cached child address still looks readable.
static bool linked(const Panel& p,const Item& item){
    uintptr_t parent=p.root;
    for(auto node:{p.top,p.strip,p.holder,p.group}){
        if(parent==item.parent)break;
        if(node==parent)continue;
        if(!child(parent,nullptr,node))return false;
        parent=node;
    }
    return item.parent==parent&&child(parent,nullptr,item.object)&&
           field<uintptr_t>(item.object,0x90)==item.name;
}
// ResizeMinimap, called by the stock resize action at 110e22d1.
// MoveTo only relocates terrain. The unit and camera sprites have their
// own cached origin, clipping rectangle and map projection.
using Refresh200=void(__thiscall*)(void*);
static uintptr_t radar_context(const Panel& p){
    const auto battle=field<uintptr_t>(base,0x1bc8180);
    if(!battle||!interface_environment||field<uintptr_t>(battle,0x110)!=interface_environment||
       field<uintptr_t>(battle,0xd1c)!=p.radar)return 0;
    const auto ctx=battle+0xb7c;
    if(field<uintptr_t>(ctx,0)!=base+0x170d278||field<uintptr_t>(ctx,0x14)!=interface_environment||
       field<uintptr_t>(ctx,0x1c)!=p.radar||!child(p.group,"radar",p.radar))return 0;
    const auto controller=field<uintptr_t>(p.radar,0x318);
    if(!controller||field<uintptr_t>(controller,4)!=p.radar||
       field<uintptr_t>(controller,0x30)!=p.group)return 0;
    return ctx;
}
static void refresh200(uintptr_t ctx){
    reinterpret_cast<Refresh200>(base+0x10ff210)(reinterpret_cast<void*>(ctx));
}
static void publish200(LONG value){
    if(hud_visibility_shared148&&hud_visibility_shared148->balance200!=value)
        InterlockedExchange(&hud_visibility_shared148->balance200,value);
}
static LONG balance200(uintptr_t meter){
    // 1120ea30/1120eae0: enemy is the fixed full-width background.
    // Player width changes with battle balance, including the 1px floor.
    const auto fg=child(meter,"fill_player"),bg=child(meter,"fill_enemy");
    if(!fg||!bg)return -1;
    const auto a=field<uintptr_t>(fg,0xb8),b=field<uintptr_t>(bg,0xb8);
    if(!a||!b)return -1;
    const float filled=field<float>(a,0x28),full=field<float>(b,0x28);
    if(!(full>=8&&full<=1024&&filled>=0&&filled<=full+1))return -1;
    return LONG(std::round(std::min(1.f,filled/full)*10000.f));
}
static void release(){
    publish200(-1);
    if(panel.root&&panel.root==interface_root){
        for(unsigned i=panel.count;i>0;--i){
            const auto& item=panel.items[i-1];
            if(!linked(panel,item))continue;
            if(item.object==panel.group&&panel.map.moved){
                undo(panel.map);
                if(auto ctx=radar_context(panel))refresh200(ctx);
            }
            if(item.object==panel.meter)undo(panel.balance);
            // The existing interface restores the outer widget itself.
            if(item.object!=panel.top)visible(item,item.restore);
        }
    }
    panel={};
}
static bool intact(){
    if(!panel.root||panel.root!=interface_root||!linked(panel,panel.items[0]))return false;
    unsigned total=1;
    for(unsigned i=1;i<panel.count;++i){
        const auto& item=panel.items[i];
        if(!child(item.parent,nullptr,item.object)||field<uintptr_t>(item.object,0x90)!=item.name)return false;
        if(item.object==panel.group||item.object==panel.holder||item.object==panel.strip)
            total+=field<unsigned>(item.object,0x9c);
    }
    return total+field<unsigned>(panel.top,0x9c)==panel.count;
}
static void sync(bool hidden,float width){
    if(!intact()){
        // Hide the parent before restoring any siblings. If the engine
        // rebuilt only half of the tree, the ordinary possession mask
        // remains in effect until both widgets are available again.
        if(panel.root==interface_root&&panel.count&&linked(panel,panel.items[0]))
            visible(panel.items[0],0);
        release();
        Panel next{};
        if(!capture(next,interface_root))return;
        panel=next;
    }
    const bool reshow=panel.hidden&&!hidden;
    panel.hidden=hidden;
    if(hidden){
        for(unsigned i=1;i<panel.count;++i)if(panel.items[i].object==panel.radar)visible(panel.items[i],0);
        visible(panel.items[0],0);return;
    }
    // Mask the siblings before opening their ancestor. Leave the two
    // native callbacks and the fill children entirely under game control.
    for(unsigned i=panel.count;i>0;--i)visible(panel.items[i-1],panel.items[i-1].show);
    const auto canvas=field<uintptr_t>(interface_root,0xb8);
    const float logical=canvas?field<float>(canvas,0x28):0;
    if(logical>=640&&logical<=16384)width=logical;
    if(!(width>=640&&width<=16384))return;
    if(auto ctx=radar_context(panel)){
        Point at{};const Point target{16.f,56.f};
        if(point(panel.group,at)&&(reshow||!equal(at,target))){
            position(panel.map,target);
            refresh200(ctx);
        }
    }
    const auto value=balance200(panel.meter);
    publish200(value);
    // Keep the original fill controller updating offscreen. No edits to
    // native fill widths or their cached maximum on exit.
    auto current=field<uintptr_t>(panel.meter,0xb8);
    const float bar=current?field<float>(current,0x28):0;
    if(bar>=16&&bar<=512)
        position(panel.balance,{std::round((width-bar)*.5f),value>=0&&hud_visibility_shared148?-128.f:8.f});
}
static void update(bool modal){
    ++own_ui_call;
    __try{
        if(modal)release();
        else{
            auto root=field<uintptr_t>(base,0x1bc8180);
            const bool hidden=hudcycle198::hidden(root,state->lease_generation,true,field<unsigned char>(root,0xca0))!=0;
            RECT client{};
            if(GetClientRect(input_window,&client))sync(hidden,float(client.right));
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){
        // A replacement widget must never interrupt camera or input.
        __try{release();}__except(EXCEPTION_EXECUTE_HANDLER){panel={};}
    }
    --own_ui_call;
}
static bool request(uintptr_t object,unsigned value,unsigned& result){
    for(unsigned i=0;i<panel.count;++i){
        auto& item=panel.items[i];
        if(item.object!=object)continue;
        item.restore=value;
        result=panel.hidden?0:item.show;
        return true;
    }
    return false;
}
}
