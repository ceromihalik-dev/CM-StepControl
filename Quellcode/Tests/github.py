"""GitHub-Aktualisierung auf HTTP. Alle HTTP- und HTTPS-Antworten sind simuliert."""
from pathlib import Path
from hashlib import sha256
import struct
from playwright.sync_api import expect
src=(Path(__file__).parent/'phone.py').read_text()
exec(src[:src.index('with sync_playwright() as p:')])
host='https://raw.githubusercontent.com/ceromihalik-dev/CM-StepControl/main/'
feed=host+'updates/latest.json'
start='http://192.168.4.1/'
requests,uploads,dialogs,errors=[],[],[],[]
accept=False
expire=False
mode='ok'
def cmu(version='1.11.0',corrupt=False):
 image=bytearray(8192)
 image[:4]=bytes.fromhex('e9020240')
 image[4096:4100]=bytes.fromhex('e9050240')
 struct.pack_into('<I',image,0x1010,len(image))
 marker=b'CM-StepControl:NodeMCU:4M:OTA1:TMC2209\0D7-PROFILES'
 image[4500:4500+len(marker)]=marker
 name=('CM StepControl '+version+' 28BYJ-48 ULN2003').encode()
 image[6000:6000+len(name)]=name
 header=struct.pack('<8sII32s',b'CM4OTA1\0',len(image),4500,sha256(image).digest())
 if corrupt:image[-1]^=1
 return header+image
def metadata(version='1.11.0',content=None):
 payload=content if content is not None else cmu(version)
 prefix='CM-StepControl-'+version
 return dict(schema=1,target='CM-StepControl-ESP8266-4M-D7',version=version,
  notes='Simulierte Testversion für die lokale Prüfung.',
  cmu=dict(file=prefix+'.cmu',size=len(payload),sha256=sha256(payload).hexdigest()),
  setup=dict(file=prefix+'-Setup.exe',size=11000000,sha256='a'*64))
manifest=metadata()
payload=cmu()
def handle(route):
 req=route.request
 if req.url.startswith('https:'):
  requests.append(req.url)
  assert req.method=='GET'
  assert 'authorization' not in req.headers and 'cookie' not in req.headers and 'referer' not in req.headers
  hdr={'Access-Control-Allow-Origin':'*','Cache-Control':'no-store'}
  if mode=='redirect':
   route.fulfill(status=302,headers={**hdr,'Location':host+'unexpected.json'},body='');return
  if mode=='offline':route.abort();return
  if mode=='absent':route.fulfill(status=404,headers=hdr,body='missing');return
  if req.url==feed:
   raw=json.dumps(manifest,ensure_ascii=False).encode()
   if mode=='big':raw+=b' '*16385
   if mode=='invalid':raw=b'{fault'
   route.fulfill(status=200,headers=hdr,content_type='text/plain',body=raw)
  else:
   assert req.url==host+manifest['cmu']['file']
   route.fulfill(status=200,headers=hdr,content_type='application/octet-stream',body=payload)
 elif req.url==start+'update':
  assert req.method=='POST' and req.headers['x-step']=='1'
  uploads.append(req.post_data_buffer)
  route.fulfill(status=200,body='OTA angenommen')
 else:mock(route)
def confirm(dialog):
 dialogs.append(dialog.message)
 if expire:lib.elapse(300500)
 if accept:dialog.accept()
 else:dialog.dismiss()
