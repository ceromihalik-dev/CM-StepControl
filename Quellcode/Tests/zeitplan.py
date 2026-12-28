"""Dauerlauf mit 1,35 U/min. Echtes Web-UI und Firmware, simulierte Zeit und Pins."""
import ctypes
import json
import os
import time
from pathlib import Path
from urllib.parse import parse_qsl

from chrome import run, sync_playwright
from playwright.sync_api import expect

os.chdir(Path(__file__).parent)
lib = ctypes.CDLL('./motion.so')
lib.call.restype = ctypes.c_char_p
lib.call.argtypes = (ctypes.c_char_p, ctypes.c_int)
for fn in [lib.elapse, lib.pressFlash]:
    fn.restype = None
    fn.argtypes = (ctypes.c_int,)
assert lib.initDevice() == 0
source = Path('../CM_StepControl/Page.h').read_text().split('CMWEB(')[1].split(')CMWEB')[0]
address = 'http://192.168.4.1/'
headers = {'Content-Security-Policy': "default-src 'self'; connect-src 'self' https://raw.githubusercontent.com/ceromihalik-dev/CM-StepControl/main/; style-src 'unsafe-inline'; script-src 'unsafe-inline'; frame-ancestors 'none'; base-uri 'none'"}
errors, calls, pending = [], [], []
last = time.monotonic()


def answer(route):
    global last
    req = route.request
    if req.method == 'POST':
        assert req.headers.get('x-step') == '1'
    now = time.monotonic()
    body = req.post_data or ''
    response = lib.call(body.encode(), round((now-last)*1000))
    last = now
    calls.append((dict(parse_qsl(body)), json.loads(response), lib.code()))
    route.fulfill(status=lib.code(), body=response, content_type='application/json')


def mock(route):
    if route.request.url == address:
        route.fulfill(status=200, body=source, content_type='text/html; charset=utf-8', headers=headers)
    elif route.request.url == address+'api':
        if not calls:
            pending.append(route)  # Verzögerter erster Abruf
        else:
            answer(route)
    else:
        route.fulfill(status=404, body='')


with sync_playwright() as pw:
    browser = run(pw)
    context = browser.new_context(viewport={'width': 390, 'height': 844},
                                  has_touch=True, is_mobile=True, device_scale_factor=2)
    context.set_default_timeout(4000)
    context.route('**/*', mock)

    def open_page():
        tab = context.new_page()
        tab.on('pageerror', lambda e: errors.append(str(e)))
        tab.goto(address)
        return tab

    def tap(name):
        page.locator('#'+name).tap()

    def status(value):
        expect(page.locator('#mode')).to_have_text(value, timeout=4000)

    page=open_page()
    page.on('dialog',lambda dialog:dialog.accept())
    page.wait_for_timeout(200)
    answer(pending.pop())
    status('Bereit')
    el=lambda name:page.locator('#'+name)
    assert 'C. Mihalik' in page.locator('footer').inner_text()
    assert page.locator('link[rel=icon]').count()==2
    assert page.locator('link[rel=apple-touch-icon]').count()==1
    tap('tabTime')
    expect(el('clockValue')).to_have_text('Uhrzeit fehlt')
    tap('me');tap('le')
    tap('lampOff')
    expect(el('lampState')).to_contain_text('vermutlich aus')
    tap('setClock')
    expect(el('clockMsg')).to_contain_text('aktualisiert')
    assert calls[-1][1]['utc']>1704067200
    print('PASS author, icons, explicit clock and initial light state')
    el('ms').fill('16:00');el('mt').fill('16:00');tap('saveProgram')
    expect(el('planMsg')).to_contain_text('unterschiedliche')
    el('mt').fill('16:03')
    el('ls').fill('16:00');el('lt').fill('16:02')
    el('pr').select_option('1.35');el('pd').select_option('-1');el('pc').select_option('4')
    for mask in ['md','ld']:
        for day in (5,6):
            el(mask).locator(f'[data-day="{day}"]').tap()
    page.wait_for_timeout(800)
    tap('saveProgram');expect(el('planMsg')).to_contain_text('gespeichert')
    st=calls[-1][1]
    assert [st[n] for n in ('md','ld','me','le','ms','mt','ls','lt','pc','plan100','pd')]==[31,31,1,1,960,963,960,962,4,135,-1],st
    page.evaluate('window.scrollTo(0,0)')
    page.screenshot(path='schedule.png',full_page=True)
    for w,h in [(320,568),(360,640),(390,844)]:
        page.set_viewport_size(dict(width=w,height=h))
        assert page.evaluate('document.documentElement.scrollWidth <= window.innerWidth')
    print('PASS smartphone schedule settings, invalid input, weekdays and 320/360/390px screens')
    page.close()
    import datetime
    def device(op):
        s=json.loads(lib.call(b'',0))
        data=lib.call(f'{op}&k={s["k"]}&at={s["time"]}'.encode(),0)
        assert lib.code()==200,data
        return json.loads(data)
    dt=datetime.datetime(2026,12,28,14,59,50,tzinfo=datetime.timezone.utc)
    device('op=clock&utc='+str(int(dt.timestamp())))
    lib.elapse(12000)
    state=json.loads(lib.call(b'',0))
    assert state['autoRun'] and state['dir']==-1 and state['wheel100']==135 and state['light']==1
    lib.elapse(33000)
    page=open_page()
    status('Linkslauf')
    expect(el('rpm')).to_be_disabled()
    expect(el('notice')).to_contain_text('16:03')
    tap('tabTime')
    expect(el('saveProgram')).to_be_disabled()
    expect(el('stop')).to_be_visible()
    lib.elapse(49500)
    lib.elapse(50000)
    expect(el('lampState')).to_contain_text('vermutlich aus')
    status('Linkslauf')
    lib.elapse(50000)
    status('Gestoppt')
    print('PASS browser closed, scheduled start of LED and motor, independent end times')
    tap('me');tap('le');tap('saveProgram')
    expect(el('planMsg')).to_contain_text('ausgeschaltet')
    tap('tabWifi')
    expect(el('uploadForm')).not_to_be_visible()
    lib.pressFlash(3200)
    expect(el('uploadForm')).to_be_visible()
    el('firmware').set_input_files({'name':'test.cmu','mimeType':'application/octet-stream','buffer':b'placeholder'})
    expect(el('installUpdate')).to_be_enabled()
    lib.elapse(300500)
    expect(el('uploadForm')).not_to_be_visible()
    print('PASS OTA form only shown within 5-minute physical unlock while stopped')
    assert not errors,errors
    browser.close()
