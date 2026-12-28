import os,re,ctypes,json,time,urllib.parse
from pathlib import Path
from chrome import run,sync_playwright
os.chdir(Path(__file__).parent)
lib=ctypes.CDLL('./motion.so')
lib.call.restype=ctypes.c_char_p
lib.call.argtypes=(ctypes.c_char_p,ctypes.c_int)
init=lib.initDevice()
source=Path('../CM_StepControl/Page.h').read_text().split('CMWEB(')[1].split(')CMWEB')[0]
T=time.monotonic()
calls=[]
irCalls=[]
lost=False
def mock(r):
 global T
 req=r.request
 if req.url=='http://192.168.4.1/':
  r.fulfill(body=source,status=200,content_type='text/html; charset=utf-8',headers={'Content-Security-Policy':"default-src 'self'; connect-src 'self' https://raw.githubusercontent.com/ceromihalik-dev/CM-StepControl/main/; style-src 'unsafe-inline'; script-src 'unsafe-inline'; frame-ancestors 'none'; base-uri 'none'"})
 elif req.url.startswith('http://192.168.4.1/ir'):
  if req.method=='POST':assert req.headers.get('x-step')=='1'
  a='ir=1&'+req.post_data if req.method=='POST' else 'ir=0&'+req.url.split('?')[1]
  t=time.monotonic()
  d=lib.call(a.encode(),round((t-T)*1000))
  T=t
  irCalls.append((a,json.loads(d),lib.code()))
  r.fulfill(body=d,status=lib.code(),content_type='application/json')
 elif req.url=='http://192.168.4.1/api':

  if lost:r.abort();return
  assert req.method in ('POST','GET')
  if req.method=='POST':assert req.headers.get('x-step')=='1'
  t=time.monotonic()
  a=req.post_data or ''
  d=lib.call(urllib.parse.unquote_plus(a).encode(),round((t-T)*1000))
  T=t
  calls.append((a,json.loads(d),lib.code()))
  r.fulfill(body=d,status=lib.code(),content_type='application/json')
 else:r.fulfill(status=404,body='')
