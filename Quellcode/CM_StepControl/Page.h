#pragma once
const char PAGE[] PROGMEM = R"CMWEB(<!doctype html>
<html lang="de"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<meta name="theme-color" content="#0e382d"><title>Weihnachtspyramide</title>
<link rel="icon" sizes="32x32" type="image/png" href="/favicon-32.png">
<link rel="icon" sizes="192x192" type="image/png" href="/favicon-192.png">
<link rel="apple-touch-icon" sizes="180x180" href="/apple-touch-icon.png">
<meta name="apple-mobile-web-app-title" content="Pyramide">
<meta name="author" content="C. Mihalik">
<style>
:root{color-scheme:light;--green:#164939;--wine:#9d2331;--ink:#19392e;--gold:#e8c079;--muted:#635f50;--paper:#fcf5e4;--line:#deccab;--page:19px;--serif:Georgia,"Times New Roman",serif}
*{box-sizing:border-box}
[hidden]{display:none!important}
body{margin:0;color:var(--ink);font:16px/1.36 -apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif;font-variant-numeric:tabular-nums;background:#092e25}
main{width:min(100%,480px);position:relative;margin:0 auto;padding:0 var(--page) max(16px,env(safe-area-inset-bottom));background:var(--paper);min-height:100svh}
svg{display:block;width:100%;height:100%;overflow:visible}
.defs{width:0;height:0;position:absolute;overflow:hidden}
header{margin:0 calc(-1 * var(--page));height:clamp(195px,54vw,256px);position:relative;overflow:hidden;background:radial-gradient(ellipse at 42% 100%,#37715b 0,#134936 48%,#082f25 95%);color:var(--paper)}
header:before{content:"";position:absolute;inset:0;background:radial-gradient(circle at 21% 37%,#fff5cd 0 1px,transparent 1.4px) 0 0/79px 87px,radial-gradient(circle at 71% 71%,#e0e6c6 0 .7px,transparent 1.3px) 0 0/53px 76px;opacity:.49}
.land,.sprigs,.drive{position:absolute;inset:0;pointer-events:none}
.land{top:0;bottom:-1px}.sprigs{height:auto}
h1{position:relative;margin:0 auto;padding-top:3.1%;width:73%;font:700 italic 28px var(--serif);text-align:center;line-height:1;color:#fff4d9}
h1 svg{height:auto}h1 span{position:absolute;overflow:hidden;width:1px;height:1px;clip-path:inset(50%)}
.connection{display:flex;align-items:center;justify-content:center;gap:12px;position:relative;margin:3px 0 0;font-size:12px;font-weight:550;letter-spacing:.045em}
.connection:before,.connection:after{content:"";height:1px;width:32px;background:linear-gradient(90deg,transparent,#ddbb73)}.connection:after{transform:rotate(180deg)}
#conn{display:flex;align-items:center;gap:7px;color:#ffbe92}#conn.ok{color:#fff3d3}
#conn:before{content:"";width:7px;height:7px;border-radius:50%;background:#ff985b;box-shadow:0 0 6px #fdbd5a80}#conn.ok:before{background:#a9e499;box-shadow:0 0 7px #b5e89790}
.dial{position:absolute;left:5.5%;bottom:3.1%;height:67.5%;width:45%}
#axis{transform-origin:0 0;transform-box:view-box;transition:transform .36s linear}
.reading{position:absolute;left:50%;right:7%;top:53%;transform:translateY(-50%);text-align:center}
.orn{height:18px;width:90px;color:#efc674;margin:0 auto 2px}
h2,h3{font-family:var(--serif);margin:0;font-size:23px;line-height:1.13}
#mode{font-size:clamp(22px,6.8vw,31px);font-weight:500;letter-spacing:-.03em;color:#fff4d5}
#progress{color:#f3e7c7;font-size:13px;margin-top:3px;overflow-wrap:anywhere}
header.compact{height:clamp(89px,24.5vw,117px)}
.compact .land{top:32%}.compact .land svg{position:absolute;bottom:0;height:160%}
.compact .drive{display:none}.compact .land>svg>g:nth-child(-n+2){display:none}
input,button{font:inherit}
button,.angle{min-width:0;background:#fffaf0;color:var(--green);border:1px solid #d6bd92;border-radius:12px;font-weight:620;min-height:46px;padding:8px 6px;text-align:center;-webkit-tap-highlight-color:transparent;touch-action:manipulation;cursor:pointer}
button:active:not(:disabled){filter:brightness(.91);transform:translateY(1px)}
button:focus-visible,input:focus-visible,summary:focus-visible{outline:3px solid #b65b0c;outline-offset:3px}
button:disabled,input:disabled{opacity:.57;cursor:default}
nav{display:flex;align-items:stretch;margin:0 0 15px;border-bottom:1px solid var(--line);gap:10px}
nav button{flex:1;background:none;display:flex;align-items:center;justify-content:center;gap:7px;padding:5px 1px 9px;border:0;border-radius:0;color:#526455;position:relative;min-height:45px;font-size:15px}
nav button svg,.switch svg{width:21px;height:21px;fill:none;stroke:currentColor;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round;flex-shrink:0}
nav button[aria-pressed=true]{color:var(--wine);font-weight:750}
nav button[aria-pressed=true]:before{content:"";position:absolute;height:2px;bottom:-1px;background:currentColor;left:0;right:0}
nav button[aria-pressed=true]:after{content:"";position:absolute;bottom:-3px;background:currentColor;width:7px;height:7px;transform:rotate(45deg);box-shadow:0 0 0 3px var(--paper)}
.row,.pair{display:flex;align-items:center;justify-content:space-between;gap:10px}.pair>*{flex:1}
.control{margin:12px 0 16px}
.control label{font:700 21px/1.18 var(--serif);letter-spacing:-.35px}
#value{font:700 25px/1 var(--serif);color:var(--wine)}#value small{font:600 14px/1.1 -apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif}
.small{font-size:12px;color:var(--muted)}
.slider{position:relative;height:41px;margin:2px 0 0;--v:28.5714%}
.slider input{width:100%;height:100%;opacity:0;position:absolute;margin:0;cursor:pointer;z-index:1;appearance:none;-webkit-appearance:none;background:transparent}
.slider input::-webkit-slider-thumb{-webkit-appearance:none;width:28px;height:28px}
.slider input::-moz-range-thumb{width:28px;height:28px;border:none}
.track{position:absolute;top:calc(50% - 3px);left:14px;right:14px;height:6px;border-radius:10px;background:linear-gradient(to right,#a42a36 var(--v),#dfc99e var(--v))}
.track:before{content:"";position:absolute;inset:0;background:radial-gradient(circle at 1.8px center,#fffbeb 1.4px,transparent 1.7px) 0 0 / calc(100% / 7) 100%}
.ball{position:absolute;left:var(--v);top:50%;transform:translate(-50%,-50%);border-radius:50%;width:28px;height:28px;padding:4px;color:#fee4a2;background:radial-gradient(circle at 38% 25%,#cf4950,#951827 80%);box-shadow:0 0 0 2px #fff3da,0 2px 6px #56241159;border:1.5px solid #e6b365}
.slider input:focus-visible+.track .ball{outline:3px solid #714a16;outline-offset:3px}
.slider input:disabled+.track{opacity:.54}
.modes{padding:4px;border-radius:26px;background:#efe5cc;gap:4px;box-shadow:inset 0 0 0 1px #e2d2b2;margin-bottom:12px}
.modes button{min-height:42px;border-radius:24px;border:0;background:transparent;color:#4e5646;font-size:15px}
.modes button[aria-pressed=true]{background:var(--green);color:#fff7e2;box-shadow:0 2px 4px #6b54272e}
#angles{display:grid;grid-template-columns:repeat(3,1fr) 1.45fr;gap:9px}
#angles button[aria-pressed=true]{background:#f9e4d7;color:#8f1d29;box-shadow:inset 0 0 0 1px #ab3037;border-color:#ab3037}
.custom{position:relative;min-width:0}.custom span{position:absolute;top:50%;transform:translateY(-50%);right:13px;font-size:18px;color:#6b5633;pointer-events:none}
.angle{width:100%;padding:5px 15px 5px 3px;cursor:text;appearance:textfield;-moz-appearance:textfield}.angle::-webkit-inner-spin-button,.angle::-webkit-outer-spin-button{appearance:none}
#continuous{font-size:14px;color:var(--muted);padding:7px 0}
.opts{margin:16px 0;border-block:1px solid var(--line)}
.switch{font-size:15px;display:flex;align-items:center;gap:9px;min-height:52px;cursor:pointer;font-weight:520}
.switch svg{color:#82683c;width:20px;height:20px}
.switch input{flex:0 0 44px;width:44px;height:26px;appearance:none;-webkit-appearance:none;margin:0 0 0 auto;cursor:pointer;border:none;background:#aeaa94;border-radius:14px;padding:3px}
.switch input:before{content:"";display:block;width:20px;height:20px;background:#fffaf0;box-shadow:0 1px 3px #5143255e;border-radius:50%;transition:transform .14s}
.switch input:checked{background:var(--green)}.switch input:checked:before{transform:translateX(18px);background:#ffe5a7}
.switch input:disabled:checked{opacity:.88}.switch:has(input:disabled:not(:checked)){color:#706956}
.opts .switch+.switch{border-top:1px solid #e9dbc0}
.action{margin:0 0 11px}
.action button,#stop,#saveWifi{display:flex;align-items:center;justify-content:center;gap:10px;background:var(--green);color:#fff9eb;min-height:54px;font-size:18px;border:1px solid #113e2c;border-radius:11px 22px 11px 22px;box-shadow:inset 0 0 0 3px var(--green),inset 0 0 0 4px #cba765aa}
.action #right{border-radius:22px 11px 22px 11px}.action svg{height:24px;width:24px;color:#ffdf98}
#stop{width:100%;position:sticky;bottom:max(7px,env(safe-area-inset-bottom));z-index:3;--green:#9f2330;background:var(--green);border:1px solid #861922;border-radius:17px;font-size:19px;letter-spacing:.01em;box-shadow:inset 0 0 0 3px var(--green),inset 0 0 0 4px #e5ba7b,0 3px 5px #48280f24}
#stop:before{content:"";width:15px;height:15px;border-radius:3px;background:currentColor}
#notice{font-size:14px;text-align:center;margin:15px auto 0;color:var(--muted);max-width:380px;line-height:1.45}
footer{display:flex;align-items:center;justify-content:center;gap:10px;font-size:12px;color:#7a6845;margin:16px 0 0}
footer svg{width:44px;height:17px;color:#a88541}
.formBlock,.netStatus{margin:12px 0;padding:16px;background:#fffbf1;border-radius:20px 10px;border:1px solid var(--line);overflow-wrap:anywhere}
.formBlock h3{margin:0 0 6px;font-size:21px}
.netStatus{background:var(--green);color:#fff3d4;box-shadow:inset 0 0 0 4px var(--green),inset 0 0 0 5px #cca35c8a;padding:20px;border:0}
.eyebrow{font-size:11px;font-weight:650;letter-spacing:1.75px;color:#edcc8f;margin-bottom:7px}
#network{min-width:0;overflow-wrap:anywhere}
#network p,#lighting p{font-size:14px;line-height:1.46;color:var(--muted);margin:8px 0}
#network .netStatus p{color:#f3f5e6}#network .netStatus p:last-child{margin-bottom:0}
.netStatus strong{color:#ffe0a2}
.formBlock label:not(.switch){display:block;font-weight:620;font-size:14px;margin:12px 0 5px}
.formBlock input:not([type=checkbox]){background:#fffcf6;color:var(--ink);width:100%;border-radius:8px;border:1px solid #bcad8f;min-height:45px;padding:10px 11px}
.formBlock input::placeholder{color:#766d5d}
#network #warning,#network #netLock:not(:empty),#network #wifiMsg:not(:empty),#lighting .warn,#notice.warn{color:#8e2020;padding:9px 11px;background:#fae3d4;border-radius:10px}
#network #wifiMsg.ok{background:#e5efdc;color:#104331}
#network #wifiMsg{white-space:pre-line}
#saveWifi{margin:14px 0;width:100%;border-radius:15px}
#openOpts{border-top:1px solid var(--line)}
#lighting .remoteHead{position:sticky;top:0;padding:4px 0 9px;background:var(--paper);z-index:2}
#lighting .remoteHead h2{font-size:21px}
#irEdit{padding:9px 13px;font-size:14px;min-height:42px}
#irEdit[aria-pressed=true],#irBox #irSave{background:var(--wine);color:#fff8df;border-color:var(--wine)}
#irMsg{font-size:14px;min-height:19px;color:var(--green);padding:3px 0;overflow-wrap:anywhere}
#remote{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:7px;padding:15px 13px 14px;background:var(--green);border-radius:24px;box-shadow:inset 0 0 0 4px var(--green),inset 0 0 0 5px #bd9f65}
#remote button{color:#fff4d8;background:#235845;border-color:#629074;min-height:45px;padding:5px 1px;border-radius:19px 9px;display:flex;align-items:center;justify-content:center;gap:3px;font-size:14px}
#remote button:nth-child(even){border-radius:9px 19px}
#remote button:active{transform:scale(.94)}
#remote button[aria-pressed=true]{outline:3px solid #fff4bb;outline-offset:1px}
#remote button.tint{background:linear-gradient(157deg,#ffffff24,transparent 58%,#3b1a1815),var(--tint);box-shadow:inset 0 1px 0 #ffffff66;border:1px solid #ffeece59;font-weight:750;font-size:18px;color:var(--ink,#15271f);border-radius:26px}
#remote .larger{font-weight:750;font-size:17px}
#remote button:nth-child(-n+4),#remote button:nth-child(-n+28):nth-child(n+25){margin-bottom:3px}
#remote button:nth-child(n+25):nth-child(-n+28){margin-top:4px}
#remote .icon{width:24px;height:24px}
#remote button:nth-child(4){background:#a31e30;border-color:#dd8067}
#remote .red{background:#632b31;color:#ffcdc0;border-color:#b36555}
#remote .green{background:#1b5137;color:#b1ebab;border-color:#6eaa7a}
#remote .blue{background:#183b59;color:#b5e3ff;border-color:#5387ab}
#irBox{margin:0 0 10px;padding:12px 14px}
#irBox .pair{margin-top:10px}#irBox button{font-size:14px}
#irBox #irCode{font-family:monospace;text-transform:uppercase;letter-spacing:1.5px}
#lighting details{margin:12px 0 10px;padding:4px 10px}
#lighting summary{padding:6px 0;cursor:pointer;font-size:14px;font-weight:600}
@media(min-width:500px){
 body{background:radial-gradient(circle at 38px 46px,#cda56366 1.1px,transparent 1.6px) 0 0/138px 152px,radial-gradient(circle at 73px 26px,#f9df983d 1px,transparent 1.5px) 0 0/159px 83px,radial-gradient(ellipse at 50% 20%,#265742,#082b24);background-attachment:fixed}
 main{box-shadow:0 0 0 1px #e0b87380,0 14px 80px #011b18b5}
}
@media(min-height:955px) and (min-width:530px){main{margin:24px auto;min-height:0;border-radius:26px;padding-bottom:24px}header{border-radius:26px 26px 0 0}}
@media(max-height:820px){
 header{height:clamp(184px,48vw,216px)}header.compact{height:100px}
 h1{width:min(72%,286px);padding-top:10px}.connection{margin-top:2px}
 nav{margin-bottom:10px}.control{margin:10px 0 12px}.slider{height:36px}
 .opts{margin:12px 0}.switch{min-height:47px}.action{margin-bottom:9px}
 .action button,#stop{min-height:51px}.modes{margin-bottom:9px}#notice{margin-top:11px}footer{margin-top:10px}
}
@media(max-height:720px){
 header{height:161px}header.compact{height:86px}h1{width:min(72%,250px);padding-top:7px}
 .connection{margin-top:1px;font-size:11.5px}.orn{height:12px}
 .dial{height:65%}.reading{top:55%}#mode{font-size:23px}
 nav{margin-bottom:8px}nav button{min-height:40px;padding-bottom:7px}
 .control{margin:6px 0 9px}.control .small{font-size:11px}.slider{height:33px;margin-top:1px}
 .modes{margin-bottom:8px;padding:3px}.modes button{min-height:39px}
 .opts{margin:9px 0}.switch{min-height:44px}
 #angles button,.angle{min-height:43px}.action button,#stop{min-height:47px}
}
@media(max-width:355px),(max-height:610px){
 :root{--page:12px}.switch{font-size:14px;gap:7px}.opts .switch svg{display:none}
 #mode{font-size:21px}#progress{font-size:12px}.custom span{right:7px}
 nav button{gap:4px;font-size:14px}nav button svg{width:18px;height:18px}
 #remote{gap:5px;padding:10px}#remote button{min-height:42px;font-size:12px}
 #lighting .remoteHead h2{font-size:17px}#lighting .remoteHead{padding:3px 0 5px}
 #irEdit{padding:6px 10px}.formBlock{padding:12px}
}
@media(max-height:610px){
 header{height:133px}header.compact{height:74px}h1{width:min(68%,211px);padding-top:5px}
 .dial{height:63%}.connection{font-size:11px}.orn{display:none}
 nav{margin-bottom:7px}nav button{min-height:37px}.control{margin:6px 0}.control label{font-size:18px}#value{font-size:21px}
 .modes button{min-height:37px}.modes{margin-bottom:6px}
 .opts{margin:7px 0}.switch{min-height:41px}
 .action{margin-bottom:7px}.action button,#stop{min-height:44px}
}
@media(prefers-reduced-motion:reduce){#axis,.switch input:before{transition:none}}

.reading{text-shadow:0 1px 5px #09291e}
#mode.long{font-size:clamp(19px,5.75vw,26px)}
.compact .land>svg>g:nth-child(5) use:nth-last-child(-n+2),.compact .land>svg>g:nth-child(7) use:nth-last-child(-n+2){display:none}
.compact .land{top:41%}
.custom svg{width:14px;height:14px;position:absolute;left:8px;top:50%;transform:translateY(-50%);pointer-events:none;fill:none;stroke:#846938;stroke-linecap:round;stroke-linejoin:round;stroke-width:1.75}
.angle{padding-inline:19px}
@media(min-height:721px) and (max-height:820px){#mode.long{font-size:clamp(19px,5.75vw,25px)}}
@media(max-height:720px){.reading{top:54%}#mode.long{font-size:20px}}
@media(max-height:610px){.reading{top:52%}#mode.long{font-size:18px}#progress{font-size:11.5px}}
@media(max-width:365px){.custom svg{display:none}.angle{padding-inline:3px 15px}}
nav{gap:2px;display:grid;grid-template-columns:1fr .8fr 1.24fr 1fr}
nav button{font-size:14px;gap:4px}nav button svg{width:18px;height:18px}
@media(max-width:379px){nav button{font-size:13px;gap:3px}nav button svg{width:16px;height:16px}}
@media(max-width:330px){nav button{font-size:12px}nav button svg{width:15px;height:15px}}
#schedule p,#network #updateMsg{font-size:14px;color:var(--muted);margin:8px 0;line-height:1.45}
#schedule .netStatus p{color:#f4f3dc}
#schedule p:empty,#network #updateMsg:empty{display:none}
#schedule .netStatus{position:relative}
#clockValue{font-size:25px;letter-spacing:-.3px}
#setClock{font-size:14px;color:var(--green);width:100%;margin-top:4px;background:#ffedc5}
#schedule .switch{font:700 21px/1.2 var(--serif);min-height:36px}
#schedule .formBlock .saved{font-size:13px;margin:6px 0 0;color:#705f42}
.timePair{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px}
#schedule .timePair label{margin:10px 0 4px;min-width:0}
#schedule .timePair input,#schedule select{margin-top:4px;min-width:0;width:100%;font:500 16px/1.2 -apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif;background:#fffcf6;color:var(--ink);height:45px;padding:8px;border:1px solid #bcad8f;border-radius:10px}
#schedule select:focus-visible{outline:3px solid #b65b0c;outline-offset:3px}
#schedule input[type=time]{appearance:none;-webkit-appearance:none}
.days{display:grid;grid-template-columns:repeat(7,minmax(0,1fr));gap:4px;margin-top:8px}
.days button{font-size:13px;min-height:39px;padding:5px 1px}
#schedule button[aria-pressed=true],#saveProgram,#installUpdate{background:var(--green);color:#fff7e2;border-color:var(--green)}
#lampCheck{border-top:1px solid var(--line);margin-top:12px;padding-top:12px}
#lampCheck button{font-size:14px}
#saveProgram,#installUpdate{width:100%;margin:6px 0 1px}
#schedule .warn:not(:empty),#network #updateMsg.warn{color:#8e2020;background:#fae3d4;padding:9px 11px;border-radius:10px}
#schedule .ok:not(:empty),#network #updateMsg.ok{background:#e5efdc;color:#104331;padding:9px 11px;border-radius:10px}
#updater input{font-size:14px;max-width:100%}
#updater input::file-selector-button{margin-right:8px;color:var(--green);background:#f8eaca;border:0;border-radius:5px;padding:6px}
footer .credit{line-height:1.55;text-align:center}footer .credit strong{display:block;color:#67583a}

#pwmLight{padding:0 0 15px;border-bottom:1px solid var(--line);margin:0 0 15px}
#pwmLight .control{margin:11px 1px 5px}
#pwmLight label{font:650 16px/1.2 -apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif;letter-spacing:0}
#pwmLight output{font-size:19px;color:var(--wine);font-weight:700}
#pwmLight h2{margin:0;font:700 23px/1.25 var(--serif)}
#pwmLight .lampTag{font-size:12px;line-height:1.6;border-radius:20px;padding:3px 9px;background:#dfead7;color:#235742;font-weight:700}
#pwmLight .lampTag.off{background:#e7dfca;color:#5a5143}
#pwmLight .track{background:linear-gradient(to right,#a96b24 var(--v),#e2d5b8 var(--v))}
#pwmLight .ball{background:radial-gradient(circle at 36% 31%,#ffe8a6,#d69e37 57%,#9f6523);border:1px solid #ac772f;color:#704008}
#pwmLight button{min-height:44px;font-size:15px}
#pwmLight .pwmButtons{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-top:8px}
#pwmScene{background:var(--green);color:var(--paper)}
#pwmLight #pwmSave{width:100%;margin-top:8px;background:transparent}
#pwmLight #pwmInfo{font-size:13px;margin:9px 0 0}
#pwmLight #pwmProbe{margin-top:8px;width:100%}
#controller .control label{font-size:clamp(16px,5vw,21px)}
#controller #value{white-space:nowrap;font-size:clamp(20px,5.9vw,25px)}
#controller .row.small{font-variant-numeric:tabular-nums}
#schedule #motorTimes label{overflow-wrap:anywhere}
@media(max-width:365px){#schedule #motorTimes .timePair:last-child{grid-template-columns:1fr}}

/* Platine und Motortreiber */
nav{grid-template-columns:1fr .8fr 1.15fr 1fr 1.65fr}
nav button{flex-direction:column;font-size:clamp(12px,3.35vw,14px);gap:2px;line-height:1.15;padding:6px 0 8px;min-height:45px}
nav button svg{width:18px;height:18px}
@media(max-height:610px){#previewBanner{padding-block:1px!important}nav button{padding-block:3px 6px;min-height:40px}}
@media(max-height:610px){header:not(.compact){height:128px}}
#firstRun:not([hidden])~#stop,#restartBoard:not([hidden])~#stop{position:static}
#restartBoard{padding:10px 12px;background:#fae3d4;color:#80242a;border-radius:10px;font-size:14px;line-height:1.45}
#restartBoard button{width:100%;margin-top:8px}
.connection{gap:7px;letter-spacing:.015em}
#activeProfile{color:#ffe6ad;overflow-wrap:anywhere}
.compact #activeProfile{display:none}
@media(max-width:370px){.connection:before,.connection:after{width:12px}.connection{font-size:11px;gap:6px}}
#irOnly{color:var(--muted);font-size:14px}
#hardware p{margin:6px 0}
#hardware .choice{padding:8px 10px;min-height:44px}
#hardware .choice span{min-width:0}
#hardware p,#firstRun{font-size:14px;line-height:1.42;color:var(--muted);margin:8px 0}
#hardware p:empty{display:none}
#hardware h2{margin:18px 0 12px}
#hardware .formBlock{margin:10px 0;padding:14px}
#hardware fieldset{margin:0;padding:0;border:0;min-width:0}
#hardware legend{padding:0;font:700 21px/1.2 var(--serif)}
#hardware .choice{display:flex;align-items:center;gap:10px;font-size:15px;line-height:1.25;font-weight:600;background:#fffdf6;border:1px solid #d6bd92;border-radius:10px;margin:9px 0 0;padding:10px;cursor:pointer;min-height:49px}
#hardware .choice:has(:checked){background:#e8f0df;color:#104331;border-color:var(--green)}
#hardware .choice input{margin:0;width:19px;height:19px;min-height:0;flex-shrink:0;padding:0;accent-color:var(--green)}
#hardware .switch{font:700 21px/1.2 var(--serif);min-height:32px}
#ledSpot{width:11px;height:11px;flex-shrink:0;border-radius:50%;background:#2860df;box-shadow:0 0 0 4px #367ce82d}
#ledSpot.off{background:#908d7e;box-shadow:0 0 0 4px #908d7e22}
#hardware #ledPct{padding:0;min-height:0;border:none}
#hardware label[for=ledPct]{margin:0}
#hardware .row{margin-top:14px}
#hardware .ball{background:radial-gradient(circle at 38% 25%,#5097e4,#244ca0 80%);color:white;border-color:#264c85}
#hardware .track{background:linear-gradient(to right,#365faa var(--v),#dfd5bc var(--v))}
#ledPctValue{font-weight:700;color:#244a95}
#hardware details{font-size:14px;line-height:1.4;margin-top:3px}
#hardware summary{cursor:pointer;padding:7px 0;font-weight:600}
#hardware dl{display:grid;grid-template-columns:auto 1fr;gap:7px 12px;margin:5px 0;color:var(--muted)}
#hardware dd{margin:0}#driverHelp{border-top:1px solid var(--line);padding-top:2px}#driverHelp dl{grid-template-columns:42% 1fr;overflow-wrap:anywhere}
#hardware dt{font-weight:600;color:var(--ink)}
#hardware .warn:not(:empty),#firstRun{padding:10px 12px;background:#fae3d4;color:#80242a;border-radius:10px}
#hardware .ok{padding:10px 12px;background:#e5efdc;color:#104331;border-radius:10px}
#firstRun button,#saveHardware{background:var(--green);color:var(--paper);width:100%;margin-top:9px;border-color:var(--green)}
#saveHardware{min-height:49px;margin-top:3px}
#hardware .wiring{border-top:1px solid var(--line);margin-top:14px;padding-top:10px}
@media(max-width:365px){#hardware .formBlock{padding:11px}#hardware .choice{font-size:14px;padding:8px;gap:8px}}
#updater{padding:15px}
#updater .updateHead{display:flex;align-items:center;justify-content:space-between;gap:6px;flex-wrap:wrap}
#updater h3{margin:0}
#currentFw{padding:3px 9px;border-radius:20px;background:#e6eedc;font-size:13px;font-weight:700;color:#205443}
#updater #driverVersion{margin-top:5px;font-size:13px}
#updater button{min-height:45px;padding:8px 10px;width:100%;margin:4px 0}
#ghCheck,#ghInstall{background:var(--green);color:var(--paper);border-color:#123d32}
#ghPanel{margin:9px 0 15px}
#updater #ghHint{font-size:13px;margin:6px 0 10px}
#ghRelease{border-left:3px solid #498363;padding-left:12px;margin:10px 0 8px}
#ghNotes{white-space:pre-wrap;overflow-wrap:anywhere}
#ghDetails summary{font-weight:600;cursor:pointer;font-size:14px;padding-block:6px}
#ghDigest{font-size:12px;line-height:1.55;display:block;word-break:break-all;color:#365445}
#ghDetails{margin:6px 0}
#updater #ghMessage:empty{display:none}
#updater #ghMessage.ok{padding:9px 11px;background:#e5efdc;color:#104331;border-radius:10px}
#updater #ghMessage.warn{padding:9px 11px;background:#fae3d4;color:#8e2020;border-radius:10px}
#updater .installHead{padding-top:11px;border-top:1px solid var(--line);font-size:16px;font-weight:650}
#updater #ghInstall{border-color:var(--wine);background:var(--wine)}
#updater #ghChecked{margin:8px 0;font-weight:600;color:#154e39}
#updater #manualFile{border-top:1px solid var(--line);padding-top:4px;margin-top:8px}
#hardware #openPlans{display:flex;width:100%;margin:12px 0 7px;align-items:center;justify-content:center;gap:10px;background:#144738;color:#fff9eb;border:0;border-radius:11px;font-size:16px}
#openPlans svg{width:24px;height:24px;stroke:#ffdd96;fill:none;stroke-width:1.75;stroke-linecap:round;stroke-linejoin:round}
/*BEGIN_WIRE_STYLE*/
#wireRoot,#wireRoot *{box-sizing:border-box}
#wireRoot{font:15px/1.42 system-ui,sans-serif;--pine:#124537;--sand:#fbf6e8;--hair:#d8ccb4;--ink:#19392f;color:var(--ink);background:var(--sand);width:100%;max-width:910px;text-align:left;color-scheme:light}
#wireRoot [hidden]{display:none!important}
#wireRoot .wireTop{display:flex;align-items:center;justify-content:space-between;gap:6px;padding:17px 22px;background:#103e32;color:white}
#wireRoot .wireBrand{letter-spacing:1.55px;font-size:10px;font-weight:720;color:#fed893}
#wireRoot h2{margin:3px 0 0;font:700 clamp(21px,5.9vw,29px)/1.06 Georgia,serif;color:#fff8e9}
#wireRoot .wireActions{display:flex;gap:7px;align-items:center}
#wireRoot button,#wireRoot select{min-width:0;margin:0;font:650 14px/1.25 system-ui,sans-serif;min-height:44px;cursor:pointer;border:1px solid var(--hair);color:var(--pine);background:#fffdf6;padding:8px 10px;border-radius:10px}
#wireRoot .wireActions button{width:auto;border-color:#76a190;background:transparent;color:#fff9ed;display:flex;align-items:center;justify-content:center;gap:7px;padding:9px;min-width:43px}
#wireRoot .wireActions svg{width:20px;height:20px;fill:none;stroke:currentColor;stroke-width:1.7;stroke-linecap:round;stroke-linejoin:round}
#wireRoot button:focus-visible,#wireRoot select:focus-visible{outline:3px solid #d38526;outline-offset:2px}
#wireRoot .wireBody{padding:18px 22px 14px}
#wireRoot .wireTools{display:grid;grid-template-columns:1fr 1fr;gap:16px;align-items:center}
#wireRoot #wireProfile{width:100%;padding:8px;font-size:16px}
#wireRoot .wireTabs{display:flex;gap:5px}
#wireRoot .wireTabs button{flex:1;white-space:nowrap;padding:7px 4px}
#wireRoot .wireTabs button[aria-pressed=true]{color:white;background:var(--pine);border-color:var(--pine)}
#wireRoot .wireMeta{display:flex;gap:6px 12px;flex-wrap:wrap;justify-content:space-between;color:#5e604f;font-size:13px;margin:9px 0 14px}
#wireRoot .wireWarn{display:flex;align-items:center;gap:10px;color:#7a2c20;background:#f8e6d9;border-radius:10px;padding:10px 12px;font-size:14px;line-height:1.38;margin-bottom:15px}
#wireRoot .wireWarn b{flex:none;width:23px;height:23px;display:grid;place-items:center;border:1.6px solid currentColor;border-radius:50%}
#wireContent{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:16px;align-items:start}
#wireRoot .wireCard{border:1px solid var(--hair);border-radius:14px;background:#fffdf7;overflow:hidden;min-width:0}
#wireRoot .wireHead{display:flex;align-items:center;gap:9px;padding:13px 15px 11px}
#wireRoot .wireHead span{background:#e2eee3;border-radius:7px;padding:4px 7px;font:700 12px/1.2 system-ui,sans-serif;color:var(--pine)}
#wireRoot h3{margin:0;font:700 19px/1.16 Georgia,serif;letter-spacing:0;color:#163f34}
#wireRoot .wireDrawing{padding:8px 11px 9px;background-color:#f6f7ee;background-image:radial-gradient(#d5d9cc .7px, transparent .85px);background-size:10px 10px;border-block:1px solid #e6decb}
#wireRoot .wireDrawing svg{display:block;width:100%;max-width:445px;height:auto;overflow:visible;margin:0 auto;font:650 15px system-ui,sans-serif;font-variant-numeric:tabular-nums;touch-action:manipulation}
#wireRoot g[data-link]{cursor:pointer;outline:none}
#wireRoot g[data-link] .wireFocus{stroke:transparent;fill:transparent}
#wireRoot g[data-link][aria-pressed=true] .wireFocus,#wireRoot g[data-link]:focus-visible .wireFocus{stroke:#be771b;stroke-width:2;fill:#f1b85a;fill-opacity:.16}
#wireRoot .wireDrawing svg.hasPick g[data-link][aria-pressed=false]{opacity:.47}
#wireRoot .wireNotes{padding:4px 15px 12px;line-height:1.44;font-size:14px;color:#354b41}
#wireRoot .wireNotes p{margin:8px 0 0;font:inherit;color:inherit}
#wireRoot strong{color:var(--pine)}
#wireRoot .wireExplain{font-size:13px;line-height:1.42;background:#ebf1e7;color:#174e3e;padding:9px 15px;border-bottom:1px solid #d9e3d8;min-height:36px}
#wireRoot .wireFoot{display:flex;flex-wrap:wrap;justify-content:space-between;align-items:center;gap:5px 15px;padding-top:14px;color:#675d48;font-size:12px}
#wireRoot #wirePrintName{display:none}
@media(max-width:780px){
 #wireRoot .wireTools{grid-template-columns:minmax(0,1fr);gap:8px}
 #wireRoot .wireBody{padding:13px 12px}
 #wireRoot .wireTop{padding:14px}
 #wireRoot .wireTabs button{font-size:14px}
 #wireRoot .wireActions span{display:none}
}
@media(max-width:680px){
 #wireContent{grid-template-columns:minmax(0,1fr);gap:13px}
 #wireRoot .wireMeta{display:block;font-size:12px;margin:8px 1px 11px}
 #wireRoot .wireMeta span{display:block}
 #wireRoot .wireDrawing{padding:7px 6px}
 #wireRoot .wireHead{padding:12px}
 #wireRoot .wireWarn{padding:9px;font-size:13px}
}
@media(max-width:360px){
 #wireRoot .wireBrand{font-size:9px;letter-spacing:1px}
 #wireRoot .wireTabs button{font-size:13px}
 #wireRoot #wireProfile{font-size:14px}
 #wireRoot .wireTop{padding:12px 9px}
}
#wireDialog{margin:auto;padding:0;border:0;border-radius:16px;overflow:auto;width:min(910px,96vw);max-width:100%;max-height:92vh;max-height:92dvh;background:#fbf6e8;overscroll-behavior:contain}
#wireDialog::backdrop{background:#041b16ba}
#wireDialog .wireTop{position:sticky;top:0;z-index:2}
body:has(#wireDialog[open]){overflow:hidden}
@media(max-width:680px){#wireDialog{width:100%;max-height:100vh;max-height:100dvh;border-radius:0}}
@media print{
 @page{size:A4 portrait;margin:11mm}
 html,body,body:has(#wireDialog[open]){background:white!important;overflow:visible!important;height:auto!important}
 body:has(#wireDialog[open]) > :not(#wireDialog){display:none!important}
 #wireDialog[open],#wireRoot{position:static!important;display:block;margin:0!important;overflow:visible!important;width:100%!important;height:auto!important;max-height:none!important;max-width:none!important;box-shadow:none!important;border-radius:0!important}
 #wireDialog::backdrop{background:none}
 #wireRoot{-webkit-print-color-adjust:exact;print-color-adjust:exact}
 #wireRoot .wireTop{position:static;padding:13px}
 #wireRoot .wireActions,#wireRoot .wireTools,#wireRoot .wireMeta,#wireRoot .wireExplain{display:none}
 #wireRoot #wirePrintName{display:block;font:700 16px system-ui;margin-bottom:12px}
 #wireContent{grid-template-columns:repeat(2,minmax(0,1fr));gap:10px}
 #wireRoot .wireBody{padding:14px 10px}
 #wireRoot .wireNotes{font-size:13px}
 #wireRoot .wireCard{break-inside:avoid}
 #wireRoot .wireDrawing svg.hasPick g[data-link][aria-pressed=false]{opacity:1}
 #wireRoot .wireDrawing .wireFocus{visibility:hidden}
}
/*END_WIRE_STYLE*/

#speedLine{display:flex;align-items:center;gap:7px}
#speedLine .slider{flex:1}
#speedLine .adjustRpm{width:38px;min-height:36px;margin:0;padding:0;border:1px solid #c7b38c;border-radius:10px;background:#fffbf1;color:var(--wine);font:600 22px/1 system-ui}
#prHelp{display:block;color:var(--muted);font:400 13px/1.35 system-ui;margin-top:6px}
#gearBox select,#gearBox input{font:500 16px/1.3 -apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif;min-height:44px;color:var(--ink);background:#fffdf6;width:100%;border:1px solid #bcad8f;border-radius:9px;padding:8px;min-width:0}
#gearBox input{margin-top:5px;font-variant-numeric:tabular-nums}
#gearBox .timePair label{min-width:0}
#gearBox .gearCalc{display:flex;align-items:center;gap:12px;padding:12px 10px;background:#e8f0df;border-radius:10px;margin-top:12px}
#gearBox .gearCalc svg{width:26%;max-width:96px;flex-shrink:0}
#gearBox .gearCalc strong,#gearBox .gearCalc output{display:block;color:#154433;font-size:16px;line-height:1.35;font-variant-numeric:tabular-nums}
#gearBox .gearCalc output{font-size:14px}
#gearBox .gearCalc.invalid{background:#ffeadf}
#gearBox .gearCalc.invalid output,#gearBox .gearCalc.invalid strong,#hardware #gearWarning{color:#932332}
#gearBox [aria-invalid=true]{border:2px solid #9d2331}
#gearBox #gearHint,#gearBox #gearWarning{margin-bottom:0}
@media(max-width:375px){#gearBox .gearCalc svg{display:none}#controller .control label{font-size:15px}}
</style></head>
<body><main>
<header>
<svg aria-hidden="true" class="defs" xmlns="http://www.w3.org/2000/svg"><defs>
<linearGradient id="wood"><stop stop-color="#b9672f"/><stop offset=".22" stop-color="#f0be71"/><stop offset=".53" stop-color="#ffe4a0"/><stop offset=".88" stop-color="#db8e4a"/><stop offset="1" stop-color="#a3512b"/></linearGradient>
<linearGradient id="floor" x2="0" y2="100%"><stop stop-color="#ffdf91"/><stop offset="1" stop-color="#d07b34"/></linearGradient>
<radialGradient id="glow"><stop stop-color="#fffab4" stop-opacity=".85"/><stop offset=".24" stop-color="#ffd16a" stop-opacity=".55"/><stop offset="1" stop-color="#ffab31" stop-opacity="0"/></radialGradient>
<g id="spark" fill="currentColor"><path d="M0-8Q.7-1 6 0Q.7 1 0 8Q-.7 1-6 0Q-.7-1 0-8"/></g>
<g id="frost" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round"><path id="ray" d="M0 0V-10M-3-7L0-4 3-7"/><use href="#ray" transform="rotate(60)"/><use href="#ray" transform="rotate(120)"/><use href="#ray" transform="rotate(180)"/><use href="#ray" transform="rotate(240)"/><use href="#ray" transform="rotate(300)"/></g>
<g id="twig" stroke-linecap="round">
<path d="M0 0Q19 2 45-5" fill="none" stroke="#99622f" stroke-width="1.5"/>
<path stroke="#6e9460" stroke-width="2.4" d="M2 0L19-10M8 0L25-10M15-1L31-10M23-2L37-10M30-3L44-9M36-4L50-7"/>
<path stroke="#40785a" stroke-width="2.3" d="M1 0L17 9M6 0L21 8M12 0L27 7M20-2L34 5M27-2L40 2M34-3L47 0"/>
<path stroke="#adbf77" stroke-width="1.6" d="M5-1L18-6M15-1L29-6M23-2L37-5M8 1L19 5M20 0L31 2M33-4L46-3"/>
</g>
<g id="berry"><circle r="4.3" fill="#9d2028"/><circle cx="-.9" cy="-.9" r="3.3" fill="#de3b39"/><circle cx="-1.7" cy="-2" r="1" fill="#ffb996"/></g>
<g id="sprig"><use href="#twig" transform="translate(-6 4) rotate(72) scale(1.3)"/><use href="#twig" transform="translate(2 5) rotate(41) scale(1.08)"/><use href="#twig" transform="translate(18 1) rotate(4) scale(1.12)"/><use href="#twig" transform="translate(-13 0) rotate(26) scale(1.2)"/><use href="#berry" x="30" y="12"/><use href="#berry" x="22" y="16"/><use href="#berry" x="30" y="21"/><use href="#berry" x="8" y="40"/><use href="#berry" x="14" y="46"/></g>
<g id="pine" fill="currentColor"><path d="M0-60l-9 19 5-2-10 15 7-1-11 15 10-2-14 16h44L8-16l10 2L7-29l7 1L4-43l5 2Z"/><path fill="#d7e3cb" opacity=".65" d="M0-60l-9 19 6-4 4 2 1-5 7 7zM-5-41l-9 13 9-5 5 2 4-5 10 8-10-14 2 7-6-4-1 4-6-1zM-8-28l-10 14 10-6 3 2 5-6 8 4 10 6-11-14 3 7-11-7-8 5z"/></g>
<g id="cottage"><path fill="#7c482f" d="M-15 0v-17H0L8-27l9 10V0"/><path fill="#ba7849" d="M-1 0v-17L8-27l9 10V0"/><path fill="#f3e5c4" d="M-19-16l10-12H9l-10 12z"/><path d="M7-27l11 11" stroke="#fff4dd" stroke-width="3"/><path stroke="#ffda75" stroke-width="3.2" d="M-11-11v5m6-5v5M5-11v5m6-5v5M8-18v4"/></g>
<g id="candle"><path fill="#cb803e" d="M-9 0Q0 6 9 0L8-4H-8Z"/><rect x="-9" y="-6" width="18" height="3" rx="1.5" fill="#ffe2a0"/><rect x="-4" y="-25" width="8" height="19" rx="1.8" fill="#ad282c"/><path d="M-2-24v16" stroke="#f5563f" stroke-width="2"/><circle cy="-33" r="19" fill="url(#glow)"/><path d="M0-26Q-7-28 1-40C0-34 9-29 0-26" fill="#ffd24e"/><path d="M0-26Q-4-29 0-35Q4-28 0-26" fill="#fffddd"/></g>
<g id="blade"><path d="M-3-4L-6-72L12-83Q17-83 17-78L19-30L4-14V-4Z" fill="#d08740"/><path d="M-3-8L-5-75L12-85Q16-85 16-81L17-35L3-18Z" fill="#f7cd82"/><path fill="#ffedb9" d="M-4-74l16-10-9 15-1 47-5 5Z"/><path d="M-1-77V0" stroke="#c07736" stroke-width="2.7"/></g>
<g id="tinyTree"><path fill="#317055" d="M0-35l-8 16h4l-7 9h6L-14 0h28L5-10h6l-7-9h4z"/><path fill="#72a86c" d="M0-33l-7 14 7-4-10 13 10-3-12 13H0Z"/><path fill="none" stroke="#eec36b" stroke-width="1.3" d="M-6-21Q0-17 5-22M-9-11Q0-6 8-12"/><circle r="2" fill="#de4938" cx="-4" cy="-16"/><circle r="2" fill="#e85143" cx="4" cy="-6"/><path d="M0-41l1.5 3.2 3.6.4-2.7 2.5.8 3.6L0-33l-3.2 1.7.7-3.6-2.6-2.5 3.6-.4Z" fill="#ffe58c"/></g>
<g id="carver"><path d="M-3 0v-9M3 0v-9" stroke="#4b3027" stroke-width="3.5"/><path d="M-6-6l2-13h8L7-6Z" fill="currentColor"/><circle r="5.1" cy="-20" fill="#f9d092"/><circle cx="2.3" cy="-20.3" r=".75" fill="#482414"/><path d="M-5-22v-6H5v6M-6-22H7" fill="#a82a27" stroke="#a82a27" stroke-width="1.5"/><path d="M-5-24h10M-5-11h10" stroke="#fedd91" stroke-width="1.5"/><path d="M-3-16l5 5" stroke="#fff0bd" stroke-width="1.7"/><path d="M-8-19V0" stroke="#c58434" stroke-width="1.7"/><circle cx="-8" cy="-13" r="2.1" fill="#ffda97"/></g>
<g id="strut"><path fill="url(#wood)" d="M-3 0v-4h-1v-3h2v-28h-2v-3h1v-4h6v4h1v3H2v28h2v3H3v4Z"/><path d="M-3-10h6M-3-32h6" stroke="#af3830" stroke-width="2"/></g>
</defs></svg>
<div class="land" aria-hidden="true">
<svg viewBox="0 0 410 214" preserveAspectRatio="none">
<g color="#f4d184"><use href="#spark" transform="translate(22 98) scale(.8)"/><use href="#spark" transform="translate(139 64) scale(.5)"/><use href="#spark" transform="translate(234 79) scale(.77)"/><use href="#spark" transform="translate(362 72) scale(.7)"/><use href="#spark" transform="translate(85 49) scale(.5)"/><use href="#spark" transform="translate(365 44) scale(.52)"/><use href="#spark" transform="translate(389 117) scale(.5)"/><use href="#spark" transform="translate(188 128) scale(.6)"/></g>
<g color="#dde6c9" opacity=".68"><use href="#frost" transform="translate(43 67) scale(.64)"/><use href="#frost" transform="translate(338 49) scale(.57)"/><use href="#frost" transform="translate(396 93) scale(.8)"/><use href="#frost" transform="translate(197 98) scale(.49)"/><use href="#frost" transform="translate(47 43) scale(.44)"/></g>
<path d="M0 151Q55 132 137 167T267 181Q321 158 410 145V214H0" fill="#507569"/>
<g color="#326154"><use href="#pine" transform="translate(29 164) scale(.75)"/><use href="#pine" transform="translate(52 166) scale(.52)"/><use href="#pine" transform="translate(366 170) scale(.77)"/><use href="#pine" transform="translate(323 180) scale(.5)"/><use href="#pine" transform="translate(310 179) scale(.36)"/><use href="#pine" transform="translate(175 176) scale(.56)"/><use href="#pine" transform="translate(193 176) scale(.4)"/></g>
<path d="M0 158Q61 146 150 178Q205 188 269 177T410 156V214H0" fill="#a5bfaa"/>
<g color="#184737"><use href="#pine" transform="translate(6 184) scale(1.32)"/><use href="#pine" transform="translate(30 189) scale(.72)"/><use href="#pine" transform="translate(399 169) scale(1.16)"/><use href="#pine" transform="translate(375 175) scale(.6)"/><use href="#pine" transform="translate(222 190) scale(.56)"/><use href="#pine" transform="translate(245 187) scale(.36)"/></g>
<use href="#cottage" transform="translate(290 187) scale(.75)"/><use href="#cottage" transform="translate(348 176) scale(.95)"/><use href="#cottage" transform="translate(319 181) scale(.68)"/>
<path d="M0 182Q60 170 134 189T328 178Q390 169 410 162V214H0" fill="#e2e8d5"/>
<g color="#123e31"><use href="#pine" transform="translate(400 188) scale(1)"/><use href="#pine" transform="translate(369 193) scale(.65)"/><use href="#pine" transform="translate(19 202) scale(.98)"/><use href="#pine" transform="translate(43 197) scale(.52)"/></g>
<path fill="#fcf5e4" d="M0 192Q58 177 164 193T311 194Q374 185 410 177V214H0Z"/>
</svg></div>
<svg class="sprigs" aria-hidden="true" viewBox="0 0 410 85"><use href="#sprig"/><use href="#sprig" transform="translate(410 0) scale(-1 1)"/></svg>
<h1 aria-label="Weihnachtspyramide"><span>Weihnachtspyramide</span><svg aria-hidden="true" viewBox="18.0 -220.0 2284.0 306.0"><path fill="currentColor" d="M148 0 109 -163Q106 -174 103 -179Q100 -184 94 -184Q94 -184 94 -186Q94 -188 94 -188Q100 -188 107 -187Q114 -187 119 -187Q127 -187 133 -187Q138 -188 142 -188Q144 -188 144 -186Q144 -184 142 -184Q138 -184 137 -181Q136 -178 139 -166L170 -34L151 -4L226 -153Q232 -166 230 -175Q228 -184 217 -184Q216 -184 216 -186Q216 -188 217 -188Q224 -188 230 -187Q236 -187 246 -187Q254 -187 260 -187Q265 -188 273 -188Q274 -188 274 -186Q274 -184 273 -184Q267 -184 261 -182Q255 -180 249 -173Q243 -166 236 -152L157 0Q156 1 152 1Q149 1 148 0ZM78 0 39 -163Q36 -174 32 -179Q28 -184 21 -184Q20 -184 20 -186Q20 -188 21 -188Q27 -188 35 -187Q43 -187 49 -187Q59 -187 66 -187Q74 -188 79 -188Q80 -188 80 -186Q80 -184 79 -184Q74 -184 70 -180Q66 -176 69 -166L100 -34L80 -4L134 -110L139 -102L86 0Q86 1 82 1Q79 1 78 0ZM144 -102 139 -110 161 -153Q169 -169 169 -176Q169 -184 160 -184Q159 -184 159 -186Q159 -188 160 -188Q165 -188 169 -187Q174 -187 182 -187Q188 -187 193 -187Q197 -188 203 -188Q204 -188 204 -186Q204 -184 203 -184Q198 -184 193 -182Q189 -180 183 -173Q178 -166 170 -152ZM287 4Q270 4 260 -5Q250 -14 248 -27Q245 -41 247 -56Q250 -67 256 -79Q262 -90 272 -99Q282 -109 294 -114Q306 -120 320 -120Q333 -120 339 -116Q345 -111 344 -104Q344 -96 336 -88Q329 -81 317 -76Q305 -70 291 -66Q276 -62 261 -60L262 -64Q283 -68 298 -75Q312 -83 314 -97Q315 -104 313 -108Q310 -112 305 -112Q298 -112 292 -105Q287 -99 283 -89Q279 -78 277 -65Q274 -50 276 -38Q278 -25 286 -17Q293 -10 305 -10Q311 -10 318 -12Q326 -14 332 -19Q333 -20 334 -18Q335 -17 334 -16Q323 -5 311 -1Q298 4 287 4ZM380 3Q370 3 367 -5Q364 -12 367 -27L379 -89Q382 -104 375 -104Q372 -104 367 -101Q363 -98 358 -92Q356 -91 355 -92Q354 -93 355 -94Q366 -107 374 -113Q383 -118 392 -118Q401 -118 404 -112Q407 -105 405 -93L392 -27Q391 -18 392 -15Q394 -13 396 -13Q399 -13 403 -16Q407 -19 412 -23Q413 -24 414 -23Q416 -22 414 -21Q405 -10 397 -3Q389 3 380 3ZM400 -150Q392 -150 387 -154Q383 -159 383 -167Q383 -174 387 -179Q392 -183 400 -183Q408 -183 412 -179Q416 -174 416 -167Q416 -150 400 -150ZM442 2Q436 2 434 2Q432 1 432 0Q432 -1 433 -8Q435 -14 436 -22L464 -177Q467 -191 463 -194Q459 -197 447 -191Q446 -191 445 -193Q445 -194 446 -195L492 -218Q494 -218 495 -217Q496 -216 496 -215L458 -4Q457 2 442 2ZM519 3Q509 3 507 -5Q504 -12 506 -27L515 -74Q518 -89 516 -96Q513 -103 507 -103Q499 -103 489 -91Q480 -80 472 -58Q464 -36 458 -4L453 -4Q459 -40 469 -66Q480 -92 493 -106Q507 -120 522 -120Q535 -120 540 -110Q545 -100 542 -80L532 -27Q530 -18 531 -15Q533 -13 536 -13Q539 -13 543 -16Q547 -19 551 -23Q552 -24 554 -23Q555 -22 554 -21Q544 -10 536 -3Q528 3 519 3ZM663 3Q653 3 651 -5Q648 -12 650 -27L659 -74Q664 -103 651 -103Q643 -103 633 -91Q624 -80 616 -58Q608 -36 602 -4L597 -4Q603 -40 613 -66Q624 -92 637 -106Q651 -120 666 -120Q679 -120 684 -110Q689 -100 686 -80L676 -27Q674 -18 675 -15Q677 -13 680 -13Q683 -13 687 -16Q691 -19 695 -23Q696 -24 698 -23Q699 -22 698 -21Q688 -10 680 -3Q672 3 663 3ZM586 2Q580 2 578 2Q576 1 576 0Q576 -1 577 -8Q579 -14 580 -22L592 -89Q595 -104 588 -104Q585 -104 581 -101Q576 -98 571 -92Q570 -91 568 -92Q567 -93 568 -94Q579 -107 588 -113Q596 -118 605 -118Q614 -118 617 -112Q620 -105 618 -93L602 -4Q601 2 586 2ZM730 4Q720 4 714 -3Q709 -11 711 -27Q713 -43 721 -59Q730 -75 742 -89Q754 -103 768 -111Q781 -120 794 -120Q800 -120 806 -117Q812 -115 817 -110Q822 -105 822 -97L804 -107Q809 -108 815 -112Q820 -116 824 -122Q825 -123 827 -122Q828 -122 828 -121L811 -27Q808 -13 814 -13Q817 -13 821 -15Q825 -18 830 -23Q831 -24 832 -23Q833 -22 832 -21Q823 -10 815 -3Q807 3 799 3Q789 3 786 -4Q782 -11 785 -27L792 -69L799 -74Q791 -49 780 -32Q769 -14 756 -5Q743 4 730 4ZM750 -18Q757 -18 764 -24Q771 -29 777 -38Q784 -47 788 -57Q792 -68 794 -76Q796 -89 792 -97Q788 -105 779 -105Q770 -105 762 -98Q754 -91 748 -79Q742 -67 739 -52Q736 -33 740 -25Q743 -18 750 -18ZM888 4Q875 4 866 -2Q858 -8 853 -17Q849 -26 848 -38Q847 -49 849 -61Q852 -79 863 -92Q874 -105 888 -112Q902 -120 916 -120Q923 -120 930 -118Q936 -116 941 -111Q945 -107 944 -100Q944 -94 940 -90Q936 -86 929 -86Q921 -86 918 -90Q915 -95 914 -100Q913 -104 911 -108Q909 -111 903 -111Q897 -111 892 -106Q886 -101 883 -92Q879 -83 877 -71Q874 -55 876 -41Q878 -27 886 -19Q893 -11 907 -11Q913 -11 921 -14Q928 -16 933 -20Q934 -21 935 -20Q936 -18 935 -17Q924 -6 912 -1Q899 4 888 4ZM964 2Q958 2 956 2Q954 1 954 0Q954 -1 956 -8Q957 -14 958 -22L987 -177Q989 -191 985 -194Q982 -197 969 -191Q968 -191 968 -193Q967 -194 968 -195L1015 -218Q1016 -218 1017 -217Q1018 -216 1018 -215L981 -4Q979 2 964 2ZM1042 3Q1032 3 1029 -5Q1026 -12 1029 -27L1037 -74Q1040 -89 1038 -96Q1036 -103 1029 -103Q1021 -103 1012 -91Q1002 -80 994 -58Q986 -36 981 -4L975 -4Q981 -40 992 -66Q1002 -92 1016 -106Q1029 -120 1045 -120Q1057 -120 1062 -110Q1067 -100 1064 -80L1054 -27Q1052 -18 1054 -15Q1055 -13 1058 -13Q1061 -13 1065 -16Q1069 -19 1074 -23Q1075 -24 1076 -23Q1077 -22 1076 -21Q1067 -10 1059 -3Q1051 3 1042 3ZM1122 4Q1114 4 1108 1Q1102 -1 1099 -8Q1096 -15 1098 -28L1110 -92Q1112 -102 1110 -105Q1108 -108 1100 -108Q1099 -108 1099 -110Q1099 -112 1100 -112Q1114 -112 1123 -121Q1132 -129 1138 -139Q1138 -140 1141 -140Q1144 -139 1144 -138L1125 -33Q1123 -23 1127 -18Q1130 -13 1140 -13Q1146 -13 1152 -16Q1158 -18 1165 -24Q1166 -25 1167 -23Q1168 -22 1167 -21Q1154 -8 1143 -2Q1132 4 1122 4ZM1167 -101Q1167 -101 1161 -102Q1156 -103 1148 -104Q1140 -105 1132 -105L1132 -113Q1142 -113 1151 -114Q1159 -115 1166 -115Q1172 -116 1175 -116Q1177 -116 1177 -115Q1178 -113 1177 -112Q1177 -110 1174 -105Q1171 -101 1167 -101ZM1208 3Q1195 3 1185 -3Q1176 -9 1177 -18Q1178 -24 1182 -27Q1186 -31 1191 -31Q1197 -31 1200 -27Q1203 -23 1206 -19Q1209 -14 1212 -10Q1216 -7 1222 -7Q1228 -7 1230 -10Q1233 -13 1234 -19Q1235 -28 1230 -35Q1226 -42 1219 -48Q1212 -53 1205 -59Q1198 -64 1194 -72Q1190 -79 1192 -88Q1194 -96 1200 -103Q1206 -110 1215 -114Q1225 -119 1237 -119Q1251 -119 1259 -114Q1267 -109 1266 -101Q1265 -95 1261 -92Q1257 -88 1253 -88Q1246 -88 1243 -92Q1240 -95 1238 -99Q1236 -104 1234 -107Q1231 -110 1224 -110Q1219 -110 1216 -107Q1214 -104 1213 -101Q1212 -93 1216 -86Q1220 -80 1228 -74Q1235 -68 1242 -62Q1249 -56 1253 -49Q1257 -42 1255 -32Q1254 -25 1248 -16Q1241 -8 1231 -2Q1221 3 1208 3ZM1252 82Q1251 83 1251 81Q1250 79 1251 79Q1257 77 1260 75Q1263 74 1264 69Q1266 64 1268 56L1298 -116Q1298 -117 1302 -119Q1305 -121 1310 -124Q1315 -127 1319 -131Q1323 -135 1324 -139Q1325 -140 1327 -140Q1328 -140 1328 -139L1294 53Q1292 65 1295 68Q1298 71 1308 70Q1309 70 1310 71Q1310 73 1309 73ZM1316 0Q1308 0 1301 -1Q1293 -2 1289 -2L1292 -21Q1298 -16 1306 -12Q1315 -9 1327 -9Q1337 -9 1344 -16Q1351 -24 1355 -37Q1359 -50 1361 -66Q1362 -76 1361 -84Q1359 -92 1353 -98Q1348 -103 1337 -103Q1324 -103 1310 -97Q1295 -90 1278 -78Q1277 -77 1276 -78Q1275 -80 1276 -81Q1295 -97 1316 -107Q1337 -118 1358 -118Q1376 -118 1383 -107Q1391 -96 1388 -76Q1386 -61 1379 -47Q1372 -33 1362 -22Q1352 -12 1340 -6Q1328 0 1316 0ZM1390 84Q1383 84 1377 81Q1372 77 1373 66Q1376 52 1390 52Q1397 52 1402 55Q1407 58 1412 59Q1418 61 1425 56Q1431 51 1440 40Q1449 29 1459 15Q1468 2 1477 -13Q1486 -27 1492 -39Q1498 -51 1499 -57Q1502 -68 1500 -75Q1499 -81 1496 -85Q1493 -89 1491 -93Q1488 -97 1488 -104Q1488 -110 1493 -115Q1498 -119 1505 -119Q1513 -119 1517 -114Q1521 -108 1521 -98Q1521 -88 1516 -74Q1511 -59 1503 -42Q1494 -25 1483 -7Q1472 10 1460 27Q1448 43 1435 56Q1422 69 1411 77Q1400 84 1390 84ZM1444 40Q1446 -28 1437 -65Q1429 -102 1414 -102Q1410 -102 1406 -99Q1403 -96 1400 -92Q1400 -91 1398 -92Q1396 -92 1397 -93Q1402 -105 1413 -112Q1423 -118 1432 -118Q1442 -118 1449 -109Q1456 -99 1461 -82Q1466 -65 1468 -43Q1470 -20 1468 5ZM1572 -4 1569 -4Q1572 -20 1576 -36Q1580 -52 1585 -67Q1589 -82 1595 -93Q1601 -105 1607 -112Q1614 -118 1622 -118Q1626 -118 1631 -116Q1636 -113 1640 -109Q1643 -105 1642 -100Q1642 -96 1638 -92Q1635 -88 1629 -88Q1624 -88 1621 -90Q1618 -92 1615 -94Q1612 -97 1609 -97Q1606 -97 1601 -90Q1597 -84 1593 -73Q1588 -63 1584 -50Q1580 -38 1577 -26Q1574 -13 1572 -4ZM1556 2Q1550 2 1548 2Q1546 1 1546 0Q1546 -1 1547 -8Q1549 -14 1550 -22L1563 -89Q1564 -94 1563 -97Q1563 -100 1562 -102Q1560 -104 1558 -104Q1555 -104 1551 -101Q1546 -98 1541 -92Q1540 -91 1538 -92Q1537 -93 1538 -94Q1549 -107 1558 -113Q1567 -118 1575 -118Q1582 -118 1585 -116Q1588 -112 1589 -107Q1590 -101 1588 -93L1572 -4Q1571 2 1556 2ZM1666 4Q1655 4 1650 -3Q1644 -11 1646 -27Q1648 -43 1656 -59Q1665 -75 1677 -89Q1689 -103 1703 -111Q1716 -120 1729 -120Q1735 -120 1741 -117Q1748 -115 1752 -110Q1757 -105 1757 -97L1739 -107Q1744 -108 1750 -112Q1756 -116 1760 -122Q1760 -123 1762 -122Q1763 -122 1763 -121L1746 -27Q1743 -13 1749 -13Q1752 -13 1756 -15Q1760 -18 1765 -23Q1766 -24 1767 -23Q1768 -22 1768 -21Q1758 -10 1750 -3Q1742 3 1734 3Q1724 3 1721 -4Q1718 -11 1720 -27L1727 -69L1734 -74Q1726 -49 1715 -32Q1704 -14 1691 -5Q1678 4 1666 4ZM1685 -18Q1692 -18 1699 -24Q1706 -29 1713 -38Q1719 -47 1723 -57Q1727 -68 1729 -76Q1731 -89 1727 -97Q1723 -105 1714 -105Q1706 -105 1697 -98Q1689 -91 1683 -79Q1677 -67 1674 -52Q1671 -33 1675 -25Q1678 -18 1685 -18ZM1940 3Q1930 3 1928 -5Q1925 -12 1927 -27L1936 -74Q1939 -89 1937 -96Q1935 -103 1929 -103Q1922 -103 1913 -92Q1904 -81 1896 -59Q1888 -37 1883 -4L1877 -4Q1883 -40 1894 -66Q1904 -92 1917 -106Q1930 -120 1945 -120Q1956 -120 1961 -110Q1966 -100 1962 -80L1953 -27Q1951 -18 1953 -15Q1954 -13 1957 -13Q1960 -13 1964 -16Q1967 -19 1972 -23Q1973 -24 1975 -23Q1976 -22 1975 -21Q1965 -10 1957 -3Q1949 3 1940 3ZM1799 2Q1794 2 1792 2Q1790 1 1790 0Q1790 -1 1791 -8Q1793 -14 1794 -22L1806 -89Q1809 -104 1802 -104Q1799 -104 1794 -101Q1790 -98 1784 -92Q1784 -91 1782 -92Q1781 -93 1782 -94Q1793 -107 1802 -113Q1810 -118 1819 -118Q1828 -118 1831 -112Q1834 -105 1832 -93L1816 -4Q1815 2 1799 2ZM1866 2Q1860 2 1858 2Q1856 1 1856 0Q1856 -1 1858 -8Q1859 -14 1861 -22L1870 -75Q1873 -90 1871 -96Q1868 -103 1862 -103Q1855 -103 1846 -91Q1837 -79 1829 -57Q1821 -35 1816 -4L1811 -4Q1816 -40 1827 -66Q1837 -92 1850 -106Q1863 -120 1878 -120Q1890 -120 1895 -110Q1900 -101 1897 -81L1883 -4Q1882 2 1866 2ZM2014 3Q2004 3 2001 -5Q1998 -12 2001 -27L2014 -89Q2017 -104 2009 -104Q2006 -104 2002 -101Q1997 -98 1992 -92Q1991 -91 1990 -92Q1988 -93 1989 -94Q2000 -107 2009 -113Q2018 -118 2026 -118Q2036 -118 2038 -112Q2042 -105 2039 -93L2026 -27Q2025 -18 2026 -15Q2028 -13 2030 -13Q2034 -13 2038 -16Q2042 -19 2046 -23Q2048 -24 2049 -23Q2050 -22 2049 -21Q2039 -10 2031 -3Q2023 3 2014 3ZM2034 -150Q2026 -150 2022 -154Q2017 -159 2017 -167Q2017 -174 2022 -179Q2026 -183 2034 -183Q2042 -183 2046 -179Q2051 -174 2051 -167Q2051 -150 2034 -150ZM2090 4Q2083 4 2076 0Q2069 -4 2066 -13Q2062 -22 2065 -38Q2068 -54 2076 -69Q2085 -83 2096 -95Q2108 -106 2121 -113Q2134 -120 2146 -120Q2156 -120 2164 -115Q2171 -110 2172 -100L2157 -74Q2148 -51 2138 -34Q2127 -16 2115 -6Q2103 4 2090 4ZM2105 -17Q2114 -17 2121 -24Q2129 -30 2135 -40Q2141 -50 2146 -60Q2150 -70 2151 -78Q2153 -92 2146 -98Q2139 -105 2130 -105Q2116 -105 2106 -92Q2096 -78 2091 -54Q2088 -35 2092 -26Q2096 -17 2105 -17ZM2155 3Q2144 3 2142 -5Q2139 -12 2141 -27L2169 -177Q2171 -191 2168 -194Q2164 -197 2152 -191Q2150 -191 2150 -193Q2149 -194 2150 -195L2197 -218Q2198 -218 2200 -217Q2201 -216 2200 -215L2167 -27Q2165 -18 2167 -15Q2168 -13 2170 -13Q2174 -13 2178 -16Q2182 -19 2186 -23Q2188 -24 2189 -23Q2190 -22 2189 -21Q2180 -10 2171 -3Q2163 3 2155 3ZM2242 4Q2225 4 2215 -5Q2206 -14 2203 -27Q2200 -41 2203 -56Q2205 -67 2211 -79Q2218 -90 2227 -99Q2237 -109 2249 -114Q2261 -120 2276 -120Q2288 -120 2294 -116Q2300 -111 2300 -104Q2299 -96 2291 -88Q2284 -81 2272 -76Q2260 -70 2246 -66Q2231 -62 2216 -60L2217 -64Q2238 -68 2253 -75Q2267 -83 2269 -97Q2270 -104 2268 -108Q2265 -112 2260 -112Q2253 -112 2247 -105Q2242 -99 2238 -89Q2234 -78 2232 -65Q2229 -50 2231 -38Q2234 -25 2241 -17Q2248 -10 2260 -10Q2266 -10 2273 -12Q2281 -14 2287 -19Q2288 -20 2289 -18Q2290 -17 2289 -16Q2278 -5 2266 -1Q2254 4 2242 4Z"/></svg></h1>
<div class="connection"><span id="conn" role="status">Verbinde …</span><span id="activeProfile"></span></div>
<div class="drive" id="drive">
<div class="dial"><svg viewBox="0 0 200 172" aria-hidden="true">
<ellipse cx="100" cy="162" rx="75" ry="5" fill="#465338" opacity=".19"/>
<circle cx="100" cy="101" r="86" fill="url(#glow)" opacity=".34"/>
<path d="M98 24h4v123h-4z" fill="#eab269"/>
<path d="M80 48Q75 84 54 143H47Q69 79 74 48M120 48Q125 84 146 143H153Q131 79 126 48" fill="#d39751" stroke="#995029" stroke-width="1"/>
<path d="M76 49Q71 85 50 143M124 49Q129 85 150 143" stroke="#ffe0a2" stroke-width="3" fill="none"/>
<g transform="translate(100 32) scale(1 .276)"><g id="axis"><use href="#blade"/><use href="#blade" transform="rotate(36)"/><use href="#blade" transform="rotate(72)"/><use href="#blade" transform="rotate(108)"/><use href="#blade" transform="rotate(144)"/><use href="#blade" transform="rotate(180)"/><use href="#blade" transform="rotate(216)"/><use href="#blade" transform="rotate(252)"/><use href="#blade" transform="rotate(288)"/><use href="#blade" transform="rotate(324)"/><circle cx="9" cy="-68" r="6" fill="#ad3028"/></g></g>
<path d="M94 41v-9h12v9" fill="url(#wood)"/><circle cx="100" cy="27" r="6.5" fill="#c24130"/><circle cx="98" cy="24" r="2" fill="#ffd478"/>
<path fill="url(#wood)" d="M73 51L100 39 127 51v5H73Z"/><path d="M73 52H127" stroke="#a93027" stroke-width="3"/>
<use href="#tinyTree" transform="translate(100 86) scale(.72)"/>
<use href="#carver" transform="translate(86 86) scale(.69)" color="#b6392e"/><use href="#carver" transform="translate(114 86) scale(-.69 .69)" color="#b6392e"/>
<rect x="61" y="86" width="78" height="10" rx="3" fill="url(#floor)"/><path d="M62 91h76" stroke="#a9372e" stroke-width="3"/>
<use href="#strut" transform="translate(68 139)"/><use href="#strut" transform="translate(132 139)"/>
<use href="#tinyTree" transform="translate(100 139)"/>
<use href="#carver" transform="translate(80 139) scale(1.1)" color="#c5432d"/><use href="#carver" transform="translate(120 139) scale(-1.1 1.1)" color="#28705a"/>
<path d="M18 127Q20 142 47 142M182 127Q180 142 153 142" stroke="#edb85b" stroke-width="4" fill="none"/>
<use href="#candle" transform="translate(19 128)"/><use href="#candle" transform="translate(181 128)"/>
<use href="#candle" transform="translate(42 142) scale(1.16)"/><use href="#candle" transform="translate(158 142) scale(1.16)"/>
<rect x="32" y="139" width="136" height="7" rx="2.8" fill="url(#floor)"/>
<rect x="39" y="146" width="122" height="12" rx="2" fill="#992825"/>
<path stroke="#f7cb75" stroke-width="2.5" stroke-dasharray="3 7" d="M44 152H158"/>
<rect x="35" y="157" width="130" height="5" rx="2" fill="url(#wood)"/>
<use href="#spark" transform="translate(100 152) scale(1.55)" color="#ffe291"/>
</svg></div>
<div class="reading"><div class="orn" aria-hidden="true"><svg viewBox="0 0 100 19"><path d="M1 10h34m30 0h34" stroke="currentColor"/><use href="#spark" transform="translate(50 9.5) scale(1.16)"/><use href="#spark" transform="translate(37 10) scale(.47)"/><use href="#spark" transform="translate(63 10) scale(.47)"/></svg></div>
<h2 id="mode" aria-live="polite">Verbinde …</h2><div id="progress">Warte auf den NodeMCU</div></div></div>
</header>
<nav aria-label="Ansicht">
<button id="tabMotor" aria-controls="controller" aria-pressed="true"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 15v6m-4 0h8M12 11 8 3l-5 2 7 7m2-1 8-4-2-5-6 7m0 2 4 8 5-2-7-7m-2 1-8 4 2 5 6-7"/><circle cx="12" cy="11" r="2.1" fill="currentColor"/></svg>Motor</button>
<button id="tabLed" aria-controls="lighting" aria-pressed="false"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M9 15c0-3-3-3-3-7a6 6 0 1112 0c0 4-3 4-3 7zM9 18h6m-5 3h4M12 15V9m-2-1 2 2 2-2"/></svg>LED</button>
<button id="tabTime" aria-controls="schedule" aria-pressed="false"><svg viewBox="0 0 24 24" aria-hidden="true"><circle cx="12" cy="12" r="9"/><path d="M12 6v6l4 2"/></svg>Zeitplan</button>
<button id="tabWifi" aria-controls="network" aria-pressed="false"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M2 8a16 16 0 0 1 20 0M5.5 12a10.5 10.5 0 0 1 13 0M9 16a5 5 0 0 1 6 0"/><circle cx="12" cy="20" r="1" fill="currentColor"/></svg>WLAN</button>
<button id="tabSettings" aria-controls="hardware" aria-pressed="false"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M3 5h4m4 0h10M3 12h10m4 0h4M3 19h4m4 0h10"/><circle cx="9" cy="5" r="2"/><circle cx="15" cy="12" r="2"/><circle cx="9" cy="19" r="2"/></svg>Einstellungen</button>
</nav>
<div id="firstRun" hidden><strong>Vor dem ersten Motorstart</strong><br>Vor dem Umstecken alle Versorgungen und USB trennen. Den Motor abstecken und die Hinweise zum Treiberprofil beachten.<button id="goSettings">Treiberprofil wählen</button></div>
<div id="restartBoard" hidden role="alert"><strong>Neustart erforderlich</strong><br>USB abziehen und die Module bei abgeschalteter Versorgung gemäß dem gewählten Profil anschließen. Danach die Steuerung neu starten. Motor und Lichtmodul bleiben bis dahin gesperrt.</div>
<section id="controller">
<div class="control"><div class="row"><label for="rpm">Pyramidendrehzahl</label><strong id="value"><span id="num">1,00</span> <small>U/min</small></strong></div>
<div id="speedLine"><button type="button" class="adjustRpm" aria-label="Drehzahl eine Stufe senken" id="rpmDown" disabled hidden>−</button><div class="slider"><input type="range" min="0.25" max="2" value="1" id="rpm" step="0.05" disabled><div class="track" aria-hidden="true"><div class="ball"><svg viewBox="-11 -11 22 22"><use href="#frost"/></svg></div></div></div>
<button type="button" class="adjustRpm" aria-label="Drehzahl eine Stufe erhöhen" id="rpmUp" disabled hidden>+</button></div>
<div class="row small"><span id="rpmMin">0,25</span><span id="wheel"></span><span id="rpmMax">2,00</span></div></div>
<div class="pair modes"><button id="relative" aria-pressed="true" disabled>Motorwinkel</button><button id="endless" aria-pressed="false" disabled>Dauerlauf</button></div>
<div id="angles"><button data-angle="45" disabled>45°</button><button data-angle="90" aria-pressed="true" disabled>90°</button><button data-angle="180" disabled>180°</button><div class="custom"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M4 16L17 3l4 4L8 20l-5 1zM14 6l4 4"/></svg><input type="number" inputmode="numeric" min="1" max="3600" value="90" class="angle" aria-label="Eigener Motorwinkel in Grad" id="degrees" disabled><span>°</span></div></div>
<div id="continuous" hidden>Sollwert für Ø 31,3 / 120 mm. Mit Stopp beenden.</div>
<div class="opts">
<label class="switch" for="free"><svg aria-hidden="true" viewBox="0 0 24 24"><rect x="5" y="2" width="14" height="20" rx="3"/><path d="M11 18h2M10 5h4"/></svg>Ohne Smartphone weiterlaufen<input id="free" type="checkbox" role="switch" disabled></label>
<label class="switch" for="restart"><svg aria-hidden="true" viewBox="0 0 24 24"><path d="M7 5a8.6 8.6 0 1 0 10 0M12 2v10"/></svg>Wiederanlauf nach Stromausfall<input id="restart" type="checkbox" role="switch" disabled></label>
<div id="extraBox" hidden><label class="switch" for="extraResume">Stromausfall zusätzlich erkennen<input id="extraResume" type="checkbox" role="switch" disabled></label>
<p>Für Geräte, die nach Stromausfall „Externer Reset“ melden. Geht die RTC-Markierung verloren, kann der Motor auch nach einem Reset selbstständig starten.</p></div>
</div>
<div class="pair action">
<button id="left" disabled><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.1" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M4 10a8.4 8.4 0 1 1 1 7 M4 3v7h7"/></svg> Links</button>
<button id="right" disabled><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.1" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M20 10a8.4 8.4 0 1 0-1 7 M20 3v7h-7"/></svg> Rechts</button>
</div>
</section>
<section id="lighting" hidden>
<p id="irOnly" hidden>Beim ULN2003 steuert der IR-Sender an D8 die RGB-Box. D6 ist für den Motor belegt.</p>
<div id="pwmLight" hidden>
<div class="row"><h2>Pyramidenlicht</h2><span id="pwmStatus" class="lampTag off">Prüfe …</span></div>
<div class="control"><div class="row"><label for="inside">Innenlicht</label><output id="insideValue" for="inside">0 %</output></div>
<div class="slider"><input id="inside" type="range" min="0" max="100" step="1" value="0" disabled><div class="track" aria-hidden="true"><div class="ball"><svg viewBox="-11 -11 22 22"><use href="#frost"/></svg></div></div></div></div>
<div class="control"><div class="row"><label for="candles">LED-Kerzen</label><output id="candlesValue" for="candles">0 %</output></div>
<div class="slider"><input id="candles" type="range" min="0" max="100" step="1" value="0" disabled><div class="track" aria-hidden="true"><div class="ball"><svg viewBox="-11 -11 22 22"><use href="#frost"/></svg></div></div></div></div>
<div class="pwmButtons"><button id="pwmScene" disabled>Lichtszene</button><button id="pwmOff" disabled>Beide aus</button></div>
<button id="pwmSave" disabled>Als Lichtszene speichern</button>
<p id="pwmInfo" role="status">Die Leuchten bleiben beim Einschalten der Pyramide aus.</p>
<button id="pwmProbe" hidden>Modul erneut suchen</button>
</div>
<div class="remoteHead">
<div class="row"><h2>RGB-Fernbedienung</h2><button id="irEdit" aria-pressed="false">Codes</button></div>
<div id="irMsg" role="status">IR-Sender an D8 erforderlich.</div>
</div>
<div id="irBox" class="formBlock" hidden>
<h3 id="irTitle">Taste wählen</h3>
<p id="irDetail"></p>
<label for="irCode">NEC-Code · 8 Hex-Zeichen</label>
<input id="irCode" maxlength="8" autocapitalize="characters" autocomplete="off" spellcheck="false" placeholder="z. B. 00FF1AE5">
<div class="pair"><button id="irSave">Speichern</button><button id="irReset">Standardcode</button></div>
<button id="irCancel" style="width:100%;margin-top:8px">Abbrechen</button>
</div>
<div id="remote" role="group" aria-label="44 Infrarottasten"></div>
<p id="irLock"></p>
<details><summary>Hinweise zum IR-Sender</summary>
<p>Richte die IR-LED an D8 auf den Empfänger der RGB-Box. Die LED benötigt eine Transistorstufe und einen Vorwiderstand. Niemals 12 V an den NodeMCU anschließen.</p>
<p>Die Box gibt keine Rückmeldung. „Gesendet“ bestätigt nur den Sendebefehl. Über „Codes“ kannst du die NEC-Codes einzelner Tasten eingeben.</p></details>
</section>
<section id="schedule" hidden>
<div class="netStatus">
<div class="eyebrow">GERÄTEZEIT · EUROPA / BERLIN</div>
<h2 id="clockValue">Uhrzeit fehlt</h2>
<p id="clockSource"></p>
<button id="setClock" disabled>Uhrzeit vom Handy übernehmen</button>
<p id="clockMsg" role="status"></p>
</div>
<p id="timeLock" class="warn"></p>
<div id="scheduleForm">
<div class="formBlock">
<label class="switch" for="me"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 15v6m-4 0h8M12 11 8 3l-5 2 7 7m2-1 8-4-2-5-6 7m0 2 4 8 5-2-7-7m-2 1-8 4 2 5 6-7"/></svg>Motor<input id="me" type="checkbox" role="switch" disabled></label>
<div id="motorTimes" hidden>
<div class="timePair"><label>Start<input id="ms" type="time" value="16:00" required></label><label>Stopp<input id="mt" type="time" value="22:00" required></label></div>
<div class="days" id="md" role="group" aria-label="Starttage für den Motor"></div>
<div class="timePair"><label><span id="planUnit">Pyramidendrehzahl</span><select id="pr"></select><input id="prExact" hidden disabled inputmode="decimal" maxlength="6" autocomplete="off" aria-label="Pyramidendrehzahl in U/min" aria-describedby="prHelp"><span id="prHelp" hidden></span></label><label>Drehrichtung<select id="pd"><option value="1">Rechts</option><option value="-1">Links</option></select></label></div>
<p>Der Motor läuft bis zur Stoppzeit auch ohne Handy. „Stopp“ beendet den Lauf bis zum nächsten Starttermin. Manuell gestartete Fahrten bleiben unabhängig.</p>
</div>
<p class="saved" id="motorSummary"></p>
</div>
<div class="formBlock">
<label class="switch" for="le"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M9 15c0-3-3-3-3-7a6 6 0 1112 0c0 4-3 4-3 7zM9 18h6m-5 3h4M12 15V9m-2-1 2 2 2-2"/></svg>RGB-Licht über IR<input id="le" type="checkbox" role="switch" disabled></label>
<div id="lightTimes" hidden>
<div class="timePair"><label>Ein<input id="ls" type="time" value="16:00" required></label><label>Aus<input id="lt" type="time" value="22:00" required></label></div>
<div class="days" id="ld" role="group" aria-label="Starttage für das Licht"></div>
<label for="pc">Farbe beim Einschalten</label>
<select id="pc"><option value="255">Bisherige Farbe behalten</option></select>
</div>
<p class="saved" id="lightSummary"></p>
<div id="lampCheck" hidden>
<strong id="lampState"></strong>
<p>Die IR-Box hat nur eine Umschalttaste und meldet den Zustand nicht zurück. Bestätige nach jedem Neustart und nach Nutzung der Fernbedienung den tatsächlichen Zustand. Diese Tasten senden kein Signal.</p>
<div class="pair"><button id="lampOn">Licht ist an</button><button id="lampOff">Licht ist aus</button></div>
<p id="lampMsg" role="status"></p>
</div>
</div>
</div>
<p>Wähle die Starttage. Liegt das Ende vor dem Start, gilt es für den Folgetag. Der Plan greift ab dem nächsten Schaltzeitpunkt. Verpasste Starts werden nicht nachgeholt.</p>
<p id="timeCaution" class="warn"></p>
<button id="saveProgram" disabled>Zeitplan speichern</button>
<p id="planMsg" role="status"></p>
</section>
<section id="hardware" hidden>
<h2>Einstellungen</h2>
<p id="hwLock" class="warn"></p>
<p id="hwFirst" class="warn" hidden>Wähle den eingebauten Treiber und speichere das Profil. Bis dahin bleibt der Motor gesperrt. Nur über USB versorgen. Beim unveränderten ULN2003 mit IR genügt es, zuvor stromlos den Motorstecker und die externen Netzteile zu trennen. Für TMC2209 oder einen Umbau alle Module abklemmen.</p>
<div class="formBlock">
<fieldset><legend>Treiberprofil</legend>
<label class="choice"><input name="driver" type="radio" value="0" disabled>Watterott SilentStepStick TMC2209&nbsp;V2</label>
<label class="choice"><input name="driver" type="radio" value="1" disabled>BIGTREETECH TMC2209 V1.3</label>
<label class="choice"><input name="driver" type="radio" value="2" disabled>ULN2003 · 28BYJ-48 (5 V)</label>
</fieldset>
<p id="tmcHint">STEP/DIR mit 1/16-Mikroschritten. Den Motorstrom am Modul einstellen. Die Steuerung nutzt kein UART.</p>
<p id="ulnHint" hidden>4.096 Halbschritte pro Umdrehung der Getriebewelle. D6 ist für IN4 reserviert. Kein PCA9685 anschließen.</p>
<button type="button" id="openPlans" aria-haspopup="dialog" aria-controls="wireDialog" disabled><svg aria-hidden="true" viewBox="0 0 24 24"><rect x="2" y="3" width="6" height="18" rx="1.5"/><rect x="16" y="3" width="6" height="18" rx="1.5"/><path d="M8 7h8M8 12h8M8 17h8M5 7v.25M5 12v.25M5 17v.25M19 7v.25M19 12v.25M19 17v.25"/></svg>Anschlusspläne</button>
<details id="driverHelp" hidden><summary>Anschlüsse für dieses Profil</summary>
<dl id="ulnPins" hidden><dt>IN1 / IN2</dt><dd>D1 / D2</dd><dt>IN3 / IN4</dt><dd>D5 / D6</dd><dt>IR-Sender</dt><dd>D8</dd><dt>D7</dt><dd>Frei lassen</dd></dl>
<dl id="tmcPins"><dt>STEP / DIR / EN</dt><dd>D1 / D2 / D5</dd><dt>MS1 und MS2</dt><dd>Beide an VIO (3,3 V)</dd><dt>Motorpaare</dt><dd id="motorPairs"></dd><dt id="driverPin"></dt><dd id="driverWire"></dd></dl>
</details>
</div>
<div class="formBlock" id="gearBox" hidden>
<h3>Riemenantrieb</h3>
<label for="gearMode">Übersetzung festlegen</label>
<select id="gearMode" disabled><option value="0">Bisherige Scheiben</option><option value="1">Übersetzung direkt</option><option value="2">Wirkdurchmesser</option></select>
<p id="gearHelp"></p>
<label id="ratioField" hidden>Motorumdrehungen je Pyramidenumdrehung<input id="ratioInput" inputmode="decimal" maxlength="7" autocomplete="off" disabled></label>
<div class="timePair" id="discFields" hidden>
<label>Motor Ø (mm)<input id="motorDia" inputmode="decimal" maxlength="6" autocomplete="off" disabled></label>
<label>Pyramide Ø (mm)<input id="wheelDia" inputmode="decimal" maxlength="6" autocomplete="off" disabled></label>
</div>
<label for="motorLimit">Max. Motordrehzahl (U/min)</label>
<input id="motorLimit" inputmode="numeric" maxlength="3" autocomplete="off" disabled aria-describedby="limitHelp">
<p id="limitHelp">Ganze Zahl von 1 bis 120. Ab Werk 8 U/min.</p>
<div class="gearCalc" aria-live="polite">
<svg viewBox="0 0 108 70" fill="none" stroke="#28634c" stroke-width="2.4" aria-hidden="true">
<path d="M15 20 L70 6 M15 50 L70 64" stroke="#916029" stroke-linecap="round"/>
<circle cx="19" cy="35" r="15"/><circle cx="77" cy="35" r="30"/>
<path d="M77 10v17m0 16v17M52 35h17m16 0h17" opacity=".5"/>
<circle cx="19" cy="35" r="4" fill="#fffdf6"/><circle cx="77" cy="35" r="7" fill="#fffdf6"/>
</svg>
<div><strong id="gearResult"></strong><output id="gearOutput" for="gearMode ratioInput motorDia wheelDia motorLimit"></output></div>
</div>
<p id="gearHint">Berechnete Sollwerte ohne Drehzahlsensor. Beginne langsam und erhöhe die Drehzahl nur bei ruhigem Lauf.</p>
<p id="gearWarning" hidden></p>
</div>
<div class="formBlock">
<label class="switch" for="ledOn"><span id="ledSpot" aria-hidden="true"></span>Status-LED am ESP<input id="ledOn" type="checkbox" role="switch" disabled></label>
<div class="row"><label for="ledPct">Helligkeit</label><output id="ledPctValue" for="ledPct"></output></div>
<div class="slider"><input id="ledPct" type="range" min="1" max="100" step="1" value="25" disabled><div class="track" aria-hidden="true"><div class="ball"><svg viewBox="-11 -11 22 22"><use href="#frost"/></svg></div></div></div>
<p id="hwOff" hidden>Die Helligkeit bleibt beim Ausschalten gespeichert.</p>
<details><summary>Was zeigt die blaue LED an?</summary>
<dl><dt>Alle 3 s kurz</dt><dd>Betriebsbereit</dd><dt>Langsam</dt><dd>Motor wird angesteuert</dd><dt>Schnell</dt><dd>WLAN verbindet sich</dd><dt>Dreimal</dt><dd>Speicherfehler, Ausfall eines erkannten Lichtmoduls oder WLAN-Adresskonflikt</dd><dt>Dauerlicht</dt><dd>Firmware wird übertragen</dd></dl>
</details>
</div>
<p id="hwChanging" class="warn" hidden>Beim Profilwechsel werden der automatische Wiederanlauf und der Motorzeitplan ausgeschaltet.</p>
<button id="saveHardware" disabled>Einstellungen speichern</button>
<p id="hwMsg" role="status"></p>
<div class="formBlock" id="bootInfo">
<h3>Letzter Gerätestart</h3>
<dl><dt>Startgrund</dt><dd id="bootReason"></dd>
<dt>Startauftrag</dt><dd id="bootArmed"></dd>
<dt>Ergebnis</dt><dd id="resumeResult"></dd></dl>
<p id="bootHint"></p>
</div>
<p class="wiring"><span id="pcaHint"><strong>Optionales Lichtmodul PCA9685</strong><br>Falls vorhanden, SCL von D4 auf D7 umstecken. SDA an D6 und /OE an D0 lassen. </span><span id="ulnWiring" hidden><strong>ULN2003 mit 28BYJ-48</strong><br>IN1 bis IN4 an D1, D2, D5 und D6. D7 bleibt frei. </span>D4 ist für die interne LED reserviert. Den IR-Sender an D8 lassen und einen eventuell vorhandenen IR-Empfänger an D7 entfernen. Verdrahtung nur im spannungsfreien Zustand ändern.</p>
</section>
<section id="network" hidden>
<div class="netStatus">
<div class="eyebrow" id="via">NETZWERK</div>
<h2 id="netHead">Verbindung prüfen</h2>
<p id="netDetail"></p><p id="apStatus"></p>
<div id="lanInfo" hidden><p>Im Heimnetz erreichst du die Steuerung unter <strong id="ip"></strong> oder <strong>http://cm-stepcontrol.local</strong>, wenn dein Gerät lokale Namen erkennt.</p>
<p>Benutzername <strong>admin</strong> und gespeichertes Gerätepasswort.</p></div>
<p id="flashInfo" hidden></p>
</div>
<p id="netLock" class="warn"></p>
<div id="updater" class="formBlock">
<div class="updateHead"><h3>Firmware-Update</h3><span id="currentFw">1.10.4</span></div>
<p id="driverVersion"></p>
<div id="ghPanel" hidden>
<button id="ghCheck" disabled>Auf GitHub nach Updates suchen</button>
<p id="ghHint">Dein Browser braucht Internet. Die Suche startet nur auf Knopfdruck.</p>
<div id="ghRelease" hidden>
<strong id="ghVersion"></strong>
<p id="ghNotes"></p>
<p id="ghSize"></p>
</div>
<p id="ghMessage" role="status"></p>
<button id="ghFetch" hidden>Update laden und prüfen</button>
<div id="ghResult" hidden>
<details id="ghDetails"><summary>SHA-256 der CMU-Datei</summary><code id="ghDigest"></code></details>
<button id="ghSave">CMU-Datei speichern</button>
<p>Speichere die Datei vor dem WLAN-Wechsel. Im geschützten Motor-WLAN kannst du sie unten auswählen. Beim Neuladen geht der Zwischenspeicher verloren.</p>
</div>
</div>
<div class="installHead">Am Gerät installieren</div>
<p id="updateHelp"></p>
<div id="uploadForm" hidden>
<p>Nur passende CM-StepControl-Updates für diese Steuerung verwenden. Zuerst alle Netzteile und USB trennen. Beim unveränderten ULN2003 mit IR den Motorstecker abziehen. Bei TMC2209 oder Treiberwechsel alle Module abklemmen. Dann nur per USB versorgen.</p>
<div id="ghDirect" hidden>
<p id="ghChecked"></p>
<button id="ghInstall" disabled>Geprüftes Update installieren</button>
</div>
<div id="manualFile">
<label for="firmware">Lokale Update-Datei (.cmu)</label>
<input id="firmware" type="file" accept=".cmu">
<button id="installUpdate" disabled>Datei installieren</button>
</div>
</div>
<p id="updateMsg" role="status"></p>
</div>
<div id="netForm" hidden>
<div class="formBlock">
<h3>Motor-WLAN</h3>
<label for="apname">WLAN-Name · 1 bis 32 Byte</label>
<input id="apname" autocomplete="off" autocorrect="off" autocapitalize="off" spellcheck="false" maxlength="32">
<label for="openAP" class="switch">WLAN ohne Passwort<input id="openAP" type="checkbox" role="switch"></label>
<div id="openOpts" hidden>
<label for="openControls" class="switch">Bedienung ohne Anmeldung<input id="openControls" type="checkbox" role="switch"></label>
<p id="warning"></p>
<p>Zum Ändern der Einstellungen später FLASH am laufenden NodeMCU 3 Sekunden halten und loslassen. Verbinde dich mit dem geschützten WLAN mit dem Zusatz „-Setup“.</p>
</div>
<p>Das Gerätepasswort gilt für das geschützte WLAN und die Anmeldung als <strong>admin</strong>. Nach einer Erstinstallation oder einem Werksreset gilt 12345678. Ändere dieses Passwort nach der Einrichtung. Leere Felder behalten das bisherige Passwort bei.</p>
<label for="apkey">Neues Gerätepasswort</label><input id="apkey" type="password" maxlength="63" autocomplete="new-password" placeholder="8 bis 63 Zeichen">
<label for="apkey2">Passwort wiederholen</label><input id="apkey2" type="password" maxlength="63" autocomplete="new-password">
<p>Verwende Buchstaben ohne Umlaute, Ziffern, Leerzeichen oder ASCII-Sonderzeichen.</p>
</div>
<div class="formBlock">
<label class="switch" for="sta">Mit Heimnetz verbinden<input id="sta" type="checkbox" role="switch"></label>
<div id="homeFields" hidden>
<label for="ssid">WLAN-Name (SSID) · 2,4 GHz</label><input id="ssid" autocomplete="off" autocorrect="off" autocapitalize="off" spellcheck="false" maxlength="32">
<label for="psk">WLAN-Passwort des Routers</label><input id="psk" type="password" maxlength="63" autocomplete="new-password" placeholder="8 bis 63 Byte">
<p>Bei gleichem WLAN-Namen kannst du das Passwort leer lassen. Ohne Verbindung zum Router bleibt das Motor-WLAN erreichbar. Beim Ausschalten des Heimnetzes verwirft die Steuerung dessen Zugangsdaten.</p>
</div>
</div>
<p>Nach dem Speichern kann die Verbindung kurz abbrechen. Verbinde dich danach mit dem gewählten Motor-WLAN.</p>
<button id="saveWifi">WLAN speichern</button>
</div>
<p id="wifiMsg" role="status"></p>
</section>
<button id="stop">Stopp</button>
<div id="notice" role="status">Die Seite während der Fahrt geöffnet lassen.</div>
<footer><svg viewBox="0 0 44 17" aria-hidden="true"><path stroke="currentColor" d="M0 9h30"/><use href="#spark" transform="translate(37 9) scale(.8)"/></svg><div class="credit">Version 1.10.4<strong>Ersteller · © 2026 C. Mihalik</strong></div><svg viewBox="0 0 44 17" aria-hidden="true"><path stroke="currentColor" d="M14 9h30"/><use href="#spark" transform="translate(7 9) scale(.8)"/></svg></footer>
</main>
<dialog id="wireDialog" aria-labelledby="wireTitle">
<!--BEGIN_WIRE_BODY-->
<div id="wireRoot">
<div class="wireTop">
 <div><div class="wireBrand">CM STEPCONTROL · 1.10.4</div><h2 id="wireTitle">Anschlusspläne</h2></div>
 <div class="wireActions">
  <button type="button" id="wirePrint" aria-label="Plan drucken oder als PDF speichern" title="Plan drucken oder als PDF speichern"><svg aria-hidden="true" viewBox="0 0 24 24"><path d="M6 8V3h12v5M6 17H3V8h18v9h-3M6 13h12v8H6zM17 10.5h1"/></svg><span>Drucken</span></button>
  <button type="button" id="wireClose" hidden aria-label="Anschlusspläne schließen" title="Schließen"><svg aria-hidden="true" viewBox="0 0 24 24"><path d="M5 5l14 14m0-14L5 19"/></svg></button>
 </div>
</div>
<div class="wireBody">
 <div class="wireTools">
  <select id="wireProfile" aria-label="Anschlussplan für Treiberprofil">
   <option value="uln2003">ULN2003 · 28BYJ-48 (5 V)</option>
   <option value="bigtreetech">BIGTREETECH TMC2209 V1.3</option>
   <option value="watterott">Watterott TMC2209 V2</option>
  </select>
  <div class="wireTabs" role="group" aria-label="Baugruppe">
   <button id="wireMotor" type="button">Motor</button>
   <button id="wireIr" type="button">IR &amp; LED</button>
   <button id="wirePca" type="button">PCA9685</button>
  </div>
 </div>
 <div id="wirePrintName"></div>
 <div class="wireMeta"><span id="wireContext">Die Auswahl ändert nur den angezeigten Plan.</span><span>Zum Hervorheben eine Leitung antippen.</span></div>
 <div class="wireWarn"><b aria-hidden="true">!</b><div>Motor stoppen. Vor dem Umstecken alle Netzteile und USB trennen.</div></div>
 <div id="wireContent"></div>
 <div class="wireFoot"><span>Funktionsplan · Anschlussnamen am Modul prüfen. Die Positionen sind schematisch.</span><span>NodeMCU V3 · ESP8266</span></div>
</div>
</div>
<!--END_WIRE_BODY-->
</dialog><script>
'use strict';
const $=id=>document.getElementById(id);
const presets=Array.from(document.querySelectorAll('[data-angle]'));
const gearKeys=['gearMode','motor10','wheel10','ratio1000','motorLimit'];
const gearDefaults={gearMode:0,motor10:296,wheel10:1183,ratio1000:4000,motorLimit:8};
const gearNum=g=>g.gearMode===1?g.ratio1000:g.gearMode===2?g.wheel10:1183;
const gearDen=g=>g.gearMode===1?1000:g.gearMode===2?g.motor10:296;
const ratio=g=>gearNum(g||gearDefaults)/gearDen(g||gearDefaults);
const gearText=g=>Number(ratio(g).toFixed(3)).toString().replace('.',',')+' : 1';
const gearKey=g=>gearKeys.map(k=>g[k]??gearDefaults[k]).join('/');
const gearMax=g=>Math.floor(g.motorLimit*20*gearDen(g)/gearNum(g))*5;
const wheelRatio=s=>1/ratio(s);
const isUln=s=>!!s&&s.driver===2;
const stepCount=s=>isUln(s)?4096:3200;
const speedUnit=s=>isUln(s)?25:100;
const moveReady=s=>!!s&&s.configured&&!s.rebootNeeded;
const hasPwm=s=>moveReady(s)&&!isUln(s);
const rpm=$('rpm'), deg=$('degrees'), free=$('free'), restart=$('restart'), sta=$('sta');
const ssid=$('ssid'), psk=$('psk'), apkey=$('apkey'), apkey2=$('apkey2');
const apname=$('apname'), openAP=$('openAP'), openControls=$('openControls');
let settings=false, led=false, timing=false, motorDirty=false;
let continuous=false, data=null, mine=0, online=false, pending='', epoch=0, timer=0, received=0;
let wifi=false, netDirty=false, editingSpeed=false, startingSupervised=false, switchUntil=0, note='', noteUntil=0;
function info(message,warn=false){
 if($('notice').textContent!==message)$('notice').textContent=message;
 $('notice').className=warn?'warn':'';
}
function warn(text){note=text;noteUntil=Date.now()+4500;info(text,true)}
function valid(){return continuous || (/^[0-9]{1,4}$/.test(deg.value) && +deg.value>0 && +deg.value<=3600)}
function busy(s){return !!s&&(s.reason===1||s.reason===5)}
function message(text,ok=false){
 $('wifiMsg').textContent=text;
 $('wifiMsg').className=ok?'ok':'warn';
}
function anonymous(s){return !!(s&&s.direct&&s.open&&s.public&&!s.setup&&!s.maintain)}
function directName(s){
 if(s.apcurrent)return s.apcurrent;
 if(!s.maintain||!s.open)return s.apname;
 let prefix='';
 for(const c of s.apname){
  if(new TextEncoder().encode(prefix+c).length>26)break;
  prefix+=c;
 }
 return prefix+'-Setup';
}
function setupHelp(s){
 return 'Für Änderungen FLASH am laufenden NodeMCU 3 Sekunden halten und loslassen. Die Taste stoppt den Motor. Verbinde dich dann mit dem geschützten WLAN „'+directName({...s,apcurrent:'',maintain:1})+'“ und öffne http://192.168.4.1. Nach 12 Sekunden setzt FLASH alle Einstellungen zurück.';
}
function switchTab(view){
 if(led&&view!=='led')clearIR();
 settings=view==='settings';
 $('hardware').hidden=!settings;
 $('tabSettings').setAttribute('aria-pressed',String(settings));
 led=view==='led';wifi=view==='wifi';timing=view==='time';
 $('tabTime').setAttribute('aria-pressed',String(timing));
 $('schedule').hidden=!timing;
 $('tabWifi').setAttribute('aria-pressed',String(wifi));
 $('tabLed').setAttribute('aria-pressed',String(led));
 $('tabMotor').setAttribute('aria-pressed',String(!settings&&!wifi&&!led&&!timing));
 document.querySelector('header').classList.toggle('compact',settings||wifi||led||timing);
 $('controller').hidden=settings||wifi||led||timing;$('network').hidden=!wifi;$('lighting').hidden=!led;
 render();window.scrollTo(0,0);
}
function networkView(s){
 const changing=Date.now()<switchUntil||(s&&s.net===5);
 const ready=!!s&&!s.rebootNeeded&&online&&s.setup&&!busy(s)&&!changing&&!s.fault;
 const text=['Nur Motor-WLAN','Verbinde mit Heimnetz …','Im Heimnetz verbunden','Motor-WLAN als Rückfall','Adresskonflikt','WLAN wird umgestellt …'];
 $('via').textContent=!online?'NETZWERK':(s.direct?(s.maintain?'GESCHÜTZTE EINRICHTUNG':'DIREKTVERBINDUNG'):'HEIMNETZ');
 $('netHead').textContent=changing?'WLAN wird umgestellt …':(!online?'Kein Kontakt':text[s.net]||'Status prüfen');
 $('netDetail').textContent= !online?'Prüfe die WLAN-Verbindung am Smartphone.':
  (s.net===4?'Heimnetz und Motor-WLAN haben überlappende Adressen. Prüfe das Netz des Routers.':
  s.net===3?'Keine Verbindung zu „'+s.ssid+'“. Prüfe WLAN-Name, Passwort und Empfang.':
  s.sta?'Heimnetz „'+s.ssid+'“':'Eine Verbindung zum Router ist optional.');
 const auth=s&&s.open&&!s.maintain?(s.public?'Offen, Bedienung ohne Anmeldung.':'Offen, Anmeldung im Browser mit admin und Gerätepasswort.'):'Passwortgeschützt.';
 $('apStatus').textContent=!online?'':s.ap?'„'+directName(s)+'“ ist aktiv. '+auth+' Öffne im Motor-WLAN http://192.168.4.1.':
  'Das Motor-WLAN „'+s.apname+'“ ist aus. Bei Verbindungsproblemen wird es wieder eingeschaltet.';
 $('lanInfo').hidden=!(s&&s.lan&&online);
 $('ip').textContent=s&&s.lan?'http://'+s.lan:'';
 $('flashInfo').hidden=!online||!s.glitches;
 if(online&&s.glitches)$('flashInfo').textContent='FLASH (D3) · Seit dem Einschalten '+s.glitches+(s.glitches===1?' kurzes Signal ignoriert.':' kurze Signale ignoriert.');
 $('netForm').hidden=!ready;
 $('netLock').textContent=!online||changing?'':busy(s)?'Der Motor ist aktiv. Stoppe vor dem Ändern der WLAN-Einstellungen.':
   !s.setup?setupHelp(s):s.maintain?'Du bist im geschützten Einrichtungsmodus. Speichere die Einstellungen, um zurückzukehren.':'';
 $('homeFields').hidden=!sta.checked;
 $('openOpts').hidden=!openAP.checked;
 $('warning').textContent=openControls.checked?'Jeder in Funkreichweite kann Motor und IR-Box ohne Anmeldung steuern. Das gilt auch beim WLAN-Rückfall.':'Die Verbindung ist unverschlüsselt. Im Browser bleibt die Anmeldung mit admin und Gerätepasswort erforderlich.';
 $('saveWifi').disabled=!!pending||!ready;
 for(const el of [sta,ssid,psk,apkey,apkey2,apname,openAP,openControls])el.disabled=!ready||!!pending;
}
// Das Flügelrad folgt ausschließlich den gemeldeten STEP-Impulsen und der nominalen Übersetzung.
// Bei einem neuen Start den Zähler ohne Rückwärtsdrehung zurücksetzen.
let lastSteps=-1,rotorDirection=0;
function showRotor(s,moving){
 const axis=$('axis');
 if(lastSteps===s.done&&rotorDirection===s.dir)return;
 const jump=lastSteps<0||s.done<lastSteps||rotorDirection!==s.dir||s.done-lastSteps>stepCount(s)/2;
 axis.style.transitionDuration=jump||window.matchMedia('(prefers-reduced-motion: reduce)').matches?'0s':moving?(s.free?'.65s':'.38s'):'.14s';
 axis.style.transform='rotate('+(s.dir*s.done*360/stepCount(s)*(isUln(s)?1:wheelRatio(s)))+'deg)';
 lastSteps=s.done;rotorDirection=s.dir;
}
function render(){
 const s=data, moving=s&&s.reason===1, awaiting=s&&s.reason===5;
 const running=busy(s), locked=!moveReady(s)||running||!!pending||!online||s.net===5||Date.now()<switchUntil;
 $('openPlans').disabled=!online||running||!s||!!s.fault||pending==='start';
 if($('wireDialog').open&&$('openPlans').disabled)$('wireDialog').close();
 $('conn').textContent=online?'Verbunden':'Getrennt';
 $('conn').className=online?'ok':'';
 $('left').disabled=$('right').disabled=locked||!valid()||!!(s&&(!s.configured||s.fault||s.flash));
 for(let el of [$('relative'),$('endless'),deg,free,...presets]) el.disabled=locked;
 const untrusted=anonymous(s);
 if(untrusted&&!running)restart.checked=false;
 restart.disabled=locked||!free.checked||untrusted;
 $('extraBox').hidden=!continuous||!free.checked||!restart.checked||untrusted;
 $('extraResume').disabled=locked||$('extraBox').hidden;
 if($('extraBox').hidden)$('extraResume').checked=false;
 $('rpmUp').disabled=$('rpmDown').disabled=rpm.disabled=!moveReady(s)||!online||!!pending||!!awaiting||!!(s&&s.autoRun)||!!(moving&&!mine&&!s.free);
 $('angles').hidden=continuous;$('continuous').hidden=!continuous;
 $('relative').setAttribute('aria-pressed',String(!continuous));
 $('endless').setAttribute('aria-pressed',String(continuous));
 for(let el of presets)el.setAttribute('aria-pressed',String(+el.dataset.angle===+deg.value));
 $('stop').textContent=settings||led||wifi||timing?'Motor stoppen':'Stopp';
 $('stop').hidden=(settings||wifi||led||timing)&&online&&!running&&!s.fault&&pending!=='start';
 $('notice').hidden=(settings||wifi||led||timing)&&online&&!running&&!s.fault&&s.reason!==6;
 if(wifi){networkView(s);updateView(s)}
 $('restartBoard').hidden=!online||!s||!s.rebootNeeded;
 $('firstRun').hidden=!s||!online||!!s.configured||settings;
 if(settings)hardwareView(s);
 if(timing)timeView(s);
 if(led)lightView(s);
 if(!online){
  $('mode').textContent='Kein Kontakt';$('progress').textContent='Status unbekannt';
  info('Verbindung prüfen. Der Motor kann weiterlaufen. Bei Bedarf FLASH am NodeMCU drücken.',true);return;
 }
 const angle=Math.round(s.done*360/stepCount(s));
 showRotor(s,moving);
 const name=s.rebootNeeded?'Neustart nötig':!s.configured?'Profil fehlt':moving?(s.dir===1?'Rechtslauf':'Linkslauf'):awaiting?(s.wait?'Start in '+s.wait+' s':'Prüfe FLASH'):
  ['Bereit','','Fahrt beendet','Gestoppt','Signal verloren','','Lokal gestoppt'][s.reason]||'Bereit';
 if($('mode').textContent!==name){$('mode').textContent=name;$('mode').classList.toggle('long',name.length>11)}
 $('progress').textContent=awaiting?((s.dir===1?'Rechts':'Links')+' · '+(s.deg?'Motor '+s.deg+'°':'Dauerlauf')):
  s.reason===6?'FLASH · GPIO0':
  moving&&!s.total?'Motor ≈ '+angle+'°':
  (s.done||moving?('Motor ≈ '+angle+'°'+(s.total?' von '+Math.round(s.total*360/stepCount(s))+'°':'')):'Motor steht');
 if(s.resetFault)info('Werksreset nicht bestätigt. Motorversorgung ausgeschaltet lassen. Den Reset mit FLASH wiederholen oder im USB-Setup „Werkseinstellungen“ wählen.',true);
 else if(s.fault)info('Speicherfehler. Motorversorgung ausschalten. Mit Stopp die Einstellungen prüfen und den Speicher neu initialisieren.',true);
 else if(s.rebootNeeded)info('Neu starten, damit die Steuerung die neue Pinbelegung übernimmt.',true);
 else if(!s.configured)info('Bestätige vor dem ersten Start das Treiberprofil in den Einstellungen.',true);
 else if(awaiting)info((s.wait?'Automatischer Start in '+s.wait+' s.':'Prüfe die FLASH-Taste.')+' Tippe auf Stopp, um den Wiederanlauf abzubrechen.',true);
 else if(s.reason===6)info('Stopp über FLASH (D3/GPIO0)'+(s.done?' nach etwa '+angle+'°':'')+'. Ab etwa 25 ms gilt ein LOW-Signal als Tastendruck. '+(s.flash?'Lass die Taste los.':'Bei unerwartetem Stopp prüfe die Taste und die Verdrahtung an D3.'),true);
 else if(Date.now()<noteUntil)info(note,true);
 else if(!valid())info('Gib einen ganzen Winkel von 1 bis 3600 Grad ein.',true);
 else if(moving&&s.autoRun)info('Zeitplan aktiv. Der Motor läuft bis '+timeText(s.mt)+' Uhr. „Stopp“ beendet diese Fahrt.');
 else if(moving&&s.free)info('Der Motor läuft auch bei geschlossener Seite. '+(s.armed?(s.deg?'Bei Stromrückkehr beginnt der gesamte Winkel erneut.':'Der Wiederanlauf ist aktiv.'+(s.extraResume?' Zusätzliche Erkennung aktiv.':'')):'Kein Wiederanlauf nach Stromausfall.'));
 else if(moving&&!mine)info('Fahrt in einem anderen Fenster. Stopp ist verfügbar.',true);
 else if(moving)info('Lass die Seite geöffnet und den Bildschirm eingeschaltet. Stoppe vor einem Richtungswechsel.');
 else if(s.reason===4)info('Das Steuersignal fehlte. Die Fahrt wurde angehalten.',true);
 else if(untrusted)info('Offene Bedienung. Jeder in Reichweite kann den Motor steuern. Für den Wiederanlauf ist ein geschützter Zugang nötig.',true);
 else if(restart.checked)info('Wiederanlauf vorgewählt. Starte mit Links oder Rechts und bestätige den Wiederanlauf.'+(continuous?'':' Bei Stromrückkehr beginnt der volle Drehwinkel erneut.'),true);
 else if(s.resumeResult===3&&s.reason===3&&!s.done)info('Wiederanlauf gesperrt. Der NodeMCU hat keinen Kaltstart gemeldet. Details unter Einstellungen › Letzter Gerätestart.',true);
 else if(free.checked)info('Nach dem Start darfst du die Seite schließen. Bei Stromausfall bleibt der Motor anschließend aus.');
 else info('Für diese Fahrt muss die Seite offen bleiben. Der Winkel gilt am Motor. '+(isUln(s)?'Die Drehzahl gilt an der Getriebewelle.':'Die Pyramidendrehzahl ist ein Sollwert.'));
}
function sync(s,force=false){
 const changed=!data||data.k!==s.k;
 const starting=busy(s)&&(!busy(data)||changed);
 const familyChanged=!data||isUln(s)!==isUln(data)||gearKey(s)!==gearKey(data);
 if(familyChanged){motorDirty=editingSpeed=false;loadedPlan='';lastSteps=-1;setUnits(s)}
 const profile=s.configured?['Watterott TMC2209 V2','BIGTREETECH TMC2209 V1.3','ULN2003 · 28BYJ-48'][s.driver]:'Profil fehlt';
 $('activeProfile').textContent=profile;
 $('driverVersion').textContent=profile;
 if((familyChanged||s.rebootNeeded)&&planDirty)loadPlanSpeed(s);
 // Auch Stopp und WLAN-Speichern ändern k. Erst beim Start gilt die gemeldete Fahrt.
 if(!data||busy(s))motorDirty=false;
 if(!motorDirty&&(changed||force||starting)){
  continuous=s.deg===0;
  if(s.deg)deg.value=s.deg;
  free.checked=!!s.free;
  restart.checked=!!s.free&&!!s.armed;
  $('extraResume').checked=!!s.armed&&!!s.extraResume;
  editingSpeed=false;
 }
 if(!motorDirty&&!editingSpeed&&(familyChanged||changed||force||starting||(busy(s)&&!mine))){
  rpm.value=s.wheel100/speedUnit(s);setReading(s);
 }
 if(!netDirty){
  if(apname.value!==s.apname)apname.value=s.apname;
  openAP.checked=!!s.open;
  openControls.checked=!!s.open&&!!s.public;
  sta.checked=!!s.sta;
  if(ssid.value!==(s.ssid||''))ssid.value=s.ssid||'';
 }
 loadHardware(s);loadProgram(s);data=s;online=true;received=Date.now();
}
async function request(args){
 const ctl=new AbortController(),timeout=setTimeout(()=>ctl.abort(),args&&args.op==='wifi'?5200:1800);
 try{
  const res=await fetch('/api',args?{method:'POST',headers:{'X-Step':'1'},body:new URLSearchParams(args),cache:'no-store',signal:ctl.signal}:{cache:'no-store',signal:ctl.signal});
  const s=await res.json();
  if(!s.k||!Number.isInteger(s.reason))throw Error();
  return {s,ok:res.ok};
 }finally{clearTimeout(timeout)}
}
function plan(delay){clearTimeout(timer);if(!document.hidden)timer=setTimeout(()=>exchange('poll'),delay)}
function stopBeacon(){
 const opt={method:'POST',headers:{'X-Step':'1'},body:new URLSearchParams({op:'stop'}),keepalive:true};
 fetch('/api',opt).catch(()=>{});
}
function clearPasswords(){apkey.value='';apkey2.value='';psk.value=''}
async function exchange(op,fields={}){
 if(uploading)return;
 if(op!=='stop'&&op!=='poll'&&(!online||pending||!data||document.hidden))return;
 if(op==='poll'&&pending)return;
 clearTimeout(timer);
 const id=++epoch;
 let params=null;
 const scheduleOp=planOps.includes(op);
 if(scheduleOp)planFeedback(op,'Übertragung läuft …');
 if(op==='start'||op==='wifi'||op==='speed'||scheduleOp){
  pending=op;noteUntil=0;render();
  params={op,k:data.k,at:data.time,...fields};
 }else if(op==='stop'){
  mine=0;startingSupervised=false;pending=op;noteUntil=0;render();params={op};
 }else if(mine&&online&&data&&data.reason===1&&!data.free){
  params={op:'keep',k:mine,at:data.time,wheel100:wheelValue()};
 }
 try{
  if(pending&&op!=='stop'&&Date.now()-received>950){
   const fresh=await request(null);
   if(id!==epoch)return;
   if(!fresh.ok||fresh.s.k!==params.k){
    pending='';sync(fresh.s,true);render();warn('Status hat sich geändert. Bitte erneut prüfen.');
    if(scheduleOp)planFeedback(op,'Status geändert. Prüfe die Eingaben und versuche es erneut.','warn');
    if(op==='wifi')message('Status hat sich geändert. WLAN-Einstellungen bitte erneut prüfen.');
    return plan(300);
   }
   params.at=fresh.s.time;
  }
  if(op==='start')startingSupervised=!fields.free;
  const {s,ok}=await request(params);
  if(id!==epoch)return;
  startingSupervised=false;
  if(op==='start'&&ok&&s.reason===1&&!s.free)mine=s.k;
  if(s.reason!==1||s.free||s.k!==mine||!ok)mine=0;
  if(scheduleOp)planReply(op,ok,s);
  if(op==='wifi'){
   if(ok){
    const changedKey=!!fields.apkey||fields.apname!==data.apname||fields.open!==data.open;
    clearPasswords();netDirty=false;switchUntil=Date.now()+2600;
    message('Einstellungen gespeichert. Verbinde dich mit „'+fields.apname+'“. '+(fields.open?(fields.public?'Die Bedienung ist offen.':'Anmeldung im Browser mit admin und Gerätepasswort.'):fields.apkey?'Nutze das neue Gerätepasswort.':'Nutze das gespeicherte Passwort.')+(changedKey?' Prüfe, ob dein WLAN-QR-Code noch passt.':''),true);
   }else message('Speichern abgelehnt. Prüfe die Eingaben, den Motorstatus und die Direktverbindung.');
  }
  pending='';sync(s,op==='speed'||op==='start'&&ok);render();
  if(!ok&&op==='start')warn('Start nicht bestätigt. Bitte Status prüfen und erneut tippen.');
  if(!ok&&op==='speed')warn('Drehzahl nicht bestätigt. Bitte Status prüfen.');
  if(!ok&&op==='stop')warn('Stopp nicht bestätigt. Nutze bei Bedarf FLASH am NodeMCU.');
 }catch(e){
  if(id!==epoch)return;
  if(mine||startingSupervised)stopBeacon();
  if(scheduleOp)planFeedback(op,'Keine Bestätigung. Nach dem Verbinden erneut prüfen.','warn');
  startingSupervised=false;online=false;pending='';mine=0;render();
  if(op==='wifi'){
   clearPasswords();netDirty=false;
   message('Keine Bestätigung. Verbinde dich erneut und prüfe die gespeicherten Einstellungen.');
  }
 }
 if(id===epoch)plan(online?(mine?380:650):1000);
}
function start(dir){
 if(!online||pending||busy(data)||!valid()||document.hidden||!moveReady(data)||data.fault||data.flash)return;
 const auto=free.checked&&restart.checked&&!anonymous(data);
 if(auto&&!window.confirm('Wiederanlauf aktivieren? Nach Stromrückkehr startet der Motor nach 10 Sekunden selbstständig. '+
  (continuous?'Der Dauerlauf wird fortgesetzt.':'Bei einer Unterbrechung dreht der Motor den gesamten Winkel von '+Number(deg.value)+'° erneut. Die verbleibende Strecke ist unbekannt.')+
  ' Nur starten, wenn die Bewegung gefahrlos möglich ist.'))return;
 const extra=auto&&continuous&&$('extraResume').checked;
 if(extra&&!window.confirm('Zusätzliche Erkennung für diesen Dauerlauf freigeben? Fehlt die RTC-Markierung bei einem externen Reset, startet der Motor nach 10 Sekunden. Das kann auch ohne Stromausfall passieren. Nur bestätigen, wenn ein unerwarteter Start gefahrlos ist.'))return;
 exchange('start',{dir,wheel100:wheelValue(),deg:continuous?0:Number(deg.value),free:Number(free.checked),restart:Number(auto),...(extra?{extraResume:1,confirmPower:'yes'}:{})});
}
function saveNetwork(){
 if(!online||pending||busy(data)||!data.setup||data.fault)return;
 const bytes=s=>new TextEncoder().encode(s).length;
 if(!apname.value.trim()||bytes(apname.value)>32||/[\x00-\x1f\x7f-\x9f]/.test(apname.value))return message('Wähle einen Namen mit 1 bis 32 Byte ohne Steuerzeichen.');
 if(apkey.value!==apkey2.value)return message('Die beiden Gerätepasswörter stimmen nicht überein.');
 if(apkey.value&&!/^[\x20-\x7e]{8,63}$/.test(apkey.value))return message('Verwende 8 bis 63 druckbare ASCII-Zeichen als Gerätepasswort.');
 if(sta.checked){
  if(!ssid.value||bytes(ssid.value)>32)return message('Gib einen WLAN-Namen mit 1 bis 32 Byte ein.');
  if((!data.sta||ssid.value!==data.ssid)&&!psk.value)return message('Gib für das neue WLAN das Passwort des Routers ein.');
  if(psk.value&&(bytes(psk.value)<8||bytes(psk.value)>63))return message('Das Routerpasswort muss 8 bis 63 Byte lang sein.');
 }
 const allow=openAP.checked&&openControls.checked;
 if(openAP.checked&&!window.confirm('Das Motor-WLAN „'+apname.value+'“ ist dann unverschlüsselt. '+(allow?'Jeder in Reichweite kann Motor und IR-Box ohne Anmeldung bedienen und den Motor starten. Wirklich freigeben?':'Die Bedienung im Browser erfordert weiterhin den Benutzer admin und das Gerätepasswort. Offenes WLAN aktivieren?')))return;
 message('Einstellungen werden gespeichert …',true);
 exchange('wifi',{apname:apname.value,open:Number(openAP.checked),public:Number(allow),sta:Number(sta.checked),ssid:sta.checked?ssid.value:'',psk:sta.checked?psk.value:'',apkey:apkey.value});
}
function suspend(){
 ++dimSerial;dimNext=null;clearTimeout(dimTimer);
 if(uploading)return;
 if(planOps.includes(pending))planFeedback(pending,'Nach dem Verbinden bitte den Status prüfen.','warn');
 clearIR();
 ++epoch;clearTimeout(timer);
 if(mine||startingSupervised)stopBeacon();
 mine=0;startingSupervised=false;pending='';online=false;editingSpeed=false;render();
}
function resume(){if(!document.hidden&&!online)plan(20)}
document.addEventListener('visibilitychange',()=>document.hidden?suspend():resume());
window.addEventListener('pagehide',suspend);
window.addEventListener('pageshow',resume);
window.addEventListener('offline',()=>{suspend();plan(600)});
window.addEventListener('online',resume);
const wheelValue=()=>Math.round(speedUnit(data)*Number(rpm.value));
function decimal(x){return Number(x).toFixed(2).replace('.',',')}
function setUnits(s){
 const unit=speedUnit(s),uln=isUln(s);
 const ceiling=s.max100||200;
 $('rpmDown').hidden=$('rpmUp').hidden=uln||ceiling<=200;
 rpm.min=25/unit;rpm.max=ceiling/unit;rpm.step=5/unit;
 $('rpmMin').textContent=decimal(rpm.min);
 $('rpmMax').textContent=decimal(rpm.max);
 document.querySelector('label[for=rpm]').textContent=$('planUnit').textContent=uln?'Motordrehzahl':'Pyramidendrehzahl';
 $('continuous').textContent=uln?'Drehzahl an der Getriebewelle. Mit Stopp beenden.':'Übersetzung '+gearText(s)+' · Mit Stopp beenden.';
 $('pr').options.length=0;
 const precise=!uln&&ceiling>1000;
 $('pr').hidden=precise;
 $('prExact').hidden=$('prHelp').hidden=!precise;
 $('prHelp').textContent='0,25 bis '+decimal(ceiling/100)+' U/min in 0,05er-Schritten';
 if(!precise)for(let n=25;n<=ceiling;n+=5)$('pr').add(new Option(decimal(n/unit)+' U/min',String(n/unit)));
}
function setReading(s=data){
 const turns=+rpm.value;
 $('num').textContent=decimal(turns);
 $('wheel').textContent=isUln(s)?'28BYJ-48 · 5 V':'Motor ≈ '+decimal(turns*ratio(s))+' U/min';
 rpm.setAttribute('aria-valuetext',decimal(turns)+' Umdrehungen pro Minute an der '+(isUln(s)?'Getriebewelle':'Pyramide'));
 rpm.parentNode.style.setProperty('--v',((turns*speedUnit(s)-25)*100/Math.max(1,(s&&s.max100||200)-25))+'%');
}
setReading();
rpm.oninput=()=>{if(!busy(data))motorDirty=true;editingSpeed=true;setReading()};
rpm.onchange=()=>{
 editingSpeed=false;
 if(data&&data.reason===1&&data.free&&online&&!pending&&wheelValue()!==data.wheel100)exchange('speed',{wheel100:wheelValue()});
};
rpm.onblur=()=>{editingSpeed=false};
for(const [id,d] of [['rpmDown',-1],['rpmUp',1]])$(id).onclick=()=>{
 if(rpm.disabled)return;
 const old=rpm.value;
 if(d<0)rpm.stepDown();else rpm.stepUp();
 if(rpm.value!==old){rpm.oninput();rpm.onchange()}
};
function editMotor(){motorDirty=true;render()}
deg.oninput=editMotor;deg.onfocus=()=>deg.select();
for(let b of presets)b.onclick=()=>{deg.value=b.dataset.angle;editMotor()};
function setMode(mode){continuous=mode;editMotor()}
$('relative').onclick=()=>setMode(false);
$('endless').onclick=()=>setMode(true);
free.onchange=()=>{if(!free.checked)restart.checked=false;editMotor()};
restart.onchange=editMotor;
$('extraResume').onchange=editMotor;
$('left').onclick=()=>start(-1);
$('right').onclick=()=>start(1);
$('stop').onclick=()=>{clearIR();exchange('stop')};
$('tabMotor').onclick=()=>switchTab('motor');
$('tabLed').onclick=()=>switchTab('led');
$('tabTime').onclick=()=>switchTab('time');
$('tabWifi').onclick=()=>switchTab('wifi');
$('tabSettings').onclick=$('goSettings').onclick=()=>switchTab('settings');
for(const el of [sta,ssid,psk,apkey,apkey2,apname,openAP,openControls])el.oninput=()=>{netDirty=true;message('')};
openAP.onchange=()=>{netDirty=true;if(!openAP.checked)openControls.checked=false;render()};
openControls.onchange=()=>{netDirty=true;render()};
sta.onchange=()=>{netDirty=true;render()};
$('saveWifi').onclick=saveNetwork;
const irNames=[
 'Heller','Dunkler','Wiedergabe / Pause','Ein / Aus',
 'Rot','Grün','Blau','Weiß',
 'Zinnober','Hellgrün','Königsblau','Rosa',
 'Orange','Mintgrün','Indigo','Altrosa',
 'Goldorange','Türkis','Violett','Eisblau',
 'Gelb','Petrol','Pink','Aqua',
 'Rot erhöhen','Grün erhöhen','Blau erhöhen','Schneller',
 'Rot verringern','Grün verringern','Blau verringern','Langsamer',
 'DIY 1','DIY 2','DIY 3','Auto','DIY 4','DIY 5','DIY 6','Blitz',
 'Jump 3','Jump 7','Fade 3','Fade 7'
];
const irTints=['#ff5556','#38c578','#3261cc','#fff6e3','#fc5034','#63df91','#3486e8','#ffadbd',
 '#ff7932','#6bd7be','#48439c','#ff848e','#ff9f35','#1bb1b6','#833ca1','#b9eff7','#ffdb51','#087c9c','#de307b','#86e6e1'];
const irLabels=['Heller','Dunkler','Pause','Ein/Aus','R','G','B','W',...Array(16).fill(''),
 'R ↑','G ↑','B ↑','QUICK','R ↓','G ↓','B ↓','SLOW','DIY 1','DIY 2','DIY 3','AUTO','DIY 4','DIY 5','DIY 6','FLASH','JUMP3','JUMP7','FADE3','FADE7'];
const irIcons=[
 '<circle cx="9" cy="12" r="4"/><path d="M9 4V2m0 20v-2m-6-8H1m16 0h-2M3 6l1.5 1.5M13.5 16.5L15 18M3 18l1.5-1.5M13.5 7.5L15 6M22 9v6m-3-3h6"/>',
 '<circle cx="9" cy="12" r="4"/><path d="M9 4V2m0 20v-2m-6-8H1m16 0h-2M3 6l1.5 1.5M13.5 16.5L15 18M3 18l1.5-1.5M13.5 7.5L15 6M19 12h6"/>',
 '<path d="M4 5L14 12 4 19Z" fill="currentColor"/><path d="M18 5V19M22 5V19"/>',
 '<path d="M12 2V11M6 5a9.1 9.1 0 1 0 12 0"/>'
];
const irKeys=irNames.map((name,i)=>{
 const b=document.createElement('button');
 b.dataset.ir=String(i);b.title=name;b.setAttribute('aria-label',name);
 if(i<4)b.innerHTML='<svg class="icon" aria-hidden="true" viewBox="0 0 26 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">'+irIcons[i]+'</svg>';
 else b.textContent=irLabels[i];
 if(i>=4&&i<24){
   b.className='tint';
   b.style.setProperty('--tint',irTints[i-4]);
   if(i===6)b.style.setProperty('--ink','#fff');
 }
 if(i>=24&&i<32&&i%4!==3)b.className='larger '+['red','green','blue'][i%4];
 b.onclick=()=>pressIR(i);$('remote').appendChild(b);return b;
});
const irCode=$('irCode'),irEdit=$('irEdit');
let editingIR=false, selected=-1, irEpoch=0, irBusy=false;
let jobs=[],sending=false;
function irInfo(text,warn=false){
 $('irMsg').textContent=text;$('irMsg').className=warn?'warn':'';
}
function irReady(){return !!(online&&data&&!data.rebootNeeded&&!pending&&data.net!==5&&Date.now()>=switchUntil)}
function irCanEdit(){return !!(irReady()&&data.setup&&!busy(data)&&!data.fault)}

const dimIDs=['inside','candles'];
let dimBusy=false,dimNext=null,dimTimer=0,dimNotice='',dimUntil=0,dimSerial=0;
function dimRead(){
 for(const id of dimIDs){
  const el=$(id);
  $(id+'Value').textContent=el.value+' %';
  el.parentNode.style.setProperty('--v',el.value+'%');
  el.setAttribute('aria-valuetext',el.value+' Prozent');
 }
}
function dimView(s){
 $('pwmLight').hidden=!hasPwm(s);
 $('irOnly').hidden=!isUln(s);
 if(!hasPwm(s))return;
 const ready=!!(s&&online&&!anonymous(s)&&!pending&&!uploading&&!s.wait&&!s.flash);
 const found=!!(s&&s.pca&&online);
 if(!dimNext&&!dimBusy&&online&&s){
  for(const id of dimIDs)$(id).value=s[id]||0;
 }
 dimRead();
 const on=!!(s&&(s.inside||s.candles));
 $('pwmStatus').className='lampTag'+(found&&on?'':' off');
 $('pwmStatus').textContent=!online?'Offline':!found?'Optional':on?'Aktiv':'Aus';
 for(const id of [...dimIDs,'pwmScene','pwmOff'])$(id).disabled=!found||!ready;
 $('pwmSave').disabled=!found||!ready||busy(s)||s.fault||dimBusy||!!dimNext||!on;
 $('pwmProbe').hidden=found||!online||anonymous(s);
 $('pwmProbe').disabled=!ready||busy(s)||dimBusy;
 $('pwmInfo').textContent=!online?'Warte auf die Verbindung zur Pyramide.':
  anonymous(s)?'Für das Pyramidenlicht ist eine geschützte Verbindung erforderlich.':
  !found?'Das optionale Lichtmodul PCA9685 wurde nicht erkannt. Der IR-Sender funktioniert unabhängig davon.':
  dimBusy||dimNext?'Licht wird eingestellt …':
  Date.now()<dimUntil?dimNotice:
  'Szene · Innenlicht '+s.sceneI+' %, Kerzen '+s.sceneC+' %. '+(busy(s)?'Zum Speichern Motor anhalten.':'Beim Neustart bleibt das Licht aus.');
}
function dimQueue(op='dim',delay=0){
 if(!online||!hasPwm(data)||anonymous(data)||document.hidden)return;
 clearTimeout(dimTimer);
 dimNext={op,inside:+$('inside').value,candles:+$('candles').value};
 dimRead();dimView(data);
 dimTimer=setTimeout(dimFlush,delay);
}
async function dimFlush(){
 if(dimBusy||!dimNext)return;
 const item=dimNext, serial=dimSerial;
 dimBusy=true;dimNext=null;
 try{
  if(!online||!hasPwm(data)||document.hidden||pending||uploading)throw Error();
  const ret=await request({...item,k:data.k,at:data.time});
  if(serial!==dimSerial)return;
  if(ret.s.k===data.k)for(const id of ['pca','inside','candles','sceneI','sceneC'])data[id]=ret.s[id];
  if(!ret.ok)throw Error();
  dimNotice=item.op==='lightSave'?'Lichtszene gespeichert.':item.op==='lightProbe'?'Modul gefunden. Beide Kanäle sind aus.':'';
  dimUntil=dimNotice?Date.now()+2800:0;
 }catch(e){
  dimNotice='Änderung nicht bestätigt. Bitte Werte prüfen und erneut versuchen.';dimUntil=Date.now()+4200;
 }finally{
  dimBusy=false;
  if(led)dimView(data);
  if(dimNext)dimTimer=setTimeout(dimFlush,90);
 }
}
for(const id of dimIDs){
 $(id).oninput=()=>dimQueue('dim',125);
 $(id).onchange=()=>dimQueue('dim');
}
$('pwmOff').onclick=()=>{$('inside').value=0;$('candles').value=0;dimQueue()};
$('pwmScene').onclick=()=>{$('inside').value=data.sceneI;$('candles').value=data.sceneC;dimQueue()};
$('pwmSave').onclick=()=>dimQueue('lightSave');
$('pwmProbe').onclick=()=>dimQueue('lightProbe');

function lightView(s){
 dimView(s);
 const ready=irReady(), editor=irCanEdit();
 if(editingIR&&!editor)clearIR();
 irEdit.disabled=!editor||sending||irBusy;
 irEdit.textContent=editingIR?'Fertig':'Codes';irEdit.setAttribute('aria-pressed',String(editingIR));
 $('irBox').hidden=!editingIR||selected<0;
 for(const b of irKeys){
  b.disabled=!ready||(editingIR&&(irBusy));
  if(editingIR)b.setAttribute('aria-pressed',String(+b.dataset.ir===selected));
  else b.removeAttribute('aria-pressed');
 }
 for(const el of [irCode,$('irSave'),$('irReset')])el.disabled=!editor||irBusy;
 $('irCancel').disabled=!editingIR||irBusy;
 $('irLock').hidden=!online||editor;
 if(online&&!editor)$('irLock').textContent=busy(s)?'Du kannst Lichtbefehle senden. Zum Bearbeiten der Codes zuerst den Motor stoppen.':!s.setup?setupHelp(s):'';
}
async function irFetch(id,op='',code=''){
 const ctl=new AbortController(),timeout=setTimeout(()=>ctl.abort(),1600);
 try{
  const args=op?{method:'POST',headers:{'X-Step':'1'},body:new URLSearchParams({op,id,...(code?{code}:{})})}:{};
  const res=await fetch(op?'/ir':'/ir?id='+id,{...args,cache:'no-store',signal:ctl.signal});
  const result=await res.json();
  if(!res.ok||!result.ok)throw Error('rejected');
  return result;
 }finally{clearTimeout(timeout)}
}
function clearIR(){
 ++irEpoch;jobs.length=0;sending=false;irBusy=false;
 editingIR=false;selected=-1;irCode.value='';
 irInfo('IR-Sender an D8 erforderlich.');
}
function pressIR(i){
 if(!irReady())return;
 if(editingIR){
  if(!irCanEdit()||irBusy)return;
  selected=i;irCode.value='';$('irTitle').textContent='Taste '+(i+1)+' · '+irNames[i];
  $('irDetail').textContent='Lade den Tastencode …';
  irInfo(irNames[i]+' ausgewählt.');editIR('read');
  $('irBox').scrollIntoView({block:'center'});return;
 }
 if(jobs.length>=3){irInfo('Bitte kurz warten.',true);return}
 jobs.push(i);
 if(!sending)drainIR();
}
async function drainIR(){
 const ticket=irEpoch;
 sending=true;lightView(data);
 while(jobs.length&&irReady()&&led&&!document.hidden&&ticket===irEpoch){
  const i=jobs.shift();
  try{
   const before=Date.now();
   await irFetch(i,'send');
   if(ticket!==irEpoch)return;
   irInfo('Gesendet · '+irNames[i]);
   await new Promise(resolve=>setTimeout(resolve,Math.max(20,155-(Date.now()-before))));
  }catch(e){
   if(ticket!==irEpoch)return;
   irInfo('IR-Befehl nicht bestätigt. Bitte erneut tippen.',true);break;
  }
 }
 if(ticket===irEpoch){sending=false;jobs.length=0;if(led)lightView(data)}
}
function describeIR(r){
 $('irDetail').textContent=(r.custom?'Eigener Code':'Standardcode')+' · '+(r.code==='00000000'?'nicht belegt':r.code);
}
async function editIR(op){
 if(!irCanEdit()||selected<0||irBusy)return;
 const i=selected;
 let value=irCode.value.trim().toUpperCase();
 if(op==='save'){
  if(!/^[A-F0-9]{8}$/.test(value)||((parseInt(value.slice(4,6),16)^parseInt(value.slice(6),16))!==255)){
   irInfo('Ungültiger NEC-Code. Prüfe die acht Hex-Zeichen und die letzten beiden Bytes.',true);return;
  }
 }
 if(op==='reset')value='00000000';
 
 const ticket=++irEpoch;
 irBusy=true;
 lightView(data);
 try{
  const r=await irFetch(i,op==='read'?'':op==='reset'?'save':op,op==='save'||op==='reset'?value:'');
  if(ticket!==irEpoch)return;
  describeIR(r);
  irCode.value=r.code==='00000000'?'':r.code;
  irInfo(op==='save'?'Tastencode gespeichert.':op==='reset'?'Standardcode wiederhergestellt.':'Gib den NEC-Code der Taste ein.');
 }catch(e){
  if(ticket!==irEpoch)return;
  irInfo('Aktion nicht bestätigt. Prüfe die Verbindung und den Motorstatus.',true);
 }finally{
  if(ticket===irEpoch){irBusy=false;lightView(data)}
 }
}
irEdit.onclick=()=>{
 if(editingIR)clearIR();
 else if(irCanEdit()){editingIR=true;irInfo('Wähle die Taste, die du ändern möchtest.')}
 lightView(data);
};
$('irSave').onclick=()=>editIR('save');
$('irReset').onclick=()=>editIR('reset');
$('irCancel').onclick=()=>{
 selected=-1;irInfo('Wähle eine Taste.');lightView(data)
};
const days=['Mo','Di','Mi','Do','Fr','Sa','So'], planOps=['program','clock','lamp','hardware'];
let planDirty=false, loadedPlan='', uploading=false;
const localClock=new Intl.DateTimeFormat('de-DE',{timeZone:'Europe/Berlin',weekday:'short',day:'2-digit',month:'2-digit',hour:'2-digit',minute:'2-digit',second:'2-digit'});
const timeText=n=>String(Math.floor(n/60)).padStart(2,'0')+':'+String(n%60).padStart(2,'0');
for(const id of ['md','ld'])days.forEach((name,i)=>{
 const b=document.createElement('button');
 b.textContent=name;b.dataset.day=i;b.setAttribute('aria-pressed','true');
 b.onclick=()=>{b.setAttribute('aria-pressed',String(b.getAttribute('aria-pressed')!=='true'));editProgram()};
 $(id).append(b);
});

for(let n=4;n<24;n++)$('pc').add(new Option(irNames[n],n));
function loadPlanSpeed(s){
 $('pr').value=String(s.plan100/speedUnit(s));
 $('prExact').value=decimal(s.plan100/speedUnit(s));
}
function loadProgram(s){
 const key=[s.me,s.ms,s.mt,s.md,s.le,s.ls,s.lt,s.ld,s.plan100,s.pd,s.pc].join('/');
 if(planDirty||loadedPlan===key||s.me==null)return;
 for(const p of ['m','l']){
  $(p+'e').checked=!!s[p+'e'];
  for(const t of ['s','t'])$(p+t).value=timeText(s[p+t]);
  for(const b of $(p+'d').children)b.setAttribute('aria-pressed',String(!!(s[p+'d']&(1<<b.dataset.day))));
 }
 loadPlanSpeed(s);
 for(const id of ['pd','pc'])$(id).value=s[id];
 loadedPlan=key;
}
function reply(id,text,style=''){
 $(id).textContent=text;$(id).className=style;
}
function planReady(s){
 return online&&s&&!s.rebootNeeded&&!pending&&(s.setup||!s.direct)&&!busy(s)&&!s.fault&&!s.flash&&s.net!==5&&Date.now()>=switchUntil;
}
const driverChoices=Array.from(document.querySelectorAll('input[name=driver]'));
const statusOn=$('ledOn'),statusPct=$('ledPct');
const gearInputs=['gearMode','ratioInput','motorDia','wheelDia','motorLimit'].map($);

function loadGear(s){
 const g={...gearDefaults,...s};
 $('gearMode').value=g.gearMode;
 $('motorLimit').value=g.motorLimit;
 $('ratioInput').value=String(g.ratio1000/1000).replace('.',',');
 $('motorDia').value=String(g.motor10/10).replace('.',',');
 $('wheelDia').value=String(g.wheel10/10).replace('.',',');
}
function readGear(s,ready,tmc){
 const g={...gearDefaults};
 if(s)for(const k of gearKeys)g[k]=s[k]??gearDefaults[k];
 $('gearBox').hidden=!tmc;
 for(const el of gearInputs){el.disabled=!ready||!tmc;el.removeAttribute('aria-invalid')}
 if(!tmc)return {fields:{},changed:false,error:''};
 g.gearMode=+$('gearMode').value;g.motorLimit=+$('motorLimit').value;
 const direct=g.gearMode===1,discs=g.gearMode===2;
 $('ratioField').hidden=!direct;$('discFields').hidden=!discs;
 $('gearHelp').textContent=direct?'Bei 4 : 1 gib 4 ein. Zulässig sind 0,25 bis 30 mit bis zu drei Nachkommastellen.':
 discs?'Wirksame Durchmesser beider Scheiben eingeben. Bei Zahnriemen kannst du stattdessen die Zähnezahlen ins Verhältnis setzen.':
 'Außen-Ø 31,3 und 120 mm. Berechnet mit den bisherigen Wirkdurchmessern von 29,6 und 118,3 mm.';
 let error='';
 function input(id,digits,min,max){
  const el=$(id),v=el.value.trim().replace(',','.');
  if(!/^\d+(?:\.\d+)?$/.test(v)||(v.split('.')[1]||'').length>digits||+v<min||+v>max){
   el.setAttribute('aria-invalid','true');
   error=digits===3?'Verhältnis von 0,25 bis 30 eingeben, z. B. 4 oder 3,85.':'Jeweils 1 bis 1.000 mm mit höchstens einer Nachkommastelle eingeben.';
   return 0;
  }
  return Math.round(+v*10**digits);
 }
 if(direct)g.ratio1000=input('ratioInput',3,0.25,30);
 if(discs){g.motor10=input('motorDia',1,1,1000);g.wheel10=input('wheelDia',1,1,1000)}
 if(!error&&(ratio(g)<.25||ratio(g)>30))error='Das Verhältnis muss zwischen 0,25 : 1 und 30 : 1 liegen.';
 if(!/^\d{1,3}$/.test($('motorLimit').value.trim())||g.motorLimit<1||g.motorLimit>120){
  $('motorLimit').setAttribute('aria-invalid','true');
  error='Max. Motordrehzahl als ganze Zahl von 1 bis 120 eingeben.';
 }
 if(!error&&gearMax(g)<25)error='Für 0,25 U/min an der Pyramide braucht der Motor hier mindestens '+Math.ceil(ratio(g)/4)+' U/min.';
 const changed=!!s&&gearKey(g)!==gearKey(s);
 $('gearResult').parentNode.parentNode.classList.toggle('invalid',!!error);
 $('gearResult').textContent=error?'Eingabe prüfen':gearText(g);
 $('gearOutput').textContent=error||'Pyramide bis '+decimal(gearMax(g)/100)+' U/min';
 const cap=gearMax(g);
 $('gearWarning').hidden=!changed||!!error;
 $('gearWarning').textContent=(s&&g.motorLimit>s.motorLimit?'Die Motorgrenze steigt auf '+g.motorLimit+' U/min. Die Steuerung erkennt keine mechanische Überlastung. ':'')+'Beim Speichern werden Wiederanlauf und Motorzeitplan ausgeschaltet.'+
  (s&&(s.wheel100>cap||s.plan100>cap)?' Höhere Sollwerte sinken auf '+decimal(cap/100)+' U/min.':'');
 return {fields:g,changed,error};
}
let hardwareKey='';
function loadHardware(s){
 const key=[s.configured,s.driver,s.ledOn,s.ledPct,s.rebootNeeded,gearKey(s)].join('/');
 if(hardwareKey===key)return;
 if(hardwareKey){
  reply('hwMsg','');
  if(!s.configured||data&&(s.driver!==data.driver||gearKey(s)!==gearKey(data))){restart.checked=false;$('me').checked=!!s.me}
 }
 hardwareKey=key;loadGear(s);
 for(const el of driverChoices)el.checked=!!s.configured&&+el.value===s.driver;
 statusOn.checked=!!s.ledOn;
 statusPct.value=s.ledPct;
}
function hardwareFields(){
 const selectedDriver=driverChoices.find(el=>el.checked);
 return {driver:selectedDriver?+selectedDriver.value:-1,ledOn:Number(statusOn.checked),ledPct:+statusPct.value};
}
function bootView(s){
 const known=online&&s&&Number.isInteger(s.bootReason);
 const reason=['Kaltstart','Hardware-Watchdog','Ausnahmefehler','Software-Watchdog','Software-Neustart','Aufwachen aus Tiefschlaf','Externer Reset'];
 const result=['Kein Wiederanlauf angefordert','Countdown läuft','Motor angesteuert','Gesperrt, kein Kaltstart','Mit Stopp abgebrochen','Mit FLASH abgebrochen','FLASH-Signal instabil','Speicherfehler','Start gesperrt'];
 $('bootReason').textContent=known?(reason[s.bootReason]||'Unbekannt ('+s.bootReason+')'):'–';
 $('bootArmed').textContent=known?(s.resumeResult===7?'Unbekannt':s.bootArmed?'Vorhanden':'Keiner'):'–';
 $('resumeResult').textContent=known?(result[s.resumeResult]||'Unbekannt'):'–';
 $('bootHint').textContent=!known?(!online?'Keine Verbindung zum Gerät.':'Die Vorschau zeigt keine echten Startdaten.'):
  s.resumeResult===7?'Der Speicher konnte nicht zuverlässig gelesen werden.':
  s.evidence===4?'RTC-Prüfung fehlgeschlagen. Kein automatischer Start.':
  s.evidence===3?'RTC-Markierung unvollständig. Start gesperrt.':
  s.evidence===1?'RTC-Markierung erhalten. Externer Reset bleibt gesperrt.':
  s.evidence===2?'RTC-Markierung verloren. Stromausfall vermutet. Die Drehung wird nicht gemessen.':
  s.resumeResult===3?'Bei externer Reset-Meldung nach Stromausfall ist die zusätzliche Erkennung im Dauerlauf verfügbar.':
  s.resumeResult===6?'Prüfe die FLASH-Taste und die Leitung an D3.':
  s.resumeResult===5?'Die FLASH-Taste wurde beim Start als gedrückt erkannt.':
  s.resumeResult===1?'Du kannst den Wiederanlauf mit Stopp abbrechen.':
  s.resumeResult===2?'Die Steuerung hat den Motor gestartet. Die Drehung wird nicht gemessen.'+(s.bootLow?' Ein kurzes Signal an FLASH wurde ignoriert.':''):
  'Der Startauftrag zeigt den gespeicherten Stand beim Einschalten.';
}
function hardwareView(s){
 bootView(s);
 const ready=planReady(s),f=hardwareFields(),on=!!f.ledOn;
 $('hwFirst').hidden=!online||!s||!!s.configured;
 $('hwLock').textContent=!online?'Keine Verbindung zur Pyramide.':busy(s)?'Stoppe den Motor, um die Einstellungen zu ändern.':
  s.flash?'Lass FLASH los.':s.fault?'Speicherfehler. Einstellungen gesperrt.':
  s.direct&&!s.setup?'Ändern nur im geschützten Motor-WLAN oder nach Anmeldung im Heimnetz. '+setupHelp(s):'';
 for(const el of [...driverChoices,statusOn])el.disabled=!ready;
 statusPct.disabled=!ready||!on;
 const uln=f.driver===2;
 $('tmcHint').hidden=$('tmcPins').hidden=uln||f.driver<0;
 $('ulnHint').hidden=$('ulnPins').hidden=$('ulnWiring').hidden=!uln;
 $('pcaHint').hidden=uln||f.driver<0;
 $('driverHelp').hidden=f.driver<0;
 if($('driverHelp').dataset.profile!==String(f.driver)){
  $('driverHelp').dataset.profile=f.driver;
  $('motorPairs').textContent=f.driver===1?'A1/A2 und B1/B2':'M1A/M1B und M2A/M2B';
  $('driverPin').textContent=f.driver===1?'UART_RX / UART_TX':'SPREAD';
  $('driverWire').textContent=f.driver===1?'Beide frei lassen':'An GND';
 }
 $('hwChanging').hidden=!s||!s.configured||f.driver===s.driver||f.driver<0;
 $('hwOff').hidden=on;
 $('ledSpot').classList.toggle('off',!on);
 $('ledSpot').style.opacity=on?Math.sqrt(f.ledPct/100):1;
 $('ledPctValue').textContent=f.ledPct+' %';
 statusPct.parentNode.style.setProperty('--v',(f.ledPct-1)*100/99+'%');
 statusPct.setAttribute('aria-valuetext',f.ledPct+' Prozent');
 const gear=readGear(s,ready,f.driver>=0&&!uln);
 $('saveHardware').disabled=!ready||f.driver<0||!!gear.error||!!(!gear.changed&&s&&s.configured&&f.driver===s.driver&&f.ledOn===s.ledOn&&f.ledPct===s.ledPct);
 $('saveHardware').textContent=s&&!s.configured?'Profil bestätigen und speichern':'Einstellungen speichern';
}
for(const el of [...driverChoices,statusOn,statusPct,...gearInputs])el.oninput=el.onchange=()=>{
 hardwareView(data);
 reply('hwMsg',!$('saveHardware').disabled?'Änderungen noch nicht gespeichert.':'');
};
$('saveHardware').onclick=()=>{
 if(!planReady(data)||$('saveHardware').disabled)return;
 const f=hardwareFields();
 if((!data.configured||isUln(data)!==isUln(f))&&!window.confirm(!data.configured&&isUln(f)?'Ist ein ULN2003 ohne PCA9685 angeschlossen? Motorstecker und externe Netzteile müssen getrennt sein. Nur USB verwenden. Profil speichern?':'Sind alle Module abgeklemmt und ist nur der NodeMCU über USB angeschlossen? Vor dem Umstecken auch USB abziehen. Profil speichern?'))return;
 const g=readGear(data,true,f.driver!==2);
 if(g.error)return;
 if(g.changed&&data.configured&&data.driver===f.driver&&(data.me||data.restart||g.fields.motorLimit>data.motorLimit||data.wheel100>gearMax(g.fields)||data.plan100>gearMax(g.fields))&&!window.confirm($('gearWarning').textContent+' Einstellungen speichern?'))return;
 exchange('hardware',{...f,...g.fields});
};
function summary(s,p){
 if(!s[p+'e'])return 'Zeitplan aus';
 const start=s[p+'s'],end=s[p+'t'],mask=s[p+'d'];
 return (mask===127?'Täglich':days.filter((_,i)=>mask&(1<<i)).join(' '))+' · '+timeText(start)+' bis '+timeText(end)+(start>end?' am Folgetag':'');
}
function timeView(s){
 const ready=planReady(s);
 const motor=$('me').checked,light=$('le').checked;
 $('motorTimes').hidden=!motor;$('lightTimes').hidden=!light;
 $('lampCheck').hidden=!(light||s&&s.le);
 for(const el of document.querySelectorAll('#schedule input,#schedule select,#schedule button'))el.disabled=!ready;
 $('timeLock').textContent=!online?'Keine Verbindung zur Pyramide.':busy(s)?(s.autoRun?'Der Motor läuft nach Zeitplan.':'Der Motor ist aktiv.')+' Stoppe ihn vor dem Bearbeiten.':
  s.flash?'Lass FLASH los.':s.fault?'Speicherfehler. Einstellungen gesperrt.':
  s.direct&&!s.setup?'Ändern nur im geschützten Motor-WLAN oder nach Anmeldung im Heimnetz. '+setupHelp(s):'';
 $('clockValue').textContent=!online?'Keine Verbindung':s.utc?localClock.format(new Date(s.utc*1000)):'Uhrzeit fehlt';
 $('clockSource').textContent=!online?'':s.clock===2?'Automatisch über das Internet (NTP).':s.clock===1?'Vom Handy übernommen. Sommer- und Winterzeit gelten automatisch.':'Mit Internetzugang wird die Uhr automatisch gestellt. Ohne Internet nach jedem Neustart die Handyzeit übernehmen.';
 if(!online)return;
 $('motorSummary').textContent=(planDirty?'Gespeichert · ':'')+summary(s,'m');
 $('lightSummary').textContent=(planDirty?'Gespeichert · ':'')+summary(s,'l');
 $('lampState').textContent=s.light<0?'Lichtzustand unbekannt':s.light?'Licht vermutlich an':'Licht vermutlich aus';
 $('lampOn').setAttribute('aria-pressed',String(s.light===1));
 $('lampOff').setAttribute('aria-pressed',String(s.light===0));
 const needs=[];
 if(motor&&!s.configured)needs.push('Bestätige zuerst das Treiberprofil in den Einstellungen.');
 if((motor||light)&&!s.utc)needs.push('Ohne Uhrzeit ruht die Zeitsteuerung.');
 if(light&&s.light<0)needs.push('Für das Licht zuerst den Zustand bestätigen.');
 $('timeCaution').textContent=needs.join(' ');
}
function editProgram(){
 planDirty=true;reply('planMsg','Änderungen noch nicht gespeichert.');timeView(data);
}
for(const el of document.querySelectorAll('#scheduleForm input,#scheduleForm select'))el.oninput=el.onchange=editProgram;
function planFeedback(op,msg,style){
 reply(op==='hardware'?'hwMsg':op==='program'?'planMsg':op==='clock'?'clockMsg':'lampMsg',msg,style);
}
function planReply(op,ok,s){
 if(!ok)return planFeedback(op,'Nicht übernommen. Bitte Verbindung und Motorstatus prüfen.','warn');
 if(op==='hardware'){loadHardware(s);if(s.rebootNeeded)window.scrollTo(0,0);return planFeedback(op,'Einstellungen gespeichert.','ok')}
 if(op==='program'){planDirty=false;loadedPlan=''}
 planFeedback(op,op==='clock'?'Gerätezeit aktualisiert.':op==='lamp'?'Lichtzustand übernommen.':s.me||s.le?'Zeitplan gespeichert.':'Beide Zeitpläne sind ausgeschaltet.','ok');
}
$('setClock').onclick=()=>{if(planReady(data))exchange('clock',{utc:Math.floor(Date.now()/1000)})};
$('lampOn').onclick=()=>{if(planReady(data))exchange('lamp',{light:1})};
$('lampOff').onclick=()=>{if(planReady(data))exchange('lamp',{light:0})};
$('saveProgram').onclick=()=>{
 if(!planReady(data))return;
 const field=$('prExact'), raw=field.value.trim().replace(',','.');
 let plan100=Math.round(speedUnit(data)*Number($('pr').value));
 if(!field.hidden){
  plan100=Math.round(Number(raw)*100);
  if(!/^\d+(?:\.\d{1,2})?$/.test(raw)||plan100<25||plan100>data.max100||plan100%5){
   if($('me').checked){field.focus();return reply('planMsg',$('prHelp').textContent+' eingeben.','warn')}
   plan100=data.plan100;
  }
 }
 const f={plan100,pd:+$('pd').value,pc:+$('pc').value};
 for(const p of ['m','l']){
  f[p+'e']=Number($(p+'e').checked);
  const title=p==='m'?'den Motor':'das Licht';
  for(const t of ['s','t']){
   const v=$(p+t).value;
   f[p+t]=/^([01]\d|2[0-3]):[0-5]\d$/.test(v)?+v.slice(0,2)*60+(+v.slice(3)):-1;
  }
  let mask=0;
  for(const b of $(p+'d').children)if(b.getAttribute('aria-pressed')==='true')mask|=1<<b.dataset.day;
  const badTime=f[p+'s']<0||f[p+'t']<0||f[p+'s']===f[p+'t'];
  if(f[p+'e']&&badTime)return reply('planMsg','Wähle für '+title+' zwei unterschiedliche Uhrzeiten.','warn');
  if(f[p+'e']&&!mask)return reply('planMsg','Wähle für '+title+' mindestens einen Starttag.','warn');
  if(badTime){f[p+'s']=data[p+'s'];f[p+'t']=data[p+'t']}
  f[p+'d']=mask||data[p+'d'];
 }
 if(f.me&&!data.configured)return reply('planMsg','Bestätige zuerst das Treiberprofil in den Einstellungen.','warn');
 if(f.me&&!window.confirm('Motor automatisch starten? '+summary(f,'m')+' · '+decimal(f.plan100/speedUnit(data))+' U/min an der '+(isUln(data)?'Getriebewelle':'Pyramide')+' · '+(f.pd===1?'Rechts':'Links')+'. Der Motor startet auch ohne Handy. Prüfe, dass die Pyramide frei drehen kann.'))return;
 exchange('program',f);
};
/* @noble/hashes 1.8.0, SHA-256, https://github.com/paulmillr/noble-hashes
 * Browser-Bundle mit esbuild 0.25.0 aus folgender ES-Modul-Datei hash.js
 * import {sha256} from "@noble/hashes/sha2"; export function digest(bytes){return sha256(bytes)}
 * esbuild hash.js --bundle --platform=browser --target=es2019 --minify --format=iife --global-name=cmSha --legal-comments=none
The MIT License (MIT)

Copyright (c) 2022 Paul Miller (https://paulmillr.com)

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the “Software”), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED “AS IS”, WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
*/
var cmSha=(()=>{var B=Object.defineProperty;var G=Object.getOwnPropertyDescriptor;var V=Object.getOwnPropertyNames;var T=Object.prototype.hasOwnProperty;var k=(e,t)=>{for(var s in t)B(e,s,{get:t[s],enumerable:!0})},O=(e,t,s,n)=>{if(t&&typeof t=="object"||typeof t=="function")for(let r of V(t))!T.call(e,r)&&r!==s&&B(e,r,{get:()=>t[r],enumerable:!(n=G(t,r))||n.enumerable});return e};var W=e=>O(B({},"__esModule",{value:!0}),e);var J={};k(J,{digest:()=>R});function M(e){return e instanceof Uint8Array||ArrayBuffer.isView(e)&&e.constructor.name==="Uint8Array"}function A(e,...t){if(!M(e))throw new Error("Uint8Array expected");if(t.length>0&&!t.includes(e.length))throw new Error("Uint8Array expected of length "+t+", got length="+e.length)}function L(e,t=!0){if(e.destroyed)throw new Error("Hash instance has been destroyed");if(t&&e.finished)throw new Error("Hash#digest() has already been called")}function C(e,t){A(e);let s=t.outputLen;if(e.length<s)throw new Error("digestInto() expects output buffer of length at least "+s)}function g(...e){for(let t=0;t<e.length;t++)e[t].fill(0)}function w(e){return new DataView(e.buffer,e.byteOffset,e.byteLength)}function a(e,t){return e<<32-t|e>>>t}function j(e){if(typeof e!="string")throw new Error("string expected");return new Uint8Array(new TextEncoder().encode(e))}function E(e){return typeof e=="string"&&(e=j(e)),A(e),e}var y=class{};function _(e){let t=n=>e().update(E(n)).digest(),s=e();return t.outputLen=s.outputLen,t.blockLen=s.blockLen,t.create=()=>e(),t}function K(e,t,s,n){if(typeof e.setBigUint64=="function")return e.setBigUint64(t,s,n);let r=BigInt(32),f=BigInt(4294967295),o=Number(s>>r&f),i=Number(s&f),h=n?4:0,x=n?0:4;e.setUint32(t+h,o,n),e.setUint32(t+x,i,n)}function D(e,t,s){return e&t^~e&s}function F(e,t,s){return e&t^e&s^t&s}var H=class extends y{constructor(t,s,n,r){super(),this.finished=!1,this.length=0,this.pos=0,this.destroyed=!1,this.blockLen=t,this.outputLen=s,this.padOffset=n,this.isLE=r,this.buffer=new Uint8Array(t),this.view=w(this.buffer)}update(t){L(this),t=E(t),A(t);let{view:s,buffer:n,blockLen:r}=this,f=t.length;for(let o=0;o<f;){let i=Math.min(r-this.pos,f-o);if(i===r){let h=w(t);for(;r<=f-o;o+=r)this.process(h,o);continue}n.set(t.subarray(o,o+i),this.pos),this.pos+=i,o+=i,this.pos===r&&(this.process(s,0),this.pos=0)}return this.length+=t.length,this.roundClean(),this}digestInto(t){L(this),C(t,this),this.finished=!0;let{buffer:s,view:n,blockLen:r,isLE:f}=this,{pos:o}=this;s[o++]=128,g(this.buffer.subarray(o)),this.padOffset>r-o&&(this.process(n,0),o=0);for(let c=o;c<r;c++)s[c]=0;K(n,r-8,BigInt(this.length*8),f),this.process(n,0);let i=w(t),h=this.outputLen;if(h%4)throw new Error("_sha2: outputLen should be aligned to 32bit");let x=h/4,u=this.get();if(x>u.length)throw new Error("_sha2: outputLen bigger than state");for(let c=0;c<x;c++)i.setUint32(4*c,u[c],f)}digest(){let{buffer:t,outputLen:s}=this;this.digestInto(t);let n=t.slice(0,s);return this.destroy(),n}_cloneInto(t){t||(t=new this.constructor),t.set(...this.get());let{blockLen:s,buffer:n,length:r,finished:f,destroyed:o,pos:i}=this;return t.destroyed=o,t.finished=f,t.length=r,t.pos=i,r%s&&t.buffer.set(n),t}clone(){return this._cloneInto()}},d=Uint32Array.from([1779033703,3144134277,1013904242,2773480762,1359893119,2600822924,528734635,1541459225]);var N=Uint32Array.from([1116352408,1899447441,3049323471,3921009573,961987163,1508970993,2453635748,2870763221,3624381080,310598401,607225278,1426881987,1925078388,2162078206,2614888103,3248222580,3835390401,4022224774,264347078,604807628,770255983,1249150122,1555081692,1996064986,2554220882,2821834349,2952996808,3210313671,3336571891,3584528711,113926993,338241895,666307205,773529912,1294757372,1396182291,1695183700,1986661051,2177026350,2456956037,2730485921,2820302411,3259730800,3345764771,3516065817,3600352804,4094571909,275423344,430227734,506948616,659060556,883997877,958139571,1322822218,1537002063,1747873779,1955562222,2024104815,2227730452,2361852424,2428436474,2756734187,3204031479,3329325298]),b=new Uint32Array(64),U=class extends H{constructor(t=32){super(64,t,8,!1),this.A=d[0]|0,this.B=d[1]|0,this.C=d[2]|0,this.D=d[3]|0,this.E=d[4]|0,this.F=d[5]|0,this.G=d[6]|0,this.H=d[7]|0}get(){let{A:t,B:s,C:n,D:r,E:f,F:o,G:i,H:h}=this;return[t,s,n,r,f,o,i,h]}set(t,s,n,r,f,o,i,h){this.A=t|0,this.B=s|0,this.C=n|0,this.D=r|0,this.E=f|0,this.F=o|0,this.G=i|0,this.H=h|0}process(t,s){for(let c=0;c<16;c++,s+=4)b[c]=t.getUint32(s,!1);for(let c=16;c<64;c++){let p=b[c-15],l=b[c-2],S=a(p,7)^a(p,18)^p>>>3,m=a(l,17)^a(l,19)^l>>>10;b[c]=m+b[c-7]+S+b[c-16]|0}let{A:n,B:r,C:f,D:o,E:i,F:h,G:x,H:u}=this;for(let c=0;c<64;c++){let p=a(i,6)^a(i,11)^a(i,25),l=u+p+D(i,h,x)+N[c]+b[c]|0,m=(a(n,2)^a(n,13)^a(n,22))+F(n,r,f)|0;u=x,x=h,h=i,i=o+l|0,o=f,f=r,r=n,n=l+m|0}n=n+this.A|0,r=r+this.B|0,f=f+this.C|0,o=o+this.D|0,i=i+this.E|0,h=h+this.F|0,x=x+this.G|0,u=u+this.H|0,this.set(n,r,f,o,i,h,x,u)}roundClean(){g(b)}destroy(){this.set(0,0,0,0,0,0,0,0),g(this.buffer)}};var I=_(()=>new U);function R(e){return I(e)}return W(J);})();
// Nur der Browser fragt GitHub ab. Die Prüfung umfasst die gesamte Datei
// aus dem Manifest und anschließend den eingebetteten CMU-Nutzinhalt.
const updateBase='https://raw.githubusercontent.com/ceromihalik-dev/CM-StepControl/main/';
const maxCMU=1024*1024+48;
const hex=b=>Array.from(b,v=>v.toString(16).padStart(2,'0')).join('');
const updateVersion=v=>typeof v==='string'&&/^(?:0|[1-9]\d{0,7})(?:\.(?:0|[1-9]\d{0,7})){2}$/.test(v);
function compareVersions(a,b){
 const left=a.split('.').map(Number),right=b.split('.').map(Number);
 for(let i=0;i<3;i++)if(left[i]!==right[i])return left[i]-right[i];
 return 0;
}
class UpdateError extends Error{}
function releaseData(bytes){
 let m;
 try{m=JSON.parse(new TextDecoder('utf-8',{fatal:true}).decode(bytes))}
 catch(_){throw new UpdateError('Die Versionsdatei ist nicht lesbar.')}
 const valid=(item,suffix,lo,hi)=>item&&item.file==='CM-StepControl-'+m.version+suffix&&
  Number.isSafeInteger(item.size)&&item.size>=lo&&item.size<=hi&&
  typeof item.sha256==='string'&&/^[a-f0-9]{64}$/.test(item.sha256);
 if(!m||m.schema!==1||m.target!=='CM-StepControl-ESP8266-4M-D7'||!updateVersion(m.version)||
    typeof m.notes!=='string'||Array.from(m.notes).length>500||
    !valid(m.cmu,'.cmu',8240,maxCMU)||!valid(m.setup,'-Setup.exe',1024*1024,32*1024*1024))
  throw new UpdateError('Ungültige Versionsdatei oder anderes Gerätemodell. Kein Update übernommen.');
 return m;
}
async function githubBytes(path,limit,ms){
 const ctrl=new AbortController(),timeout=setTimeout(()=>ctrl.abort(),ms);
 try{
  const url=updateBase+path;
  const r=await fetch(url,{mode:'cors',credentials:'omit',cache:'no-store',redirect:'error',
   referrerPolicy:'no-referrer',signal:ctrl.signal});
  if(r.redirected||r.url!==url||r.status!==200||!r.body)throw new UpdateError(r.status===404?
   'Die angeforderte Datei ist auf GitHub noch nicht verfügbar.':'GitHub konnte die Datei nicht liefern. Bitte später erneut versuchen.');
  const reader=r.body.getReader(),out=new Uint8Array(limit);
  let length=0;
  while(true){
   const {value,done}=await reader.read();
   if(done)break;
   if(length+value.length>limit){ctrl.abort();throw new UpdateError('Datei größer als erwartet. Download abgebrochen.')}
   out.set(value,length);length+=value.length;
  }
  return out.subarray(0,length);
 }catch(e){
  if(e instanceof UpdateError)throw e;
  throw new UpdateError(ctrl.signal.aborted?'Zeitüberschreitung beim Abruf. Bitte erneut versuchen.':
   'GitHub ist nicht erreichbar. Prüfe den Internetzugang oder lade die CMU-Datei im Heimnetz herunter.');
 }finally{clearTimeout(timeout)}
}
function verifiedCMU(file,m){
 if(file.length!==m.cmu.size)throw new UpdateError('Unvollständige CMU-Datei. Bitte erneut laden.');
 if(hex(cmSha.digest(file))!==m.cmu.sha256)throw new UpdateError('SHA-256 stimmt nicht mit GitHub überein. Datei verworfen.');
 const view=new DataView(file.buffer,file.byteOffset,file.byteLength);
 const n=view.getUint32(8,true),marker=view.getUint32(12,true),bin=file.subarray(48);
 const matches=(a,start,text)=>Array.from(text).every((ch,i)=>a[start+i]===ch.charCodeAt(0));
 if(!matches(file,0,'CM4OTA1\0')||n!==bin.length||n%16||marker<0x1018||
    !matches(bin,marker,'CM-StepControl:NodeMCU:4M:OTA1:TMC2209\0D7-PROFILES')||
    !matches(bin,0,'\xe9\x02\x02\x40')||!matches(bin,4096,'\xe9\x05\x02\x40')||
    view.getUint32(48+0x1010,true)!==n||hex(cmSha.digest(bin))!==hex(file.subarray(16,48)))
  throw new UpdateError('Die CMU-Datei passt nicht zu dieser Steuerung oder ist beschädigt.');
 const identifier='CM StepControl '+m.version+' ';
 let found=false;
 for(let pos=bin.indexOf(67,0x1018);pos>=0;pos=bin.indexOf(67,pos+1)){
  if(matches(bin,pos,identifier)){found=true;break}
 }
 if(!found)throw new UpdateError('Die Firmware-Version stimmt nicht mit der Versionsdatei überein.');
 return new File([file],m.cmu.file,{type:'application/octet-stream'});
}
let ghBusy=false,release=null,checkedFile=null,checkedFor='';
const releaseAccess=s=>s&&!anonymous(s)&&(s.setup||!s.direct);
const ghReady=s=>planReady(s)&&releaseAccess(s)&&updateVersion(s.fw)&&!ghBusy&&!uploading;
function dropRelease(){
 release=checkedFile=null;checkedFor='';
 $('ghDetails').open=false;
 reply('ghMessage','');
}
function githubView(s){
 const access=!!releaseAccess(s);
 if(!access||checkedFor&&s.fw!==checkedFor)dropRelease();
 const canRead=ghReady(s),canUse=!!checkedFile&&!!release&&access&&s.fw===checkedFor;
 $('currentFw').textContent=s&&updateVersion(s.fw)?s.fw:'1.10.4';
 $('ghPanel').hidden=!access;
 $('ghCheck').disabled=!canRead;
 $('ghRelease').hidden=!release;
 $('ghFetch').hidden=!release||!!checkedFile;
 $('ghFetch').disabled=!canRead;
 $('ghResult').hidden=!canUse;
 $('ghSave').disabled=!canUse||ghBusy||uploading;
 $('ghDirect').hidden=!canUse||!canUpload(s);
 $('ghInstall').disabled=!canUse||!canUpload(s)||ghBusy;
 $('ghHint').textContent=!online?'Warte auf die Verbindung zur Steuerung.':busy(s)?'Für die Suche zuerst den Motor stoppen.':
  'Dein Browser braucht Internet. Die Suche startet nur auf Knopfdruck.';
}
async function githubAction(download){
 if(!ghReady(data)||download&&!release)return;
 const fw=data.fw;
 if(!download)dropRelease();
 const candidate=release;
 ghBusy=true;
 reply('ghMessage',download?'CMU-Datei wird geladen und geprüft …':'Suche auf GitHub …');
 githubView(data);
 try{
  if(download){
   const bytes=await githubBytes(candidate.cmu.file,candidate.cmu.size,45000);
   const file=verifiedCMU(bytes,candidate);
   if(release!==candidate||!releaseAccess(data)||data.fw!==fw)return;
   checkedFile=file;
   $('ghDigest').textContent=candidate.cmu.sha256;
   $('ghChecked').textContent='Version '+candidate.version+' aus GitHub · geprüft';
   reply('ghMessage','Dateigröße, SHA-256 und Gerätemodell geprüft. Die Firmware wurde noch nicht installiert.','ok');
  }else{
   const m=releaseData(await githubBytes('updates/latest.json',16384,12000));
   if(!releaseAccess(data)||data.fw!==fw)return;
   const difference=compareVersions(m.version,fw);
   checkedFor=fw;
   if(difference<=0){
    reply('ghMessage',difference===0?'Version '+fw+' ist aktuell.':'Die installierte Version ist neuer als die auf GitHub.','ok');return;
   }
   release=m;
   $('ghVersion').textContent='Version '+m.version+' verfügbar';
   $('ghNotes').textContent=m.notes;
   $('ghSize').textContent=m.cmu.file+' · '+Math.ceil(m.cmu.size/1024)+' KiB';
   reply('ghMessage','');
  }
 }catch(e){
  checkedFile=null;
  reply('ghMessage',e instanceof UpdateError?e.message:'Die Datei konnte nicht geprüft werden. Bitte erneut versuchen.','warn');
 }finally{ghBusy=false;githubView(data)}
}
$('ghCheck').onclick=()=>githubAction(false);
$('ghFetch').onclick=()=>githubAction(true);
$('ghSave').onclick=()=>{
 if(!checkedFile||!releaseAccess(data)||data.fw!==checkedFor||ghBusy||uploading)return;
 const anchor=document.createElement('a'),url=URL.createObjectURL(checkedFile);
 anchor.href=url;anchor.download=checkedFile.name;
 document.body.append(anchor);anchor.click();anchor.remove();
 setTimeout(()=>URL.revokeObjectURL(url),60000);
};
$('ghInstall').onclick=()=>{
 if(ghReady(data)&&checkedFile&&release&&data.fw===checkedFor&&canUpload(data))uploadFile(checkedFile);
};
function unlocked(s){
 return !!s&&s.direct&&s.setup&&s.ota>0&&!s.me&&!s.le&&!s.armed&&!s.flash&&!s.fault&&!s.rebootNeeded&&!busy(s)&&s.net!==5;
}
function canUpload(s){return planReady(s)&&unlocked(s)}
function updateView(s){
 githubView(s);
 const show=canUpload(s)||uploading;
 $('uploadForm').hidden=!show;
 $('firmware').disabled=uploading;
 $('installUpdate').disabled=!canUpload(s)||!$('firmware').files.length;
 $('updateHelp').textContent=uploading?'Übertragung läuft. Lass diese Seite geöffnet.':
  !online?'Keine Verbindung.':anonymous(s)?'Updates sind im Gastmodus gesperrt.':s.rebootNeeded?'Starte die Steuerung neu.':busy(s)?'Stoppe zuerst den Motor.':s.fault?'Speicherfehler. Nutze das USB-Setup.':
  s.me||s.le?'Schalte beide Zeitpläne aus und speichere die Änderung.':
  s.flash?'Lass FLASH los. Nach 12 Sekunden werden alle Einstellungen zurückgesetzt.':!s.setup||!s.ota?'Halte FLASH am laufenden NodeMCU 3 Sekunden gedrückt und lasse los. Nach 12 Sekunden werden alle Einstellungen zurückgesetzt. Verbinde dich innerhalb von 5 Minuten mit dem geschützten Motor-WLAN und öffne http://192.168.4.1.':
  'Freigegeben für '+Math.floor(s.ota/60)+':'+String(s.ota%60).padStart(2,'0')+' min.';
}
$('firmware').onchange=()=>{reply('updateMsg','');updateView(data)};
$('installUpdate').onclick=()=>uploadFile();
async function uploadFile(verified=null){
 if(uploading||!canUpload(data)||verified&&(verified!==checkedFile||data.fw!==checkedFor))return;
 const file=verified||$('firmware').files[0];
 if(!file||!file.size||!file.name.toLowerCase().endsWith('.cmu'))return reply('updateMsg','Wähle eine gültige .cmu-Datei.','warn');
 if(!window.confirm((isUln(data)?'Motorstecker und externe Versorgungen getrennt? ':'Motortreiber und alle Module getrennt? ')+'Firmware durch „'+file.name+'“ ersetzen? USB während des Updates angeschlossen lassen.'))return;
 ++epoch;clearTimeout(timer);uploading=true;pending='update';render();
 reply('updateMsg','Datei wird übertragen …');
 const body=new FormData();body.append('firmware',file,file.name.slice(0,-4)+'.cmu');
 const ctl=new AbortController(),timeout=setTimeout(()=>ctl.abort(),120000);
 try{
  // Der Dialog kann länger offen sein als die Freigabe am Gerät.
  const fresh=await request(null);
  if(!fresh.ok||!unlocked(fresh.s)||verified&&fresh.s.fw!==checkedFor){
   sync(fresh.s,true);reply('updateMsg','Freigabe abgelaufen oder Zustand geändert. Prüfe die Steuerung erneut.','warn');return;
  }
  const res=await fetch('/update',{redirect:'error',method:'POST',headers:{'X-Step':'1'},body,signal:ctl.signal});
  const text=await res.text();
  if(!res.ok){reply('updateMsg',text||'Update abgelehnt. Bitte Datei und Freigabe prüfen.','warn');return}
  $('firmware').value='';dropRelease();
  reply('updateMsg','Update angenommen. Nach dem Neustart erneut verbinden und Seite neu laden.','ok');
  switchUntil=Date.now()+10000;
 }catch(e){reply('updateMsg','Keine Bestätigung. Strom angeschlossen lassen und nach dem Neustart die Version prüfen.','warn')}
 finally{clearTimeout(timeout);uploading=false;pending='';render();plan(1800)}
}
// END_UPLOAD
plan(1);
</script>
<script>
/*BEGIN_WIRE_SCRIPT*/
(()=>{
'use strict';
const by=id=>document.getElementById('wire'+id);
const dialog=by('Dialog'),profile=by('Profile'),parts=['Motor','Ir','Pca'];
const devices=['watterott','bigtreetech','uln2003'];
const ink={a:'#b95416',b:'#2361a6',c:'#8e397d',d:'#167562',v:'#bb2833',g:'#303e48',i:'#284ec4'};
const cube=(x,y,w,h,r,c)=>'<rect x="'+x+'" y="'+y+'" width="'+w+'" height="'+h+'" rx="'+r+'" fill="'+c+'"/>';
const label=(x,y,t,c='#fffbea',size=15)=>'<text x="'+x+'" y="'+y+'" font-size="'+size+'" fill="'+c+'" text-anchor="middle">'+t+'</text>';
const pin=(x,y)=>'<circle cx="'+x+'" cy="'+y+'" r="6.1" fill="#efc981" stroke="#fff4d1" stroke-width="1"/><circle cx="'+x+'" cy="'+y+'" r="3.1" fill="#233d36"/>';
const esc=s=>s.replace(/&/g,'&amp;').replace(/"/g,'&quot;').replace(/</g,'&lt;');
let part=0,source=-1;
// Eine Zeile beschreibt Quellanschluss, Zielanschluss, Leitungsfarbe, Funktion und optional den Serienwiderstand.
function drawing(left,right,rows){
 const height=rows.length*41+61;
 let s='<svg viewBox="0 0 360 '+height+'" role="group" aria-label="'+esc(left+' und '+right)+'" xmlns="http://www.w3.org/2000/svg">';
 for(const [x,title,bg] of [[2,left,'#153e37'],[251,right,'#24565c']]){
  s+='<g aria-hidden="true">'+cube(x,3,107,height-6,9,bg);
  for(const off of [8,99])s+='<circle cx="'+(x+off)+'" cy="12" r="2.7" fill="#b9c9b9"/>';
  s+=label(x+53.5,30,title,'#ffdea4',title.length>10?12:14);
  s+='<path d="M'+(x+8)+' 40h91" stroke="#76968e" stroke-width="1"/>';
  for(let i=0;i<5;i++)s+=cube(x+34+i*9,height-10,5,4,1,'#82a094');
  s+='</g>';
 }
 for(const [i,[start,end,key,role,R]] of rows.entries()){
  const y=62+41*i,color=ink[key],w=Math.min(112,role.length*7.8+18);
  const description=left+' '+start+' → '+right+' '+end+' · '+role;
  s+='<g data-link="'+i+'" role="button" aria-pressed="false" tabindex="0" aria-label="'+esc(description)+'">'+
    '<rect class="wireFocus" x="1" y="'+(y-19)+'" width="358" height="38" rx="8"/>'+
    label(45,y+5,start,'#fffdf2',start.length>7?13:15)+label(315,y+5,end,'#fffdf2',end.length>7?13:15)+
    '<path d="M96 '+y+'H264" stroke="'+color+'" stroke-width="4" fill="none"/>';
  if(R)s+='<rect x="151" y="'+(y-8)+'" width="58" height="16" fill="#fffdf8" stroke="'+color+'" stroke-width="2"/>'+label(180,y+4,role,color,12);
  else s+=cube(180-w/2,y-11,w,22,6,'#fffdf8')+label(180,y+4.5,role,color,13);
  s+=pin(96,y)+pin(264,y)+'</g>';
 }
 return s+'</svg>';
}
function item(title,left,right,rows,notes,extra=''){return {title,left,right,rows,notes,extra}}
const ground=['GND','GND','g','Masse'];
const signal=(pin,gpio,end,key)=>[pin,end,key,'GPIO '+gpio];
function motor(uln,btt){
 if(uln)return [
  item('ESP und Motortreiber','NodeMCU','ULN2003',[
   signal('D1',5,'IN1','a'),signal('D2',4,'IN2','b'),signal('D5',14,'IN3','c'),signal('D6',12,'IN4','d'),ground
  ],['<strong>D6 ist IN4.</strong> D7 und D0 frei lassen. Bei diesem Profil ist kein PCA9685 möglich.',
     'D4 bleibt für die eingebaute Status-LED reserviert. Den Sender an D8 findest du unter „IR &amp; LED“.']),
  item('Versorgung und Motor','Netzteil','ULN2003',[
    ['+5 V','+ / VCC','v','5 V DC'],['0 V','− / GND','g','Masse']
  ],['<strong>Nur für einen 5-V-Motor.</strong> Aufdruck am 28BYJ-48 prüfen. Den Motor über die Treiberplatine aus einem passenden 5-V-Netzteil versorgen. Niemals aus 3V3.',
     'Netzteil-Minus, GND am Treiber und GND am ESP verbinden. Den fünfpoligen Motorstecker passend zur Führung einstecken.'],
    '<svg viewBox="0 0 360 94" role="img" aria-label="Fünfpoliger Motorstecker des ULN2003 zum 28BYJ-48"><rect x="2" y="12" width="107" height="70" rx="9" fill="#24565c"/>'+
    label(53,42,'ULN2003')+label(53,61,'5-polig','#ffdea4',13)+
    '<path d="M123 30H236Q250 30 264 44M123 38H236Q250 38 264 48M123 46H236L264 52M123 54H236L264 56M123 62H236L264 60" fill="none" stroke="#86744c" stroke-width="4"/>'+
    cube(98,19,30,54,4,'#e1ddc6')+cube(108,24,16,44,2,'#fffef7')+
    label(184,84,'Steckleitung','#485c4c',12)+
    '<rect x="247" y="10" width="109" height="73" rx="12" fill="#637b8a"/><circle cx="301" cy="31" r="13" fill="#a0b6bf"/><circle cx="301" cy="31" r="7" fill="#eac77a"/>'+
    label(301,65,'28BYJ-48')+'</svg>')
 ];
 const name=btt?'BTT V1.3':'Watterott V2',vm=btt?'VS':'VM';
 const pairs=btt?['A1','A2','B1','B2']:['M1A','M1B','M2A','M2B'];
 const logic=[signal('D1',5,'STEP','a'),signal('D2',4,'DIR','b'),signal('D5',14,'EN','c'),
   ['3V3','EN','v','4,7 kΩ',true],['3V3','VIO','v','Logik'],['3V3','MS1','v','HIGH'],['3V3','MS2','v','HIGH'],ground];
 if(!btt)logic.push(['GND','SPREAD','g','LOW']);
 return [
  item('Steuerung · STEP/DIR','NodeMCU',name,logic,[
   '<strong>EN ist aktiv LOW.</strong> D5 direkt mit EN verbinden. Zusätzlich einen Widerstand von 4,7 kΩ zwischen EN und 3V3 setzen. MS1 und MS2 an 3V3 ergeben hier 1/16-Mikroschritte.',
   btt?'UART_RX, UART_TX und CLK frei lassen. Die Firmware nutzt kein UART.':'SPREAD für stealthChop an GND legen. Die UART-Anschlüsse bleiben offen.']),
  item('Motor und Versorgung',name,'NEMA 17',[
   [pairs[0],'A+','a','Spule A'],[pairs[1],'A−','a','Spule A'],[pairs[2],'B+','b','Spule B'],[pairs[3],'B−','b','Spule B']
  ],['<strong>Je zwei Leitungen bilden eine Wicklung.</strong> Paare nach Motordatenblatt bestimmen. Motorstrom am Modul passend zum Motor einstellen.',
     '12 V DC sind ein Beispiel. Die Motorversorgung nur an '+vm+' und GND anschließen. GND mit dem ESP verbinden. Einen geeigneten Stützelko nahe am Treiber polrichtig zwischen '+vm+' und GND setzen.',
     btt?'Den Treiber vor dem Zuschalten der Versorgung auf richtige Orientierung prüfen.':'Beim Einschalten VM vor oder mit VIO anlegen. Beim Abschalten den Motor stoppen, EN auf HIGH setzen und zuerst VIO, dann VM abschalten.'],
    drawing('Netzteil',name,[['+12 V',vm,'v','Motor +'],['0 V','GND','g','Masse']]))
 ];
}
function infrared(uln){
 return [
  item('IR-Sender · 38 kHz','NodeMCU','IR-Sender',[
   signal('D8',15,'Signal','d'),['3V3','VCC','v','3,3 V'],ground
  ],['<strong>Nur für einen 3,3-V-tauglichen Sender mit Treiberstufe.</strong> Die Klemmen nach Beschriftung zuordnen. Eine lose IR-Diode benötigt eine eigene Strombegrenzung und Treiberstufe.',
     'D8 muss beim Start LOW bleiben. Die RGB-Box erhält Befehle per Infrarot. Keine elektrische Verbindung vom ESP zur 12-V-Box.']),
  item('Blaue Status-LED','NodeMCU','Auf Platine',[
   signal('D4',2,'LED','i')
  ],['<strong>Intern verbunden.</strong> An D4 kein Kabel anschließen. Die eingebaute LED leuchtet bei LOW. Unter „Einstellungen“ lässt sie sich abschalten oder von 1 bis 100 % dimmen.',
     'Ein kurzer Impuls alle drei Sekunden bedeutet bereit. Langsames Blinken zeigt Motoransteuerung, schnelles Blinken den WLAN-Aufbau. Drei Impulse melden einen Fehler. Dauerlicht zeigt ein laufendes Web-Update.',
     uln?'D7 bleibt bei ULN2003 frei.':'D7 ist für den Takt des optionalen Lichtmoduls reserviert. Kein IR-Empfänger an D7.'])
 ];
}
function light(){
 return [
  item('Lichtmodul · Adresse 0x40','NodeMCU','PCA9685',[
   signal('D6',12,'SDA','b'),signal('D7',13,'SCL','a'),signal('D0',16,'/OE','c'),
   ['3V3','/OE','v','2,2 kΩ',true],['3V3','VCC','v','Logik'],ground
  ],['<strong>Nur mit TMC2209.</strong> Beim Adafruit #815 einen zusätzlichen Pull-up von 2,2 kΩ zwischen /OE und 3V3 einsetzen. HIGH sperrt die Ausgänge.',
     'Alle I²C-Pull-ups an 3,3 V. V+ bleibt frei. SCL liegt an D7. Vorhandene SCL-Leitung von D4 entfernen.']),
  item('Ausgänge zur Endstufe','PCA9685','MOSFET',[
   ['CH0','IN 1','a','Innenlicht'],['CH1','IN 2','b','LED-Kerzen'],ground
  ],['<strong>Nur Steuersignale.</strong> CH0 und CH1 gehen an zwei externe, für 3,3 V geeignete MOSFET-Stufen mit Gate-Pulldowns. Die Leuchten separat passend zur Last versorgen.',
     'Die Last gehört weder an einen PWM-Pin noch an 3V3. Auch bei ausgeschaltetem Licht kann an den Etagenkontakten Spannung anliegen.',
     'Wer ausschließlich die IR-Platine verwendet, lässt das PCA9685 und alle hier gezeigten Zusatzleitungen weg.'])
 ];
}
function renderPlan(n){
 const uln=profile.value==='uln2003', btt=profile.value==='bigtreetech';
 part=uln&&n===2?0:n;
 by('Pca').hidden=uln;
 parts.forEach((name,i)=>by(name).setAttribute('aria-pressed',String(i===part)));
 by('PrintName').textContent=profile.selectedOptions[0].text+' · '+by(parts[part]).textContent;
 by('Context').textContent=dialog&&source<0?'Beispielansicht. Am Gerät wurde noch kein Profil gewählt.':
  dialog&&profile.value!==devices[source]?'Andere Ansicht. Die Treiberauswahl am Gerät bleibt unverändert.':'Die Auswahl ändert nur den angezeigten Plan.';
 const cards=part===0?motor(uln,btt):part===1?infrared(uln):light();
 by('Content').innerHTML=cards.map(({title,left,right,rows,notes,extra},i)=>
  '<div class="wireCard"><div class="wireHead"><span>0'+(i+1)+'</span><h3>'+title+'</h3></div>'+
  '<div class="wireDrawing">'+drawing(left,right,rows)+extra+'</div><div class="wireExplain" role="status" hidden></div>'+
  '<div class="wireNotes">'+notes.map(t=>'<p>'+t+'</p>').join('')+'</div></div>').join('');
 if(dialog)dialog.scrollTop=0;
}
function pick(el){
 const area=el.closest('.wireCard'),active=el.getAttribute('aria-pressed')!=='true';
 area.querySelectorAll('g[data-link]').forEach(x=>x.setAttribute('aria-pressed',String(active&&x===el)));
 area.querySelectorAll('svg').forEach(x=>x.classList.toggle('hasPick',active&&x===el.ownerSVGElement));
 const text=area.querySelector('.wireExplain');
 text.textContent=active?el.getAttribute('aria-label'):'';
 text.hidden=!active;
}
by('Content').onclick=e=>{const el=e.target.closest('g[data-link]');if(el)pick(el)};
by('Content').onkeydown=e=>{if((e.key===' '||e.key==='Enter')&&e.target.matches('g[data-link]')){e.preventDefault();pick(e.target)}};
profile.onchange=()=>renderPlan(part);
parts.forEach((name,i)=>by(name).onclick=()=>renderPlan(i));
by('Print').onclick=()=>window.print();
if(dialog){
 by('Close').hidden=false;
 by('Close').onclick=()=>dialog.close();
 document.getElementById('openPlans').onclick=()=>{
  if(document.getElementById('openPlans').disabled)return;
  source=hardwareFields().driver;
  profile.value=devices[source]||'uln2003';
  renderPlan(0);
  dialog.showModal();
  dialog.scrollTop=0;
  by('Close').focus({preventScroll:true});
 };
}else{
 const loadProfile=()=>{
  const name=location.pathname.match(/Anschlussplaene-(uln2003|watterott|bigtreetech)\.html$/i);
  const hash=location.hash.slice(1).toLowerCase();
  profile.value=devices.includes(hash)?hash:name?name[1].toLowerCase():'uln2003';
  renderPlan(0);
 };
 loadProfile();
 window.addEventListener('hashchange',loadProfile);
}
})();
/*END_WIRE_SCRIPT*/
</script></body></html>)CMWEB";
