#include "../CM_StepControl/Network.h"
#include <iostream>
using std::cout;
StepNetwork net;
void after(uint32_t elapsed){clockMs+=elapsed;net.loop();}
void reset(){net=StepNetwork{};WiFi=MockNetwork{};MDNS=MockMdns{};clockMs=0;}
void boot(bool setup=false){net.begin("new-key-123",true,"Mein WLAN","my-password",setup);}
int main(){
  IPAddress ap(192,168,4,1),phone(192,168,4,100),lan(192,168,178,42);
  net.begin("secure-key",false,"","");
  assert(net.status()==0 && net.ap() && WiFi.mode==WIFI_AP && WiFi.key=="secure-key");
  assert(net.direct(ap,phone)&&!net.direct(lan,phone)&&!net.direct(ap,lan));
  assert(net.lan().empty()&&!WiFi.save);
  WiFi.clients=1;net.begin("changed-key",false,"","");
  assert(WiFi.clients==0&&net.ap()&&WiFi.key=="changed-key");
  after(120000);assert(WiFi.staTries==0&&net.ap());
  cout<<"PASS direct access, password rotation and peer checks\n";
  reset();boot();
  assert(!net.ap()&&net.status()==1&&WiFi.mode==WIFI_STA&&WiFi.ssid=="Mein WLAN");
  after(19900);assert(!net.ap());after(100);
  assert(net.status()==3&&net.ap()&&WiFi.staTries==1&&WiFi.key=="new-key-123"&&WiFi.ssid.empty());
  after(39900);assert(WiFi.staTries==1);after(100);assert(WiFi.staTries==2);
  assert(WiFi.ssid=="Mein WLAN"&&WiFi.psk=="my-password"&&net.ap());
  after(20000);assert(net.status()==3&&WiFi.staTries==2&&net.ap());
  after(40000);assert(WiFi.staTries==3&&net.ap());
  WiFi.join();after(100);
  assert(net.status()==2&&net.lan()=="192.168.178.42"&&net.ap()&&MDNS.starts==1&&MDNS.services==1);
  WiFi.clients=1;after(70000);assert(net.ap());
  WiFi.clients=0;after(59900);assert(net.ap());after(100);assert(!net.ap() && WiFi.mode==WIFI_STA);
  net.openAP();assert(net.ap()&&WiFi.mode==WIFI_AP_STA);after(50000);net.openAP();after(20000);assert(net.ap());
  after(40000);assert(!net.ap()&&net.status()==2);
  cout<<"PASS association timeout, 60s retries, mDNS, AP idle window, physical reopen\n";
  WiFi.connected=false;after(100);
  assert(net.status()==1&&net.lan().empty()&&WiFi.staTries==4);
  after(20000);assert(net.status()==3&&net.ap());
  net.begin("new-key-123",false,"oldname","oldpass!!",true);
  assert(net.ap()&&net.status()==0&&WiFi.mode==WIFI_AP&&WiFi.psk.empty()&&WiFi.ssid.empty());
  after(150000);assert(WiFi.staTries==4);
  cout<<"PASS station loss, fallback and switching back to direct only\n";
  reset();boot(true);assert(net.ap()&&net.status()==1&&WiFi.mode==WIFI_AP_STA);
  WiFi.join(IPAddress(192,168,4,26));assert(!net.direct(ap,phone));after(150);
  assert(net.status()==4&&net.lan().empty()&&net.ap()&&WiFi.mode==WIFI_AP&&net.direct(ap,phone));
  after(60000);assert(WiFi.staTries==1&&net.ap());
  boot(true);WiFi.join(IPAddress(192,168,5,27),IPAddress(255,255,254,0));after(150);
  assert(net.status()==4&&net.ap());
  boot(true);WiFi.join(IPAddress(192,168,4,132),IPAddress(255,255,255,128));after(150);
  assert(net.status()==4&&net.ap());
  boot(true);WiFi.join(IPAddress(192,168,5,132));after(150);
  assert(net.status()==2&&net.ap());
  cout<<"PASS direct setup, AP collisions for /23, /24 and /25, new configuration\n";
  reset();clockMs=UINT32_MAX-9000;boot();
  after(19900);assert(net.status()==1&&!net.ap());
  after(100);assert(net.status()==3&&net.ap());after(40000);assert(WiFi.staTries==2);
  WiFi.join();MDNS.fail=true;after(100);assert(MDNS.starts==1&&MDNS.services==0&&net.status()==2);
  MDNS.fail=false;after(10000);assert(MDNS.starts==2&&MDNS.services==1);
  cout<<"PASS millisecond wrap and mDNS retry\n";
  reset();WiFi.apFails=true;
  net.begin("",false,"","");
  assert(!net.ap()&&WiFi.mode==0&&WiFi.apTries==1);WiFi.apFails=false;after(5000);
  assert(net.ap()&&WiFi.mode==WIFI_AP&&WiFi.apTries==2&&WiFi.key==KENNWORT);
  net.begin("bad",true,"network","");
  assert(WiFi.key==KENNWORT&&net.ap()&&net.status()==0&&WiFi.staTries==0);
  cout<<"PASS AP failure retry and invalid configuration defaults\n";

  reset();
  net.begin("private-key",false,"","",false,"Werkstatt",true);
  assert(net.ap()&&net.isOpen()&&WiFi.key.empty()&&WiFi.apname=="Werkstatt");
  WiFi.clients=1;net.secureSetup();
  assert(WiFi.clients==0&&net.maintenance()&&!net.isOpen()&&WiFi.key=="private-key"&&WiFi.apname=="Werkstatt-Setup");
  net.begin("private-key",false,"","",true,"Mein WLAN",true);
  assert(net.ap()&&!net.maintenance()&&net.isOpen()&&WiFi.apname=="Mein WLAN");
  net.begin("private-key",true,"Router","router123",false,"Beleuchtung",true);
  after(21000);assert(net.ap()&&net.status()==3&&WiFi.key.empty()&&WiFi.apname=="Beleuchtung");
  net.secureSetup();assert(!net.isOpen()&&WiFi.key=="private-key"&&WiFi.apname=="Beleuchtung-Setup");
  net.begin("private-key",false,"","",false,"1234567890123456789012345ÖÄ",true);
  net.secureSetup();assert(WiFi.apname=="1234567890123456789012345-Setup");
  net.begin("bad",false,"","",true,"Invalid",true);
  assert(!net.isOpen()&&WiFi.key==KENNWORT);
  net.begin("good-key",false,"","",true,"",true);
  assert(!net.isOpen()&&WiFi.key=="good-key"&&WiFi.apname==NETZ);
  cout<<"PASS custom SSID, open wireless, password preservation, fallback, protected setup, UTF-8 suffix, guardrails\n";
}
