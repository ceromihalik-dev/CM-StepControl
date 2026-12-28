"""Echter Motor-Dialog gegen den C++-Controller mit simulierter Stromrückkehr."""
import ctypes
import json
from pathlib import Path
from urllib.parse import parse_qs

from chrome import run, sync_playwright
from playwright.sync_api import expect

base = Path(__file__).resolve().parent
lib = ctypes.CDLL(str(base / 'motion.so'))
lib.call.restype = ctypes.c_char_p
lib.call.argtypes = [ctypes.c_char_p, ctypes.c_int]
for fn in [lib.reboot, lib.elapse]:
    fn.restype = None
    fn.argtypes = [ctypes.c_int]
assert lib.initDevice() == 0
html = (base.parent / 'CM_StepControl/Page.h').read_text().split('CMWEB(')[1].split(')CMWEB')[0]
url = 'http://192.168.4.1/'
posts, dialogs, errors = [], [], []
accept = False


def mock(route):
    req = route.request
    if req.url == url:
        route.fulfill(status=200, body=html, content_type='text/html; charset=utf-8')
    elif req.url == url + 'api':
        body = req.post_data or ''
        if req.method == 'POST':
            assert req.headers.get('x-step') == '1'
            posts.append(parse_qs(body))
        # Die Simulationszeit läuft nur durch elapse, unabhängig vom Browser.
        result = lib.call(body.encode(), 0)
        route.fulfill(status=lib.code(), body=result, content_type='application/json')
    else:
        route.fulfill(status=404, body='')


def state():
    return json.loads(lib.call(b'', 0))


def confirm(dialog):
    dialogs.append(dialog.message)
    if accept:
        dialog.accept()
    else:
        dialog.dismiss()


with sync_playwright() as pw:
    browser = run(pw)
    page = browser.new_page(viewport={'width': 360, 'height': 800},
                            has_touch=True, is_mobile=True)
    page.set_default_timeout(5000)
    page.on('pageerror', lambda e: errors.append(str(e)))
    page.on('dialog', confirm)
    page.route('**/*', mock)

    def el(name):
        return page.locator('#' + name)

    def tap(name):
        el(name).tap()

    def diagnostic(reason, armed, result, text):
        s = state()
        assert (s['bootReason'], s['bootArmed'], s['resumeResult']) == (reason, armed, result), s
        tap('tabSettings')
        box = el('bootInfo')
        expect(box).to_be_visible()
        for field in ('bootReason', 'bootArmed', 'resumeResult'):
            expect(el(field)).to_be_visible()
        expect(el('bootReason')).to_contain_text('Externer Reset' if reason == 6 else 'Kaltstart')
        expect(el('bootArmed')).to_have_text('Vorhanden' if armed else 'Keiner')
        expect(el('resumeResult')).to_contain_text(text)
        assert page.evaluate('document.documentElement.scrollWidth <= window.innerWidth')
        tap('tabMotor')

    page.goto(url)
    expect(el('mode')).to_have_text('Bereit')
    diagnostic(0, 0, 0, 'Kein Wiederanlauf angefordert')
    assert not state()['armed']
    tap('free')
    tap('restart')
    tap('endless')
    expect(el('restart')).to_be_checked()
    assert not posts and not state()['armed']
    tap('right')
    assert len(dialogs) == 1 and not posts and not state()['armed']
    accept = True
    tap('right')
    expect(el('mode')).to_have_text('Rechtslauf')
    expect(el('restart')).to_be_checked()
    assert len(dialogs) == 2 and len(posts) == 1
    assert [posts[0][k][0] for k in ('op', 'free', 'restart', 'deg')] == ['start', '1', '1', '0']
    assert state()['armed'] and state()['free']
    page.evaluate("window.dispatchEvent(new Event('pagehide'))")
    lib.elapse(3000)
    assert state()['armed'] and state()['reason'] == 1 and state()['done'] > 0
    print('PASS restart selection survives mode change, confirmation required, pagehide keeps autonomous operation')

    lib.reboot(0)
    page.reload()
    expect(el('mode')).to_contain_text('Start in')
    diagnostic(0, 1, 1, 'Countdown läuft')
    lib.elapse(9999)
    assert state()['reason'] == 5 and not state()['done']
    lib.elapse(1)
    assert state()['reason'] == 1 and state()['armed']
    lib.elapse(1200)
    expect(el('mode')).to_have_text('Rechtslauf')
    diagnostic(0, 1, 2, 'Motor angesteuert')
    assert state()['done'] > 0
    assert len(posts) == 1
    print('PASS cold boot countdown, no early STEP, autonomous restart without another browser command')

    tap('stop')
    expect(el('mode')).to_have_text('Gestoppt')
    expect(el('restart')).not_to_be_checked()
    assert not state()['armed']
    lib.reboot(0)
    page.reload()
    expect(el('mode')).to_have_text('Bereit')
    expect(el('restart')).not_to_be_checked()
    lib.elapse(12000)
    assert not state()['armed'] and not state()['done']
    diagnostic(0, 0, 0, 'Kein Wiederanlauf angefordert')
    # Nach dem Zeitsprung den nächsten API-Abruf abwarten. Der ESP lehnt
    # absichtlich alle Startbefehle mit Zeitstempel älter als 2,5 s ab.
    page.wait_for_function('data && data.time >= 12000')
    print('PASS deliberate Stop clears restart selection and persists through power cycle')

    tap('restart')
    tap('right')
    expect(el('mode')).to_have_text('Rechtslauf')
    assert state()['armed']
    lib.reboot(6)
    page.reload()
    expect(el('mode')).to_have_text('Gestoppt')
    expect(el('restart')).not_to_be_checked()
    diagnostic(6, 1, 3, 'Gesperrt, kein Kaltstart')
    lib.elapse(12000)
    assert not state()['armed'] and not state()['done']
    lib.reboot(0)
    page.reload()
    expect(el('mode')).to_have_text('Bereit')
    lib.elapse(12000)
    assert not state()['armed'] and not state()['done']
    diagnostic(0, 0, 0, 'Kein Wiederanlauf angefordert')
    assert not errors, errors
    print('PASS external reset blocks automatic operation, visible diagnostic, no stale restart on next cold boot')
    page.wait_for_function('data && data.time >= 12000')
    tap('restart')
    expect(el('extraResume')).to_be_visible()
    expect(el('extraResume')).not_to_be_checked()
    tap('extraResume')
    count=len(dialogs)
    tap('right')
    expect(el('mode')).to_have_text('Rechtslauf')
    assert len(dialogs)==count+2 and state()['extraResume']
    lib.clearRtcForTest.restype=None
    lib.clearRtcForTest()
    lib.reboot(6)
    page.reload()
    diagnostic(6,1,1,'Countdown läuft')
    lib.elapse(10000)
    expect(el('mode')).to_have_text('Rechtslauf')
    diagnostic(6,1,2,'Motor angesteuert')
    lib.reboot(6)
    page.reload()
    diagnostic(6,1,3,'Gesperrt, kein Kaltstart')
    assert not state()['armed'] and not errors
    print('PASS explicit extra confirmation, external reset after RTC loss, countdown, subsequent retained reset blocked')
    browser.close()
