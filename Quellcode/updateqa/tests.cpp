#include "../CM_StepControl/LocalUpdate.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
using Bytes=std::vector<uint8_t>;
struct Fixture{
 LocalUpdate handler;
 HTTPUpload u;
 Fixture(const Bytes& file){Update=UpdateMock{};ESP=EspMock{};u.contentLength=file.size()+222;u.filename="test.cmu";}
 void deliver(const Bytes& file,size_t chunk=2048,bool auth=true,bool sendEnd=true){
  u.status=UPLOAD_FILE_START;u.totalSize=0;
  handler.receive(u,auth);
  u.status=UPLOAD_FILE_WRITE;
  for(size_t i=0;i<file.size();i+=chunk){
   const auto n=std::min(chunk,file.size()-i);
   std::memcpy(u.buf,&file[i],n);u.currentSize=n;
   handler.receive(u,auth);
   u.totalSize+=n;
  }
  if(sendEnd){u.status=UPLOAD_FILE_END;handler.receive(u,auth);}
  assert(!Update.commits);
 }
 void reject(bool auth=true){
  assert(!handler.finish(auth)&&!Update.commits&&!Update.active);
  assert(handler.message()[0]);
  handler.reset();
 }
};
int main(int argc,char** argv){
 assert(argc==2 || argc==3);
 std::ifstream input(argv[1],std::ios::binary);
 Bytes x((std::istreambuf_iterator<char>(input)),std::istreambuf_iterator<char>());
 assert(x.size()>8200);
 if(argc==3){
  std::ifstream old(argv[2],std::ios::binary);
  Bytes legacy((std::istreambuf_iterator<char>(old)),std::istreambuf_iterator<char>());
  assert(legacy.size()>8200);
  Fixture v(legacy);v.deliver(legacy);v.reject();
  puts("PASS valid legacy firmware package rejected on TMC2209 target");
 }
 // Ein Paket mit altem Kennungspräfix darf trotz passendem Hash
 // keinen Commit auf der neueren Hardware auslösen.
 {
  Bytes z=x;
  const uint32_t pos=z[12]+(uint32_t(z[13])<<8)+(uint32_t(z[14])<<16)+(uint32_t(z[15])<<24);
  constexpr size_t prefix=sizeof("CM-StepControl:NodeMCU:4M:OTA1")-1;
  assert(48+pos+prefix<z.size()); z[48+pos+prefix]=0;
  br_sha256_context sha; br_sha256_init(&sha);
  br_sha256_update(&sha,z.data()+48,z.size()-48); br_sha256_out(&sha,z.data()+16);
  Fixture f(z);f.deliver(z);f.reject();
  puts("PASS missing TMC2209 marker rejected even with matching transfer hash");
 }
 for(size_t n:{1,3,15,16,47,48,49,1001,2048}){
  Fixture f(x);f.deliver(x,n);
  assert(Update.active && Update.body.size()==x.size()-48-16);
  assert(f.handler.finish(true));
  assert(Update.commits==1&&!Update.active);
  assert(Update.body==Bytes(x.begin()+48,x.end()));
  assert(!f.handler.finish(true)&&Update.commits==1);
  f.handler.reset();assert(Update.commits==1);
 }
 puts("PASS 9 chunk sizes incl. 1 byte, exact BIN, commit once after final POST");
 for(size_t i:std::vector<size_t>{0,8,11,12,16,47,48,49,50,51,48+4096,48+4097,48+0x1010,48+0x1018,x.size()-1}){
  Bytes z=x;z[i]^=1;
  Fixture f(z);f.deliver(z);f.reject();
 }
 for(size_t cut:std::vector<size_t>{0,1,48,49,4096,x.size()-16,x.size()-1}){
  Fixture f(x);f.deliver(Bytes(x.begin(),x.begin()+cut));f.reject();
 }
 {Bytes z=x;z.push_back(1);Fixture f(z);f.deliver(z);f.reject();}
 {Fixture f(x);f.u.name="wrong";f.deliver(x);f.reject();assert(!Update.attempts);}
 {Fixture f(x);f.u.filename="wrong.bin";f.deliver(x);f.reject();assert(!Update.attempts);}
 {Fixture f(x);f.deliver(x);f.deliver(x);f.reject();assert(Update.attempts==1);}
 {Fixture f(x);f.deliver(x,2048,true,false);f.reject();}
 {Fixture f(x);f.reject();}
 {Fixture f(x);f.deliver(x);f.u.status=UPLOAD_FILE_ABORTED;f.handler.receive(f.u,true);f.reject();}
 {Fixture f(x);f.deliver(x);f.handler.reset();assert(!Update.commits&&!Update.active);f.deliver(x);assert(f.handler.finish(true));}
 puts("PASS damaged fields, hash mismatch, size limits, truncated/extra/duplicate, abort after last block, cleanup and retry");
 {Fixture f(x);f.deliver(x,2048,false);f.reject();assert(!Update.attempts);}
 {Fixture f(x);f.deliver(x);f.reject(false);}
 {Fixture f(x);f.u.status=UPLOAD_FILE_START;f.handler.receive(f.u,true);
  f.u.status=UPLOAD_FILE_WRITE;f.u.currentSize=99;memcpy(f.u.buf,x.data(),99);
  f.handler.receive(f.u,true);assert(Update.active);f.u.totalSize+=99;
  f.handler.receive(f.u,false);f.reject();}
 {Fixture f(x);f.u.contentLength=0;f.deliver(x);f.reject();}
 {Fixture f(x);f.u.contentLength=12345678;f.deliver(x);f.reject();}
 {Fixture f(x);ESP.chip=1000000;f.deliver(x);f.reject();assert(!Update.attempts);}
 {Fixture f(x);ESP.sketch=0;f.deliver(x);f.reject();assert(!Update.attempts);}
 {Fixture f(x);ESP.space=x.size()-49;f.deliver(x);f.reject();assert(!Update.attempts);}
 {Fixture f(x);Update.failStart=true;f.deliver(x);f.reject();}
 {Fixture f(x);Update.limit=8000;f.deliver(x);f.reject();}
 {Fixture f(x);Update.limit=x.size()-49;f.deliver(x);f.reject();}
 {Fixture f(x);Update.failEnd=true;f.deliver(x);f.reject();}
 puts("PASS authorization loss at start/mid/end, board mismatch, short space, simulated flash failures");
}
