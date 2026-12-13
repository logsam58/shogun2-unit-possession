#include "../../native/common/hud_lifetime161.h"
#include <cstdio>

struct Handle {
    HANDLE h;
    explicit Handle(HANDLE value=nullptr):h(value){}
    ~Handle(){if(h)CloseHandle(h);}
    Handle(const Handle&)=delete;
    Handle& operator=(const Handle&)=delete;
};
static void check(bool passed,const char* message){
    if(!passed)throw std::runtime_error(message);
}
static DWORD child_mode(const wchar_t* mode,const wchar_t* pid,const wchar_t* created){
    Handle game(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,hud161::read_pid(pid)));
    const auto owner=hud161::identify(game.h);
    if(std::to_wstring(owner.created)!=created)return 19;
    Handle ready(OpenEventW(EVENT_MODIFY_STATE,FALSE,owner.name(L"ready-fixture").c_str()));
    Handle finish(OpenEventW(SYNCHRONIZE,FALSE,owner.name(L"finish-fixture").c_str()));
    if(!ready.h||!finish.h)return 20;
    if(!wcscmp(mode,L"exit-zero"))return 0;
    if(!wcscmp(mode,L"late-error")){Sleep(1650);return 7;}
    if(!wcscmp(mode,L"delayed-ready"))Sleep(1650);
    if(wcscmp(mode,L"silent")&& !SetEvent(ready.h))return 21;
    return WaitForSingleObject(finish.h,10000)==WAIT_OBJECT_0?0:22;
}
int wmain(int argc,wchar_t** argv){
    try{
        if(argc==4)return int(child_mode(argv[1],argv[2],argv[3]));
        const auto owner=hud161::identify(GetCurrentProcess());
        Handle ready(CreateEventW(nullptr,TRUE,FALSE,owner.name(L"ready-fixture").c_str()));
        Handle finish(CreateEventW(nullptr,TRUE,FALSE,owner.name(L"finish-fixture").c_str()));
        check(ready.h&&finish.h,"Cannot create fixture events");
        wchar_t self[32768];check(GetModuleFileNameW(nullptr,self,32768)>0,"Missing fixture path");
        struct Scenario {const wchar_t* mode;DWORD deadline;hud161::Startup expected;DWORD exit;bool wrong_stamp;};
        const Scenario trials[]={
          {L"exit-zero",5000,hud161::Startup::Exited,0,false},
          {L"late-error",5000,hud161::Startup::Exited,7,false},
          {L"delayed-ready",5000,hud161::Startup::Ready,0,false},
          {L"silent",100,hud161::Startup::Timeout,0,false},
          {L"ready",5000,hud161::Startup::Exited,19,true},
          {L"ready",5000,hud161::Startup::Ready,0,false}
        };
        for(const auto& trial:trials){
            check(ResetEvent(ready.h)&&ResetEvent(finish.h),"Failed to reset fixture");
            auto line=L"\""+std::wstring(self)+L"\" "+trial.mode+L" "+std::to_wstring(owner.pid)+
                      L" "+std::to_wstring(owner.created+(trial.wrong_stamp?1:0));
            STARTUPINFOW info{sizeof(info)};PROCESS_INFORMATION pi{};
            check(CreateProcessW(self,line.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&info,&pi)!=FALSE,"Cannot start fixture child");
            Handle child(pi.hProcess),thread(pi.hThread);
            const auto child_id=hud161::identify(child.h);
            check(child_id.name(L"singleton")!=owner.name(L"singleton"),"Independent games share a HUD singleton");
            check(hud161::wait_for_ready(child.h,ready.h,trial.deadline)==trial.expected,"Wrong HUD startup result");
            check(SetEvent(finish.h)!=FALSE,"Cannot release child");
            // An idle HUD waits for game exit even when no window messages or timer ticks arrive.
            const ULONGLONG until=GetTickCount64()+5500;
            for(;;){
                if(GetTickCount64()>=until)throw std::runtime_error("Owner exit was not detected");
                const DWORD wake=hud161::wait_for_update(child.h,nullptr,5000);
                if(wake==WAIT_OBJECT_0)break;
                check(wake==WAIT_OBJECT_0+1,"Owner exit wait failed");
                MSG msg{};while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE))DispatchMessageW(&msg);
            }
            DWORD code=0;check(GetExitCodeProcess(child.h,&code)&&code==trial.exit,"Fixture child exit mismatch");
        }
        check(hud161::wait_for_ready(nullptr,ready.h,0)==hud161::Startup::WaitFailed,"Invalid handle accepted");
        std::puts("PASS HUD readiness: early zero, delayed error, delayed ready, timeout, owner stamp, relaunch, idle owner exit and invalid handle");
        return 0;
    }catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}
}
