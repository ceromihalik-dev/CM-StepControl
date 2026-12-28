"""Dauerlauf mit 1,25 U/min. Echtes Web-UI und Firmware, simulierte Zeit und Pins."""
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

    page = open_page()
    page.wait_for_timeout(350)
    assert len(pending) == 1 and not calls
    for name in ['endless', 'relative', 'left', 'right', 'degrees', 'rpm', 'free', 'restart']:
        assert page.locator('#'+name).is_disabled(), name
    assert page.locator('[data-angle]:enabled').count() == 0
    answer(pending.pop())
    status('Bereit')
    print('PASS initial motor controls disabled until first response')

    tap('endless')
    tap('free')
    page.locator('#rpm').evaluate("""e => {
        e.value = 1.25;
        e.dispatchEvent(new Event('input'));
        e.dispatchEvent(new Event('change'));
    }""")
    tap('stop')
    status('Gestoppt')
    expect(page.locator('#endless')).to_have_attribute('aria-pressed', 'true')
    expect(page.locator('#rpm')).to_have_value('1.25')
    expect(page.locator('#free')).to_be_checked()
    expect(page.locator('#restart')).not_to_be_checked()
    tap('right')
    status('Rechtslauf')
    start, state, code = next(row for row in calls if row[0].get('op') == 'start')
    assert code == 200 and state['total'] == 0
    assert [start[k] for k in ['dir', 'wheel100', 'deg', 'free', 'restart']] == ['1', '125', '0', '1', '0']
    print('PASS Dauerlauf, 1,25 U/min, free=1, restart=0 retained through idle Stop')

    page.close()
    for ms in [1, 2, 5, 8, 10]:
        lib.elapse(650)
        lib.pressFlash(ms)
    lib.elapse(30000)
    page = open_page()
    status('Rechtslauf')
    state = calls[-1][1]
    assert state['done'] > 6400 and state['total'] == 0 and state['glitches'] > 0
    assert state['free'] and not state['armed'] and not state['flash'] and state['wheel100'] == 125
    page.screenshot(path='Dauerlauf.png', full_page=True)
    print('PASS closed browser, short GPIO0 inputs, still running after', state['done'], 'STEP edges, rejected', state['glitches'])

    lib.pressFlash(120)
    status('Lokal gestoppt')
    expect(page.locator('#notice')).to_contain_text('FLASH')
    halted = calls[-1][1]
    assert halted['reason'] == 6 and halted['done'] > state['done']
    page.screenshot(path='Lokal-gestoppt.png', full_page=True)
    lib.elapse(3000)
    assert json.loads(lib.call(b'', 0))['done'] == halted['done']
    print('PASS FLASH press for 120 ms stops and shows reason 6')

    # Nach dem Zeitsprung den Status auffrischen, dann echten Winkelauftrag starten.
    page.reload()
    status('Lokal gestoppt')
    tap('relative')
    page.locator('[data-angle="90"]').tap()
    tap('right')
    status('Rechtslauf')
    lib.elapse(5000)
    status('Fahrt beendet')
    angle = calls[-1][1]
    assert angle['reason'] == 2 and angle['done'] == angle['total'] == 800
    assert not errors, errors
    assert all(c == 200 for _, _, c in calls)
    print('PASS 90 degrees still stop at 800 STEP edges, reason 2. No browser errors.')
    browser.close()
