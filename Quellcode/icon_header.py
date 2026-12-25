from pathlib import Path
art=Path('icons')
h='#pragma once\n#include <ESP8266WebServer.h>\n'
end='inline void installIcons(ESP8266WebServer& web){\n'
for i,f in enumerate(['favicon-32.png','favicon-192.png','apple-touch-icon.png','favicon.ico']):
 data=(art/f).read_bytes()
 mime='image/x-icon' if f.endswith('.ico') else 'image/png'
 h+=f'static const uint8_t icon{i}[] PROGMEM={{\n'
 for k in range(0,len(data),28):h+='  '+','.join(map(str,data[k:k+28]))+',\n'
 h+='};\n'
 end+=f'  web.on("/{f}",HTTP_GET,[&web](){{\n    web.sendHeader("Cache-Control","public, max-age=86400");\n    web.send_P(200,PSTR("{mime}"),reinterpret_cast<const char*>(icon{i}),sizeof(icon{i}));\n  }});\n'
Path('CM_StepControl/ChristmasIcon.h').write_text(h+end+'}\n')
p=Path('CM_StepControl/Page.h')
s=p.read_text()
if '<link rel="icon"' not in s:s=s.replace('<style>','''<link rel="icon" sizes="32x32" type="image/png" href="/favicon-32.png">
<link rel="icon" sizes="192x192" type="image/png" href="/favicon-192.png">
<link rel="apple-touch-icon" sizes="180x180" href="/apple-touch-icon.png">
<meta name="apple-mobile-web-app-title" content="Pyramide">
<meta name="author" content="C. Mihalik">
<style>''',1)
p.write_text(s)
