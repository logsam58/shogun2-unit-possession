// Exercise the actual 303430 entry in an inert approved image. A fixture
// drain counts calls instead of starting a game or passing commands to one.
#include "../../../common/fixture_paths.h"
#include "adapter.cpp"
#include <cstdio>
namespace startup181 {
using Bytes=std::vector<unsigned char>;
static uintptr_t address(Bytes& input){return reinterpret_cast<uintptr_t>(input.data());}
static unsigned drains{},reads{};
static uintptr_t expected_env{},expected_packets{};
static void __fastcall drain(uintptr_t env,void*,uintptr_t packets,uintptr_t context){
    require(env==expected_env && packets==expected_packets && context==71,"Native batch arguments changed");
    ++drains;
}
static void observe(uintptr_t env,uintptr_t packets){
    require(env==expected_env && packets==expected_packets,"Reader lost the source batch");
    ++reads;
}
static void exercise(bool shared){
    Bytes environment(0x28400),packets(0x28100),record(0x40);
    const auto env=address(environment),wire=address(packets);
    expected_env=env;expected_packets=wire;
    unsigned descriptor[7]{};
    auto& registry=field<uintptr_t>(base,0x18d9000);
    auto& count=field<unsigned>(base,0x18d9004);
    const auto saved_registry=registry,saved_count=count;
    registry=reinterpret_cast<uintptr_t>(descriptor);
    count=1;
    field<uintptr_t>(env,0x2825c)=address(record);
    const auto entry=reinterpret_cast<commander76::CommandBatch>(base+replay147::tick_rva);
    const auto saved_batch=commander76::command_batch;
    const auto saved_observer=commander76::battle_tick181;
    const auto saved_tick=replay147::native_tick;
    commander76::command_batch=reinterpret_cast<commander76::CommandBatch>(&drain);
    commander76::battle_tick181=observe;
    replay147::native_tick=reinterpret_cast<replay147::NativeTick>(&drain);
    drains=reads=0;
    entry(env,wire,71);
    require(drains==1 && reads==unsigned(shared) && replay147::callback_tick==1 &&
        replay147::recording && replay147::recorder==address(record),"Solo replay boundary did not execute once");
    field<uintptr_t>(env,0x28248)=env;
    entry(env,wire,71);
    require(drains==2 && reads==2*unsigned(shared) && !replay147::callback_tick &&
        !replay147::recording && !replay147::recorder,"Network batch retained solo recording state");
    field<uintptr_t>(env,0x28248)=0;
    field<unsigned char>(env,0x28254)=1;
    entry(env,wire,71);
    require(drains==3 && reads==3*unsigned(shared) && replay147::playback_session==env &&
        !replay147::playback_failed,"Replay consumer did not see an uncontaminated batch");
    require(replay147::disable() && !commander76::replay_batch181.load(),"Replay failed to release its own hooks");
    if(shared){
        entry(env,wire,71);
        require(drains==4 && reads==4 && commander76::installed && !commander76::in_batch181,
            "Replay cleanup disabled the shared Commander reader");
    }
    commander76::battle_tick181=saved_observer;
    commander76::command_batch=saved_batch;
    replay147::native_tick=saved_tick;
    replay147::set_playback(0,0,replay147::Batch{},true);
    registry=saved_registry;count=saved_count;
}
static void run(const wchar_t* path){
    const auto hash=hash_file(path);
    require(hash==engine170::stock_sha||hash==engine170::bugfix_sha,"Owned supported engine required");
    const auto dll=LoadLibraryExW(path,nullptr,DONT_RESOLVE_DLL_REFERENCES);
    require(dll!=nullptr,"Could not map the fixture image");
    base=reinterpret_cast<uintptr_t>(dll);
    // An unrelated occupied replay site must not take out Commander, or
    // remove the single original trampoline during a partial rollback.
    for(int mode=0;mode<3;++mode){
        require(MH_Initialize()==MH_OK,"Cannot initialize inert hook harness");
        if(mode)require(commander76::install(base,[]()->HWND{return nullptr;},0),"Commander creation failed");
        void* occupied{};
        if(mode==2)require(MH_CreateHook(reinterpret_cast<void*>(base+replay147::copy_rva),
            reinterpret_cast<void*>(&drain),&occupied)==MH_OK,"Cannot reserve fixture-only secondary replay site");
        replay147::create();
        require(replay147::installed==(mode!=2) && replay147::shared_tick181==(mode==1),
            "Incorrect replay registration ownership");
        require(MH_EnableHook(MH_ALL_HOOKS)==MH_OK,"Cannot enable isolated registrations");
        if(mode!=2)exercise(mode!=0);
        else require(commander76::installed && !commander76::replay_batch181.load() &&
            MH_DisableHook(reinterpret_cast<void*>(base+replay147::copy_rva))==MH_OK,
            "Replay error removed a registration it did not own");
        require(commander76::disable() && MH_Uninitialize()==MH_OK,"Failed to retire isolated hooks");
        for(const auto& sig:commander76::signatures)
            require(!std::memcmp(reinterpret_cast<const void*>(base+sig.rva),sig.bytes,sig.size),
                "Commander hook prologue not restored");
    }
    require(FreeLibrary(dll)!=0,"Could not unmap fixture image");
    std::puts("PASS startup181: shared Commander and replay drain, standalone replay, foreign site refusal, full restoration");
}
} // namespace startup181
int wmain(int argc,wchar_t** argv){
    try{
        require(argc==1||argc==3,"Supply a fixture directory via SHOGUN2_GAME_DIR or pass stock and reviewed paths");
        if(argc==1)startup181::run(fixture_paths::engine());
        else{startup181::run(argv[1]);startup181::run(argv[2]);}
        return 0;
    }catch(const std::exception& e){std::fprintf(stderr,"FAIL startup181 %s\n",e.what());return 1;}
}