with sync_playwright() as p:
 browser=run(p)
 page=browser.new_page(viewport={'width':390,'height':844},has_touch=True,is_mobile=True,device_scale_factor=2)
 page.set_default_timeout(4000)
 errors=[]
 page.on('pageerror',lambda e: errors.append(str(e)))
 page.route('**/*',mock)
 page.goto('http://192.168.4.1/')
 from playwright.sync_api import expect
 def chk(t):expect(page.locator("#mode")).to_have_text(t,timeout=4000)
 def tap(el): page.locator('#'+el).tap()
 chk('Bereit')
 for w,h in [(320,568),(360,640),(390,844)]:
  page.set_viewport_size(dict(width=w,height=h))
  page.wait_for_timeout(120)
  assert page.evaluate('document.documentElement.scrollWidth <= window.innerWidth')
  rect=page.locator('#stop').bounding_box();print('width',w, 'Stopp bottom',rect['y']+rect['height'])
  assert rect['y']+rect['height']<h
  assert page.locator('#wheel').is_visible()
  assert page.locator('#wheel').inner_text()=='Motor ≈ 4,00 U/min'
  page.screenshot(path='screen' +str(w)+'.png')
 print('PASS initial state and phone sizes')
 page.locator('#degrees').fill('3601')
 assert page.locator('#left').is_disabled()
 page.locator('#degrees').fill('10')
 tap('right');chk('Rechtslauf');chk('Fahrt beendet')
 assert calls[-1][1]['done']==89
 print('PASS input and completion')
 tap('endless');tap('left');chk('Linkslauf')
 assert page.locator('#right').is_disabled()
 page.locator('#rpm').evaluate("e=>{e.value=1.70;e.dispatchEvent(new Event('input'))}")
 page.wait_for_timeout(1100)
 assert calls[-1][1]['wheel100']==170
 page.screenshot(path='moving.png')
 tap('tabLed')
 page.locator('[data-ir="4"]').tap()
 expect(page.locator('#irMsg')).to_contain_text('Gesendet')
 assert irCalls[-1][1]['code']=='00FF1AE5'
 page.wait_for_timeout(1750)
 assert calls[-1][1]['reason']==1 and calls[-1][0].startswith('op=keep')
 assert page.locator('#stop').is_visible()
 tap('stop');tap('tabMotor');chk('Gestoppt')
 print('PASS supervised heartbeat during IR operation and motor stop in LED view')
 print('PASS continuous, speed, direction lock, manual stop')
 tap('right');chk('Rechtslauf')
 page.evaluate("window.dispatchEvent(new Event('pagehide'))")
 page.wait_for_timeout(150)
 page.evaluate("window.dispatchEvent(new Event('pageshow'))")
 chk('Gestoppt')
 print('PASS pagehide')
 tap('right');chk('Rechtslauf');lost=True
 chk('Kein Kontakt');page.wait_for_timeout(1850)
 lost=False;chk('Signal verloren')
 assert page.locator('#left').is_enabled()
 assert calls[-1][1]['reason']==4
 print('PASS network loss and reconnection without automatic start')
 page.on('dialog',lambda dialog:dialog.accept())
 tap('free');tap('restart')
 page.screenshot(path='selected.png')
 tap('left');chk('Linkslauf')
 assert calls[-1][1]['armed'] and calls[-1][1]['free']
 page.evaluate("window.dispatchEvent(new Event('pagehide'))")
 page.wait_for_timeout(1950)
 page.reload();chk('Linkslauf')
 assert page.locator('#free').is_checked()
 page.locator('#rpm').evaluate("e=>{e.value=1.15;e.dispatchEvent(new Event('input'));e.dispatchEvent(new Event('change'))}")
 page.wait_for_timeout(600)
 assert calls[-1][1]['wheel100']==115
 print('PASS autonomous run, page closed and re-opened, persisted speed')
 lib.reboot(0)
 page.reload()
 expect(page.locator('#mode')).to_contain_text('Start in')
 page.screenshot(path='countdown.png')
 lib.elapse(10500);chk('Linkslauf')
 assert calls[-1][1]['wheel100']==115
 tap('stop');chk('Gestoppt')
 assert calls[-1][1]['armed']==0
 lib.reboot(0);page.reload();chk('Bereit')
 print('PASS cold boot countdown, restore, stop persists')
 tap('tabLed')
 expect(page.locator('[data-ir]')).to_have_count(44)
 page.wait_for_timeout(250)
 page.screenshot(path='remote.png',full_page=True)
 for w,h in [(320,568),(390,844)]:
  page.set_viewport_size(dict(width=w,height=h)); page.wait_for_timeout(120)
  assert page.evaluate('document.documentElement.scrollWidth <= window.innerWidth')
 tap('irEdit')
 page.locator('[data-ir="4"]').tap()
 expect(page.locator('#irCode')).to_have_value('00FF1AE5')
 assert not page.locator('#irListen').count()
 page.locator('#irCode').fill('01234567')
 tap('irSave')
 expect(page.locator('#irMsg')).to_contain_text('Ungültiger NEC-Code')
 page.locator('#irCode').fill('10EF27D8')
 expect(page.locator('#irCode')).to_have_value('10EF27D8')
 page.wait_for_timeout(140)
 page.screenshot(path='nec-code.png',full_page=True)
 tap('irSave')
 expect(page.locator('#irMsg')).to_contain_text('gespeichert')
 tap('irEdit')
 page.locator('[data-ir="4"]').tap()
 expect(page.locator('#irMsg')).to_contain_text('Gesendet')
 assert irCalls[-1][1]['code']=='10EF27D8'
 page.wait_for_timeout(350)
 tap('irEdit')
 page.locator('[data-ir="4"]').tap()
 expect(page.locator('#irCode')).to_have_value('10EF27D8')
 tap('irReset')
 expect(page.locator('#irCode')).to_have_value('00FF1AE5')
 tap('irEdit')
 print('PASS manual NEC validation, save, send and reset override from mobile browser')
 tap('tabWifi')
 page.locator('#apkey').fill('MotorTest#77')
 page.locator('#apkey2').fill('mismatch')
 tap('saveWifi');expect(page.locator('#wifiMsg')).to_contain_text('stimmen nicht')
 page.locator('#apkey2').fill('MotorTest#77')
 tap('sta');page.locator('#ssid').fill('Werkstatt 2,4 GHz')
 page.locator('#psk').fill('DemoWifi777')
 page.screenshot(path='wlan.png',full_page=True)
 tap('saveWifi');expect(page.locator('#wifiMsg')).to_contain_text('Einstellungen gespeichert.')
 assert page.locator('#apkey').input_value()=='' and not page.locator('#psk').input_value()
 assert 'DemoWifi777' not in str(calls[-1][1]) and 'MotorTest' not in str(calls[-1][1])
 lib.elapse(1600);lib.elapse(21000)
 expect(page.locator('#netHead')).to_contain_text('Rückfall',timeout=5600)
 lib.elapse(40000);lib.connectLAN()
 expect(page.locator('#ip')).to_contain_text('192.168.178.42')
 page.screenshot(path='joined.png',full_page=True)
 print('PASS WLAN form validation, direct password, hidden credentials, fallback and router join')
 page.locator('#apname').fill('Meine Lampen')
 tap('openAP')
 page.wait_for_timeout(200)
 page.screenshot(path='open.png',full_page=True)
 tap('openControls')
 tap('saveWifi')
 expect(page.locator('#wifiMsg')).to_contain_text('Meine Lampen')
 lib.elapse(1900);lib.elapse(21000)
 page.wait_for_timeout(3000)
 assert calls[-1][1]['public']==1 and not calls[-1][1]['setup'] and calls[-1][1]['open']==1
 assert not page.locator('#apname').is_visible()
 tap('tabSettings')
 expect(page.locator('#ledOn')).to_be_disabled()
 expect(page.locator('[name=driver]').first).to_be_disabled()
 expect(page.locator('#saveHardware')).to_be_disabled()
 tap('tabMotor')
 assert page.locator('#restart').is_disabled()
 tap('right');chk('Rechtslauf')
 tap('stop');chk('Gestoppt')
 lib.pressFlash(3200);page.wait_for_timeout(1150);tap('tabWifi')
 assert calls[-1][1]['setup']==1 and calls[-1][1]['apcurrent']=='Meine Lampen-Setup'
 expect(page.locator('#apname')).to_be_visible()
 print('PASS rename and explicit public operation, restricted restart, physical maintenance window')
 assert not errors,errors
 browser.close()
