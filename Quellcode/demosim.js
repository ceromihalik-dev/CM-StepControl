// Nur die lokale Vorschau: flüchtiges Modell ohne Netzwerk und ohne Speicherung.
const demo = (() => {
 const label='Weihnachtspyramide';
 const s={k:1,time:0,reason:0,dir:1,rpm:3,done:0,total:0,free:0,restart:0,armed:0,wait:0,deg:90,
          fault:0,lan:'',sta:0,ap:1,direct:1,ssid:'',net:0,apname:label,apcurrent:label,
          open:0,public:0,setup:1,maintain:0,me:0,le:0,ms:960,mt:1320,md:127,ls:960,lt:1320,ld:127,pc:255,pr:5,pd:1,
          utc:0,clock:0,autoRun:0,light:-1,flash:0,glitches:0,ota:0};
 let t=0,lastKeep=0,steps=0,learned=-1,listenTime=0;
 const raw=__CODES__, codes={};
 const hex=n=>n.toString(16).padStart(2,'0').toUpperCase();
 function command(id){return '00FF'+hex(raw[id])+hex(raw[id]^255)}
 let lastMinute=-1,previous=null;
 function halt(why){
   if(s.autoRun&&previous)Object.assign(s,previous);
   s.autoRun=0;s.reason=why;s.armed=0;s.k++;
 }
 function scheduleDemo(){
  if(!s.clock)return;
  s.utc=Math.floor(Date.now()/1000);
  const min=Math.floor(s.utc/60);
  if(min===lastMinute)return;
  const previousMinute=lastMinute;lastMinute=min;
  if(previousMinute<0)return;
  const z=Object.fromEntries(new Intl.DateTimeFormat('en-GB',{timeZone:'Europe/Berlin',hour:'2-digit',minute:'2-digit',weekday:'short',hourCycle:'h23'}).formatToParts(new Date()).map(x=>[x.type,x.value]));
  const day=['Mon','Tue','Wed','Thu','Fri','Sat','Sun'].indexOf(z.weekday);
  const m=+z.hour*60+(+z.minute);
  for(const p of ['m','l']){
   if(!s[p+'e'])continue;
   const a=s[p+'s'],b=s[p+'t'],mask=s[p+'d'];
   const on=m===a&&(mask&(1<<day));
   const off=m===b&&(mask&(1<<((day+7-(a>b?1:0))%7)));
   if(p==='m'){
    if(off&&s.autoRun)halt(3);
    if(on&&s.reason!==1){
     previous={free:s.free,deg:s.deg,rpm:s.rpm,dir:s.dir,restart:s.restart};
     Object.assign(s,{reason:1,autoRun:1,free:1,rpm:s.pr,dir:s.pd,deg:0,total:0,done:0,restart:0});
     s.k++;steps=0;
    }
   }else if((on||off)&&s.light>=0)s.light=on?1:0;
  }
 }
 function frame(args){
  const now=performance.now();s.time=Math.round(now);
  if(s.reason===1){
   const next=s.free?now:Math.min(now,lastKeep+1600);
   steps+=s.rpm*4096*Math.max(0,next-t)/60000;
   s.done=Math.floor(steps);
   if(s.total && s.done>=s.total){s.done=s.total;halt(2)}
   else if(!s.free&&now-lastKeep>=1600)halt(4);
  }
  t=now;scheduleDemo();
  let ok=true;
  const op=args&&args.op;
  if(op==='stop')halt(3);
  else if(op==='program'){
   for(const k of ['me','ms','mt','md','le','ls','lt','ld','pr','pd','pc'])s[k]=+args[k];
   s.k++;
  }else if(op==='clock'){
   s.utc=+args.utc;s.clock=1;lastMinute=Math.floor(s.utc/60);
  }else if(op==='lamp'){s.light=+args.light}
  else if(op==='start'){
   ok=s.reason!==1&&args.k===s.k;
   if(ok){
    s.k++;lastKeep=now;steps=0;learned=-1;
    Object.assign(s,{reason:1,dir:+args.dir,rpm:+args.rpm,total:Math.round(+args.deg*4096/360),done:0,
                     free:+args.free,restart:+args.restart,armed:+args.restart,deg:+args.deg});
   }
  }else if(op==='speed'||op==='keep'){
   ok=s.reason===1&&args.k===s.k;
   if(ok){s.rpm=+args.rpm;lastKeep=now}
  }else if(op==='wifi'&&s.reason!==1){
   Object.assign(s,{sta:+args.sta,ssid:args.sta?'Beispiel-WLAN':'',net:args.sta?2:0,
                   lan:args.sta?'192.0.2.3':'',open:+args.open,public:+args.public});
  }
  return {s:{...s},ok};
 }
 function ir(id,op,code){
  const now=performance.now();
  if(op==='send'&&+id===3&&s.light>=0)s.light=1-s.light;
  if(op==='learn'){learned=id;listenTime=now}
  if(op==='cancel'||op==='save')learned=-1;
  if(op==='save'){
   if(code==='00000000')delete codes[id];
   else codes[id]=code;
  }
  const listen=learned===id&&now-listenTime<750;
  const rx=learned===id&&!listen?'10EF'+hex(raw[id])+hex(raw[id]^255):'';
  return {ok:1,id,code:codes[id]||command(id),custom:+!!codes[id],listen:+listen,rx,profile:0};
 }
 return {frame,ir};
})();
async function request(args){return demo.frame(args)}
async function irFetch(id,op='',code=''){return demo.ir(id,op,code)}
function saveNetwork(){
 if(!online||pending||busy(data))return;
 netDirty=false;
 sync(demo.frame({op:'wifi',sta:sta.checked,open:openAP.checked,
                  public:openAP.checked&&openControls.checked}).s);
 render();
 message('Nur in dieser Vorschau geändert. Beim Neuladen gelten wieder die Beispieldaten.',true);
}
