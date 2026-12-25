
#define S2UP_CONTEXT181_EMBEDDED 1
#include "verify_context_backend181.cpp"
#include "../../native/deck/remote_input155.h"
#include <algorithm>
#include <atomic>
#include <thread>
#include <vector>

struct CountingInput : ContextSteam181 {
    unsigned starts{},stops{},layouts{};
    bool init(bool value) override {++starts;return ContextSteam181::init(value);}
    bool shutdown() override {++stops;return ContextSteam181::shutdown();}
    bool manifest(const char* path) override {
        assert(std::string(path)=="fixture.vdf");
        ++layouts;
        return ContextSteam181::manifest(path);
    }
};

int wmain(int argc,wchar_t** argv){
    assert(argc==2||argc==3);
    const bool local=argc==3&&std::wstring(argv[2])==L"Local";
    const HMODULE steam=LoadLibraryW(argv[1]);
    assert(steam);
    auto publish_session=reinterpret_cast<void(__cdecl*)(uint32_t,uint32_t,bool,int)>(GetProcAddress(steam,"FixtureRemote130"));
    assert(publish_session);
    auto mode=reinterpret_cast<void(__cdecl*)(int)>(GetProcAddress(steam,"FixtureMode192"));
    assert(mode);
    mode(local?1:0);
    publish_session(local?0:17,local?0:17,false,14);
    assert(device192::select()&&device192::enabled()&&device192::streaming()==!local);
    using remote155::Channel;
    using remote155::clock_us;
    using Result=Channel::Result;
    const auto window=reinterpret_cast<HWND>(1);
    const auto replacement=reinterpret_cast<HWND>(2);
    auto status=BackendState::Idle;
    Frame frame;

    {
        Channel channel;
        Channel::Request old;
        Channel::Request active;
        const uint64_t now=1000000;
        assert(channel.receive(window,Context::RTS,[&]{return now;},frame,status)==Result::Reset);
        assert(channel.request(old));
        assert(!channel.request(active));
        assert(channel.receive(replacement,Context::Campaign,[&]{return now;},frame,status)==Result::Reset);
        assert(!channel.publish(old,{},BackendState::Ready,true));
        assert(channel.request(active)&&active.window==replacement&&active.context==Context::Campaign);
        Frame sampled;
        sampled.epoch=1;sampled.sequence=1;sampled.connected=true;sampled.native_bindings=true;
        sampled.source=Source::SteamInput006;sampled.focused=true;sampled.sample_us=now;
        assert(channel.publish(active,sampled,BackendState::Ready,true));
        assert(channel.receive(replacement,Context::Campaign,[&]{return now+35001;},frame,status)==Result::Unavailable);
        assert(channel.request(active));
        sampled.sample_us=now+50000;
        assert(channel.publish(active,sampled,BackendState::Ready,true));
        assert(channel.receive(replacement,Context::Campaign,[&]{return now+40000;},frame,status)==Result::Unavailable);
        assert(channel.request(active));
        assert(channel.publish(active,sampled,BackendState::Ready,true));
        assert(channel.receive(replacement,Context::Campaign,[&]{return now+50001;},frame,status)==Result::Ready);
        assert(channel.receive(replacement,Context::Campaign,[&]{return now+50002;},frame,status)==Result::Pending);
        assert(channel.receive(replacement,Context::Campaign,[&]{return now+85001;},frame,status)==Result::Unavailable);
        assert(channel.request(active));
        // A reply published after the caller scheduled the poll is fresh
        // when the reader actually gets the lock. Preserve held LT.
        uint64_t observed=now+90000;
        auto clock=[&]{return observed;};
        sampled.sequence++;sampled.left_trigger=1.0f;sampled.sample_us=observed+1;
        assert(channel.publish(active,sampled,BackendState::Ready,true));
        observed+=2;
        assert(channel.receive(replacement,Context::Campaign,clock,frame,status)==Result::Ready);
        assert(frame.left_trigger==1.0f&&frame.sample_us==observed-1);
        assert(channel.request(active));
        channel.clear();
        assert(!channel.publish(active,sampled,BackendState::Ready,true));
        assert(!channel.request(old));
    }

    Channel channel;
    CountingInput mock;
    mock.remote=local?0:17;
    const HANDLE stop=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    const HANDLE initial=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    const HANDLE reply=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    assert(stop&&initial&&reply&&channel.wake());
    std::atomic<uint64_t> replied_generation{0};
    uint64_t expected_generation=0;
    std::thread worker([&]{
        SteamBackend sampler;
        assert(sampler.select_context(Context::Campaign));
        assert(sampler.initialize({&mock},"fixture.vdf",true));
        Frame f;
        assert(sampler.sample(clock_us(),true,f));
        assert(SetEvent(initial));
        const HANDLE waits[]{stop,channel.wake()};
        for(;;){
            const auto result=WaitForMultipleObjects(2,waits,FALSE,INFINITE);
            if(result==WAIT_OBJECT_0)break;
            assert(result==WAIT_OBJECT_0+1);
            Channel::Request request;
            if(!channel.request(request))continue;
            assert(sampler.select_context(request.context));
            const bool usable=sampler.sample(clock_us(),true,f);
            if(channel.publish(request,f,sampler.state(),usable)){
                replied_generation.store(request.generation);
                assert(SetEvent(reply));
            }
        }
        assert(sampler.close());
    });
    assert(WaitForSingleObject(initial,5000)==WAIT_OBJECT_0);
    std::vector<uint64_t> timing;
    uint64_t previous_epoch=0,previous_sequence=0;
    for(unsigned round=0;round<100;++round){
        for(const auto context:{Context::RTS,Context::Possession,Context::Menu,Context::Campaign}){
            const auto began=clock_us();
            assert(channel.receive(window,context,[&]{return began;},frame,status)==Result::Reset);
            // Consuming a frame also requests another sample. A notification
            // for that old context can outlive Reset. Only wait for the new
            // generation, with the same total timeout and first-frame checks.
            ++expected_generation;
            const auto deadline=GetTickCount64()+5000;
            do{
                const auto now=GetTickCount64();
                assert(now<deadline);
                assert(WaitForSingleObject(reply,DWORD(deadline-now))==WAIT_OBJECT_0);
            }while(replied_generation.load()!=expected_generation);
            const auto completed=clock_us();
            assert(channel.receive(window,context,[&]{return completed;},frame,status)==Result::Ready);
            assert(status==BackendState::Ready&&frame.sequence>previous_sequence&&frame.epoch>previous_epoch);
            previous_sequence=frame.sequence;
            previous_epoch=frame.epoch;
            timing.push_back(completed-began);
        }
    }
    assert(SetEvent(stop));
    worker.join();
    for(HANDLE h:{stop,initial,reply})assert(CloseHandle(h));
    assert(mock.starts==1&&mock.layouts==1&&mock.stops==1);
    std::sort(timing.begin(),timing.end());
    std::cout<<"PASS "<<(local?"local Deck":"Remote Play")<<" handoff: "<<timing.size()<<" first-sample action-set transitions, one Init, one manifest, one final Shutdown"
             <<"; fake API round trip median "<<timing[timing.size()/2]<<" us, p95 "<<timing[timing.size()*95/100]
             <<" us, max "<<timing.back()<<" us\n";
}
