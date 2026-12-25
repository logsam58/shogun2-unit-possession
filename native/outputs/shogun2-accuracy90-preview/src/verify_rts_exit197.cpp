// Relocated production camera setter + native interpolation tracks.
// Test providers stand in for the map, terrain bounds and FPS toggle.
#define main retained_rts_fixture100
#include "verify_native_commands100.cpp"
#undef main
static float __fastcall upper197(void*,void*){return 150.f;}
static float __fastcall lower197(void*,void*){return 2.f;}
static float __fastcall ground197(void*,void*,const float*){return 10.f;}

static void __fastcall toggle197(void* object,void*,unsigned enabled197){
 require(!enabled197,"Unexpected possession entry");
 auto manager=reinterpret_cast<uintptr_t>(object);
 field<uintptr_t>(manager,0x8e0)=field<uintptr_t>(manager,0x8cc);
}
int main(){SetUnhandledExceptionFilter(&fault100);try{
 for(unsigned trial=0;trial<5;++trial){
  NativeFixture100 f;using P=NativeFixture100;
  const auto manager=P::ptr(f.manager),actor=P::ptr(f.actor),camera=P::ptr(f.camera);
  std::vector<unsigned char> storage(0x500);
  const auto overhead=P::ptr(storage),vt=base+0x15d1a74;
  require(field<uintptr_t>(vt,0xc0)==base+0x323860,"Native camera setter moved");
  field<uintptr_t>(vt,0x150)=reinterpret_cast<uintptr_t>(&ground197);
  field<uintptr_t>(vt,0x14c)=reinterpret_cast<uintptr_t>(&ground197);
  field<uintptr_t>(vt,0x144)=reinterpret_cast<uintptr_t>(&lower197);
  field<uintptr_t>(vt,0x148)=reinterpret_cast<uintptr_t>(&upper197);
  require(field<uintptr_t>(vt,0x10c)==base+0x293cd0,"Native map limits moved");
  float bounds[10]={0,0,0,0,0,0,-1000.f,trial==3?-80.f:-1000.f,1000.f,1000.f};
  field<uintptr_t>(overhead,0)=vt;
  field<float>(overhead,0x88)=trial==4?-.8f:-1.56f;field<float>(overhead,0x8c)=1.56f;
  field<uintptr_t>(overhead,0x178)=reinterpret_cast<uintptr_t>(bounds);
  field<uintptr_t>(manager,0x8cc)=overhead;
  field<uintptr_t>(manager,0x8e4)=camera;
  original_toggle=reinterpret_cast<Toggle>(&toggle197);
  rts90::Pose entry{{-900.f,10.f,22.f},{-900.f,3.f,33.f},{0,1,0},.83f};
  for(auto p:{overhead,manager}){
   write_rts_pose90(p,entry);
   field<unsigned char>(p,0xa4)=1;
   field<float>(p,0x30)=1.5f;
  }
  if(trial!=2){
   field<uintptr_t>(manager,0x8e0)=overhead;
   require(save_rts_view90(environment,manager),"Capture regular RTS");
   field<uintptr_t>(manager,0x8e0)=camera;
  }
  remember_rts_subject197();
  field<float>(actor,0x48)=150.f;field<float>(actor,0x4c)=23.f;field<float>(actor,0x50)=-75.f;
  remember_rts_subject197();
  require(rts_view90.exit_ground.active,"No verified endpoint");
  field<float>(actor,0x48)=NAN;
  remember_rts_subject197();
  field<float>(actor,0x48)=810.f;
  field<unsigned>(actor,0x1c8)=800;
  remember_rts_subject197();
  field<unsigned>(actor,0x1c8)=0;
  if(trial==1){
   begin_death_view();
   remember_rts_subject197();
  }
  relinquish();
  rts_pending90=rts_generation90;
  restore_rts_on_window90();
  require(!rts_view90.active&&rts_restores90==trial+1,"Expected one native placement");
  for(auto p:{overhead,manager}){
   auto v=read_rts_pose90(p);
   require(v.target[0]==150.f&&v.target[1]==23.f&&v.target[2]==-75.f,"Exit focus belonged to another position");
   require(v.eye[0]==150.f&&v.eye[1]==55.f&&(trial==4?v.eye[2]<-105.f:v.eye[2]==(trial==3?-80.f:-91.f))&&v.fov==entry.fov,"Overhead heading/zoom");
   require(!field<unsigned char>(p,0xa4),"Old matrix override active");
  }
  require(field<float>(overhead,0x180)==45.f&&field<float>(overhead,0x184)==150.f&&
          std::abs(field<float>(overhead,0x1a4)+75.f)<.01f,"Stale height or interpolation");
 }
 std::cout<<"PASS: native RTS setter, manual and death exit, existing FPS entry, last valid position, native map-edge and pitch limits, camera caches and interpolation.\n";
 return 0;
 }catch(const std::exception& error){std::cerr<<error.what()<<"\n";return 1;}}