with sync_playwright() as pw:
 b=run(pw)
 page=b.new_page(viewport={'width':390,'height':844},has_touch=True,is_mobile=True,accept_downloads=True)
 page.set_default_timeout(3700)
 page.on('pageerror',lambda e: errors.append(str(e)))
 page.on('dialog',confirm)
 page.route('**/*',handle)
 page.add_init_script("""window.ghLog=[];const realFetch=window.fetch;window.fetch=(url,options)=>{
 if(String(url).startsWith('https:'))ghLog.push([String(url),options.credentials,options.redirect,options.referrerPolicy,options.cache]);
 return realFetch(url,options)};""")
 page.goto(start)
 def el(id):return page.locator('#'+id)
 def tap(id):el(id).tap()
 def check(text):
  tap('ghCheck')
  expect(el('ghCheck')).to_be_enabled()
  if text:expect(el('ghMessage')).to_contain_text(text)
 def download(text):
  tap('ghFetch')
  expect(el('ghMessage')).to_contain_text(text)
  expect(el('ghCheck')).to_be_enabled()
 def shot(name):
  el('updater').evaluate("e=>e.scrollIntoView({block:'start'})")
  page.wait_for_timeout(100)
  el('updater').screenshot(path='Update-'+name+'.png')
 tap('tabWifi')
 expect(el('currentFw')).to_have_text('1.10.0')
 expect(el('ghCheck')).to_be_enabled()
 assert not requests
 assert page.evaluate('!window.isSecureContext && !window.crypto?.subtle')
 assert page.evaluate("hex(cmSha.digest(new TextEncoder().encode('abc')))")==sha256(b'abc').hexdigest()
 print('PASS HTTP without Web Crypto, SHA-256 reference vector, no automatic GitHub access')
 manifest=metadata('1.10.0');check('aktuell')
 shot('Aktuell')
 expect(el('ghFetch')).to_be_hidden()
 manifest=metadata('1.9.99');check('neuer als')
 expect(el('ghFetch')).to_be_hidden()
 for mode,expected in [('absent','verfügbar'),('offline','erreichbar'),('redirect','erreichbar'),('invalid','lesbar'),('big','größer')]:
  check(expected)
  expect(el('ghFetch')).to_be_hidden()
 mode='ok'
 assert set(requests)=={feed},requests
 print('PASS equal and older versions, unavailable, offline, redirect blocked, malformed and oversized JSON')
 for key,value in [('schema',2),('target','other-board'),('version','01.90.0'),('notes','a'*501)]:
  manifest=metadata();manifest[key]=value;check('Ungültige')
 for key,value in [('file','../firmware.cmu'),('file','https://example.org/file.cmu'),('size',1048625),('sha256','Z'*64)]:
  manifest=metadata();manifest['cmu'][key]=value;check('Ungültige')
 for size in (2**20-1,32*2**20+1):
  manifest=metadata();manifest['setup']['size']=size;check('Ungültige')
 assert set(requests)=={feed}
 print('PASS strict schema, target, version, note limit, host/path binding, size and digest format')
 manifest=metadata()
 manifest['notes']='<i>Text statt HTML</i>'
 check(None)
 expect(el('ghVersion')).to_contain_text('1.11.0')
 expect(el('ghNotes')).to_have_text(manifest['notes'])
 assert not page.locator('#ghNotes i').count()
 assert requests[-1]==feed
 payload=cmu()[:-50];download('Unvollständige')
 payload=cmu()+b'extra';download('größer')
 payload=cmu()[:-1]+b'x';download('SHA-256 stimmt nicht')
 expect(el('ghSave')).to_be_hidden()
 payload=cmu(corrupt=True);manifest=metadata(content=payload)
 check(None);download('beschädigt')
 payload=cmu('1.10.0');manifest=metadata(content=payload)
 check(None);download('Firmware-Version')
 assert not uploads
 print('PASS numeric version ordering, escaped release notes, size, outer SHA-256, inner SHA-256 and embedded firmware version')
 payload=cmu();manifest=metadata()
 check(None);download('geprüft')
 expect(el('ghDigest')).to_have_text(sha256(payload).hexdigest(),use_inner_text=False)
 expect(el('ghDirect')).to_be_hidden()
 expect(el('uploadForm')).to_be_hidden()
 with page.expect_download() as downloaded:tap('ghSave')
 d=downloaded.value
 assert d.suggested_filename==manifest['cmu']['file'] and d.path().read_bytes()==payload
 assert not uploads and not dialogs
 assert all(args[1:]==['omit','error','no-referrer','no-store'] for args in page.evaluate('ghLog'))
 for w,h in [(320,568),(360,640),(390,844),(1280,920)]:
  page.set_viewport_size(dict(width=w,height=h))
  assert page.evaluate('document.documentElement.scrollWidth <= window.innerWidth')
 page.set_viewport_size(dict(width=390,height=844))
 shot('Geprueft')
 print('PASS exact offline CMU download, HTTPS options, 4 viewport widths and no installation without physical unlock')
 lib.pressFlash(3200)
 expect(el('ghInstall')).to_be_enabled()
 shot('Freigabe')
 tap('ghInstall')
 assert len(dialogs)==1 and manifest['cmu']['file'] in dialogs[-1] and not uploads
 accept=True
 # Die Steuerung verliert die Freigabe während der Bestätigung.
 expire=True
 tap('ghInstall')
 expire=False
 expect(el('updateMsg')).to_contain_text('Freigabe abgelaufen')
 expect(el('uploadForm')).to_be_hidden()
 assert not uploads
 lib.pressFlash(3200)
 expect(el('ghInstall')).to_be_enabled()
 tap('ghInstall')
 expect(el('updateMsg')).to_contain_text('angenommen')
 assert len(uploads)==1 and payload in uploads[0]
 assert manifest['cmu']['file'].encode() in uploads[0]
 print('PASS cancellation, expiration, explicit physical unlock and exact verified bytes posted to the simulated OTA endpoint')
 page.reload()
 tap('tabWifi')
 expect(el('uploadForm')).to_be_visible()
 el('firmware').set_input_files({'name':'offline.cmu','mimeType':'application/octet-stream','buffer':payload})
 tap('installUpdate')
 expect(el('updateMsg')).to_contain_text('angenommen')
 assert len(uploads)==2 and b'offline.cmu' in uploads[1] and payload in uploads[1]
 print('PASS manual CMU upload remains available without GitHub')
 page.reload()
 tap('tabWifi')
 tap('openAP');tap('openControls');tap('saveWifi')
 expect(el('wifiMsg')).to_contain_text('Einstellungen gespeichert.')
 lib.elapse(1700)
 expect(el('ghPanel')).to_be_hidden()
 expect(el('uploadForm')).to_be_hidden()
 assert not errors,errors
 print('PASS open guest access cannot use the GitHub or installation controls')
 page.close()
 page=b.new_page(viewport={'width':390,'height':844},has_touch=True,is_mobile=True,offline=True)
 page.on('pageerror',lambda e: errors.append(str(e)))
 remote=[]
 page.on('request',lambda r:remote.append(r.url) if r.url.startswith('http') else None)
 page.goto((Path.cwd().parent.parent/'Vorschau.html').as_uri())
 tap('tabWifi');tap('ghCheck')
 expect(el('ghMessage')).to_contain_text('Simulation')
 expect(el('ghSave')).to_be_hidden()
 expect(el('ghInstall')).to_be_hidden()
 assert not remote and not errors,(remote,errors)
 print('PASS offline preview simulates the check without network traffic, download or upload')
 b.close()
