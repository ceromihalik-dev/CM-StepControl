"""Offline demo of the real, embedded controller page. Reads no credentials."""
from pathlib import Path
import re, json, os, base64

base=Path(__file__).resolve().parent
firmware=base / 'CM_StepControl'
page=(firmware/'Page.h').read_text(encoding='utf-8').split('CMWEB(',1)[1].split(')CMWEB',1)[0]
codes=re.search(r'commands\[44\]\s*=\s*\{(.*?)\}', (firmware/'Infrared.h').read_text(), re.S)[1]
codes=[int(hexval,16) for hexval in re.findall('0x[0-9a-fA-F]+',codes)]
assert len(codes)==44
sim=(base/'demosim.js').read_text().replace('__CODES__',json.dumps(codes))
assert all(t in page for t in ['</head>','<body','function saveNetwork()', 'async function request(args)', 'function stopBeacon()', 'async function irFetch(', "function clearIR()", 'function suspend()', 'function plan(', 'function clearPasswords()', "'use strict';"])

# Remove every transport implementation. All events and rendered widgets remain shared.
def replace_function(name,nextname,repl):
    global page
    i=page.index(name)
    j=page.index(nextname,i)
    page=page[:i]+repl+'\n'+page[j:]
replace_function('async function uploadFile(){','// END_UPLOAD',"async function uploadFile(){}")
page=re.sub(r'<link rel="(?:apple-touch-icon|icon)".*?>','',page)
page=page.replace("function updateView(s){","function updateView(s){ $('uploadForm').hidden=true;$('updateHelp').textContent='Updates lassen sich nur am Gerät installieren.';return;")
replace_function('function stopBeacon()','function clearPasswords()', "function stopBeacon(){request({op:'stop'})}")
replace_function('async function irFetch(', 'function clearIR()', '')
replace_function('function saveNetwork()', 'function suspend()', '')
replace_function("  if(op==='wifi'){\n   if(ok){", "  pending='';sync(s,op==='speed'", '')
replace_function('async function request(args)', 'function plan(',sim)
page=page.replace("online?'Verbunden':'Getrennt'","online?'Simulation':'Getrennt'")
page=page.replace("el.disabled=!ready||!!pending;","el.disabled=el.readOnly||!ready||!!pending;")
for id in ['apname','apkey','apkey2','ssid','psk']:
    page,count=re.subn(r'<input([^<>]*?\bid="'+id+r'"[^<>]*)>',lambda m:'<input'+re.sub(r'\s+(?:type|autocomplete|placeholder)="[^"]+"', '', m[1])+' type="text" autocomplete="off" disabled readonly placeholder="In der Vorschau gesperrt">',page)
    assert count==1,(id,count)
page=page.replace('>WLAN speichern</button>','>WLAN simulieren</button>')
page=page.replace('Nach dem Speichern kann die Verbindung kurz abbrechen. Verbinde dich danach mit dem gewählten Motor-WLAN.', 'Die Vorschau verwendet Beispieldaten und setzt sich beim Neuladen zurück.')
page=page.replace('Das Gerätepasswort gilt für das geschützte WLAN und die Anmeldung als <strong>cm</strong>. Lasse beide Passwortfelder leer, um es zu behalten.','In der Vorschau sind die Eingabefelder für WLAN-Namen und Passwörter gesperrt.')
page=page.replace('IR-Sender an D8 erforderlich.', 'Wähle eine Taste zum Ausprobieren.')
page=page.replace("'Gesendet · '", "'Simuliert · '")
page=page.replace('Richte die Fernbedienung auf den zusätzlichen TSOP38238 an D7 und drücke die Taste. Alternativ gib den Code von Hand ein.', '„Empfangen“ zeigt hier einen Beispielcode. Änderungen gelten nur bis zum Neuladen.')
page=page.replace('Drücke jetzt die Taste der Fernbedienung.', 'Simulierter Empfang …')
page=page.replace('Code empfangen. Zum Übernehmen speichern.', 'Beispielcode empfangen. Zum Übernehmen speichern.')
page=page.replace('Tastencode gespeichert.', 'Tastencode für die Vorschau übernommen.')
page=page.replace('Wiederanlauf aktivieren? Nach Stromrückkehr startet der Motor nach 10 Sekunden selbstständig.', 'Wiederanlauf in der Vorschau aktivieren? Am Gerät würde der Motor nach 10 Sekunden starten.')
# Keep browser and OS from issuing external requests even when opening the file locally.
policy="""<meta http-equiv="Content-Security-Policy" content="default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; img-src data:; font-src data:; connect-src 'none'; object-src 'none'; frame-src 'none'; form-action 'none'; base-uri 'none'"><meta name="format-detection" content="telephone=no,address=no,email=no,url=no"><link rel="icon" href="data:,">"""
policy=policy.replace('href="data:,"','href="data:image/png;base64,'+base64.b64encode((base/'icons/favicon-32.png').read_bytes()).decode()+'"')
page=page.replace('<meta charset="utf-8">','<meta charset="utf-8">'+policy,1)
assert policy in page
banner='<div id="previewBanner" role="note" style="position:relative;z-index:4;width:100%;text-align:center;letter-spacing:.04em;font:600 12px/1.35 system-ui,sans-serif;padding:4px 3px;color:#f5dfb3;background:#752932">Vorschau · Kein Gerät verbunden</div>'
page=re.sub(r'<body(?:\s[^>]*)?>',lambda m:m[0]+banner,page,count=1)
assert banner in page
assert not re.search(r'\b(?:fetch|XMLHttpRequest|sendBeacon|WebSocket|EventSource|localStorage|sessionStorage|indexedDB)\b',page), "Transport or persistent storage in output"
assert 'type="password"' not in page
file=base/'Weihnachtspyramide-Vorschau.html'
file.write_text(page,encoding='utf-8')
print('Source',firmware,'->',file,file.stat().st_size)
