#define SHARE
#include "run.cpp"
int main(){
 assert(!initDevice());
 auto req=[](String arg,int status){
   String q=arg+"&k="+std::to_string(motor.key)+"&at="+std::to_string(millis());
   call(q.c_str(),0);assert(code()==status);
 };
 auto dim=[&](int a,int b,int expect=200){req("op=dim&inside="+std::to_string(a)+"&candles="+std::to_string(b),expect);};
 assert(ledBoard.connected&&oeLevel==HIGH&&Wire.raw[0xfe]==5&&Wire.raw[9]==16&&Wire.raw[13]==16);
 assert(store.cfg.sceneI==65&&store.cfg.sceneC==80);
 for(int v=0;v<=100;++v){
   dim(v,100-v);assert(oeLevel==LOW);
   for(int i=0;i<2;++i){
     int r=6+i*4,l=i?100-v:v;
     assert(Wire.raw[r]==0&&Wire.raw[r+1]==(l==100?0x10:0));
     int off=Wire.raw[r+2]+(Wire.raw[r+3]<<8);
     assert(off==(l==0?4096:(l==100?0:(l*4096+50)/100)));
   }
 }
 dim(0,0);assert(oeLevel==HIGH);
 dim(-1,0,400);dim(101,1,400);
 req("op=dim&inside=50",400);assert(oeLevel==HIGH);
 server.xstep="x";dim(1,1,403);server.xstep="1";
 assert(oeLevel==HIGH);
 req("op=lightSave&inside=0&candles=77",200);
 int saved=ESP.writes;reboot(0);
 assert(store.cfg.sceneI==0&&store.cfg.sceneC==77&&oeLevel==HIGH);
 req("op=lightSave&inside=0&candles=77",200);assert(ESP.writes==saved);
 puts("PASS 101 PWM levels both channels, FULL_ON/OFF, invalid/API header, presets and startup");
 req("op=start&free=1&restart=0&deg=0&dir=1&rpm=8",200);
 saved=ESP.writes;
 for(int v=0;v<=100;++v){dim(100-v,v);increment(50000);}
 assert(motor.active&&motor.done>1000&&saved==ESP.writes&&oeLevel==LOW);
 req("op=lightSave&inside=15&candles=77",409);
 assert(motor.active);req("op=stop",200);
 assert(oeLevel==LOW&&ledBoard.candles==100);
 dim(48,55); Wire.present=false;increment(2100000);
 assert(!ledBoard.connected&&oeLevel==HIGH);dim(44,55,503);
 reboot(0);assert(!ledBoard.connected&&oeLevel==HIGH);unsigned transfers=Wire.xfer;
 increment(60000000);assert(Wire.xfer==transfers);
 Wire.present=true;req("op=lightProbe",200);assert(ledBoard.connected&&oeLevel==HIGH);
 dim(80,34);Wire.raw[1]=0;increment(2100000);
 assert(!ledBoard.connected&&oeLevel==HIGH);
 puts("PASS running motor, no extra flash writes, independent stop, absent board, retry, lost configuration");
}
