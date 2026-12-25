"""Run smoke tests against the generated file directly in an offline context."""
from pathlib import Path
import sys
base=Path(__file__).resolve().parent
sys.path.insert(0,str(base/'Tests'))
from chrome import run,sync_playwright
from playwright.sync_api import expect
file=(base/'Weihnachtspyramide-Vorschau.html').as_uri()
with sync_playwright() as pw:
 browser=run(pw)
 try:
  ctx=browser.new_context(viewport={'width':390,'height':844},has_touch=True,is_mobile=True,offline=True)
  page=ctx.new_page()
  page.set_default_timeout(3900)
  errors=[]; requests=[];warnings=[]
  page.on('pageerror',lambda e: errors.append(str(e)))
  page.on('request',lambda r:requests.append(r.url))
  page.on('dialog',lambda dialog:dialog.accept())
  page.on('console',lambda e:warnings.append(e.text) if e.type in ('error','warning') else None)
  el=lambda v: page.locator('#'+v)
  def tap(v):el(v).tap()
  def state(text):expect(el('mode')).to_have_text(text,timeout=4200)
  def check_width():
   assert page.evaluate('document.documentElement.scrollWidth <= window.innerWidth')
  page.goto(file)
  state('Bereit')
  print(page.title())
  expect(el('previewBanner')).to_be_visible()
  for w,h in [(320,568),(360,640),(390,844)]:
   page.set_viewport_size(dict(width=w,height=h));page.wait_for_timeout(100)
   check_width()
   r=el('stop').bounding_box()
   assert r['y']+r['height']<=h
  el('degrees').fill('3601');assert el('right').is_disabled()
  el('degrees').fill('10');tap('right');state('Rechtslauf');state('Fahrt beendet')
  assert page.evaluate('data.done')==114
  tap('endless');tap('left');state('Linkslauf')
  el('rpm').evaluate("e=>{e.value=6;e.dispatchEvent(new Event('input'))}")
  page.wait_for_timeout(1050)
  assert page.evaluate('data.rpm')==6
  tap('tabLed')
  expect(page.locator('[data-ir]')).to_have_count(44)
  page.locator('[data-ir="4"]').tap()
  expect(el('irMsg')).to_contain_text('Simuliert')
  expect(el('stop')).to_be_visible()
  expect(el('irEdit')).to_be_disabled()
  page.wait_for_timeout(1700)
  assert page.evaluate('data.reason')==1
  tap('stop');expect(el('irEdit')).to_be_enabled()
  tap('irEdit');page.locator('[data-ir="4"]').tap()
  expect(el('irCode')).to_have_value('00FF1AE5')
  tap('irListen');expect(el('irCode')).to_have_value('10EF1AE5')
  tap('irSave');expect(el('irMsg')).to_contain_text('übernommen')
  tap('irReset');expect(el('irCode')).to_have_value('00FF1AE5')
  tap('irEdit')
  tap('tabMotor');state('Gestoppt');tap('free');tap('restart');tap('right');state('Rechtslauf')
  assert page.evaluate('data.armed && data.free')
  tap('tabWifi');expect(el('netForm')).not_to_be_visible()
  tap('stop');expect(el('netForm')).to_be_visible()
  tap('sta');tap('openAP');tap('openControls')
  for target in ['ssid','psk','apkey','apkey2','apname']:
   assert el(target).is_disabled() and el(target).evaluate('e=>e.readOnly'),target
  tap('saveWifi');expect(el('wifiMsg')).to_contain_text('Vorschau')
  expect(el('ip')).to_contain_text('192.0.2.3')
  for target in ['tabWifi','tabLed','tabMotor']:
   tap(target)
   for w,h in [(320,568),(390,844),(1280,800)]:
    page.set_viewport_size({'width':w,'height':h});page.wait_for_timeout(85)
    check_width()
  page.reload();state('Bereit')
  assert page.evaluate('!data.armed && !data.sta && !data.open && !data.public && data.done===0')
  assert not errors,errors
  assert not warnings,warnings
  assert all(url==file or url.startswith('data:') for url in requests),requests
  print('PASS local file, motor, angle, speed, LED, learning, settings, WLAN, all previews reset on reload. No external requests.')
 finally:
  browser.close()
