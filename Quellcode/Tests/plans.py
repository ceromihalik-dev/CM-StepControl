"""Anschlusspläne im Windows-Browser, in der Vorschau und auf dem simulierten ESP."""
from pathlib import Path
from tempfile import TemporaryDirectory
from playwright.sync_api import expect

src = (Path(__file__).parent / 'phone.py').read_text()
exec(src[:src.index('with sync_playwright() as p:')])
project = Path.cwd().parent.parent
offline_plan = project / 'Anschlussplaene.html'
profiles = ('watterott', 'bigtreetech', 'uln2003')
tmc = [
    ('D1', 'STEP', 'GPIO 5'), ('D2', 'DIR', 'GPIO 4'), ('D5', 'EN', 'GPIO 14'),
    ('3V3', 'EN', '4,7 kΩ'), ('3V3', 'VIO'), ('3V3', 'MS1'), ('3V3', 'MS2'),
]
motor = {
    'watterott': tmc + [('GND', 'SPREAD'), ('M1A', 'A+'), ('M1B', 'A−'),
                        ('M2A', 'B+'), ('M2B', 'B−'), ('+12 V', 'VM')],
    'bigtreetech': tmc + [('A1', 'A+'), ('A2', 'A−'), ('B1', 'B+'), ('B2', 'B−'), ('+12 V', 'VS')],
    'uln2003': [('D1', 'IN1', 'GPIO 5'), ('D2', 'IN2', 'GPIO 4'),
                ('D5', 'IN3', 'GPIO 14'), ('D6', 'IN4', 'GPIO 12'), ('+5 V', '+ / VCC')],
}
infrared = [('D8', 'Signal', 'GPIO 15'), ('3V3', 'VCC'), ('D4', 'LED', 'GPIO 2')]
pca = [('D6', 'SDA', 'GPIO 12'), ('D7', 'SCL', 'GPIO 13'), ('D0', '/OE', 'GPIO 16'),
       ('3V3', '/OE', '2,2 kΩ'), ('3V3', 'VCC'), ('CH0', 'IN 1'), ('CH1', 'IN 2')]


def element(name):
    return page.locator('#' + name)


def check_plan(expected):
    content = element('wireContent')
    expect(content).to_be_visible()
    expect(content.locator('svg:visible').first).to_be_visible()
    # Beide Enden müssen auf derselben Leitung stehen.
    rows = content.locator('g[data-link]:visible').evaluate_all(
        'ls=>ls.map(row=>Array.from(row.querySelectorAll("text"),t=>t.textContent))')
    for pair in expected + [('GND', 'GND')]:
        assert any(tuple(row[:len(pair)]) == pair for row in rows), (pair, rows)
    assert page.evaluate('document.documentElement.scrollWidth <= window.innerWidth')
    assert element('wireRoot').evaluate('root => root.scrollWidth <= root.clientWidth + 1')
    assert content.evaluate('e => e.scrollWidth <= e.clientWidth + 1')
    assert content.evaluate('''e => Array.from(e.querySelectorAll('svg text')).every(t=>{
        const r=t.getBoundingClientRect();
        return !r.width || (r.left>=-1 && r.right<=innerWidth+1);
    })''')


def exercise(profile):
    expect(element('wireProfile')).to_have_value(profile)
    element('wireMotor').click()
    check_plan(motor[profile])
    link = element('wireContent').locator('g[data-link]:visible').first
    link.click()
    expect(link).to_have_attribute('aria-pressed', 'true')
    expect(element('wireContent').locator('.wireExplain:visible')).to_have_text(link.get_attribute('aria-label'))
    link.press('Enter')
    expect(link).to_have_attribute('aria-pressed', 'false')
    element('wireIr').click()
    check_plan(infrared)
    if profile == 'uln2003':
        expect(element('wirePca')).to_be_hidden()
    else:
        element('wirePca').click()
        check_plan(pca)


def monitor(page, controller=False):
    failures = []
    page.set_default_timeout(4500)
    page.on('pageerror', lambda e: failures.append(str(e)))
    page.on('request', lambda req: failures.append(req.url) if
            req.url.startswith(('http:', 'https:')) and
            not (controller and req.url.startswith('http://192.168.4.1/')) else None)
    if controller:
        page.route('**/*', mock)
    return failures


with sync_playwright() as pw:
    browser = run(pw)
    page = browser.new_page(offline=True)
    failures = monitor(page)
    with TemporaryDirectory() as temp:
        for i, profile in enumerate(profiles):
            # Windows öffnet eine isolierte, bytegleiche Datei mit Profil im Namen.
            local = Path(temp) / ('Anschlussplaene-' + profile + '.html')
            local.write_bytes(offline_plan.read_bytes())
            page.goto(local.as_uri())
            exercise(profile)
            page.goto(offline_plan.as_uri() + '#' + profile)
            expect(element('wireProfile')).to_have_value(profile)
            for w, h in ((320, 568), (390, 844), (1280, 800)):
                page.set_viewport_size(dict(width=w, height=h))
                exercise(profile)
    assert not failures, failures
    print('PASS offline HTML filenames and fragments, 320/390/1280 px, exact wiring by profile, SVG clicks and keyboard')
    page.close()

    for demo in (True, False):
        name = 'preview' if demo else 'Page.h + simulated ESP'
        page = browser.new_page(viewport=dict(width=360, height=740), has_touch=True, is_mobile=True, offline=demo)
        failures = monitor(page, not demo)
        page.goto((project / 'Vorschau.html').as_uri() if demo else 'http://192.168.4.1/')
        expect(element('mode')).to_have_text('Bereit')
        element('tabSettings').tap()
        expect(element('saveHardware')).to_be_disabled()
        original = page.evaluate('[data.driver,data.configured,data.ledOn,data.ledPct,data.reason]')
        previous = len(calls)
        for i in ((1, 0, 2) if demo else (0, 1, 2)):
            radio = page.locator(f'input[name=driver][value="{i}"]')
            radio.tap()
            dirty = element('saveHardware').is_enabled()
            element('openPlans').tap()
            expect(element('wireDialog')).to_be_visible()
            exercise(profiles[i])
            other = profiles[(i + 1) % 3]
            element('wireProfile').select_option(other)
            exercise(other)
            element('wireClose').tap()
            expect(element('wireDialog')).to_be_hidden()
            expect(radio).to_be_checked()
            assert element('saveHardware').is_enabled() == dirty
            assert page.evaluate('[data.driver,data.configured,data.ledOn,data.ledPct,data.reason]') == original
        assert not any(args for args, _, _ in calls[previous:]), calls[previous:]
        assert not irCalls
        print('PASS', name, 'selected and unsaved profiles, independent plan switch, no writes or motor commands')

        if demo:
            element('tabMotor').tap()
            element('endless').tap()
            element('left').tap()
            expect(element('mode')).to_have_text('Linkslauf')
            element('tabSettings').tap()
        else:
            element('openPlans').tap()
            expect(element('wireDialog')).to_be_visible()
            # Ein zweiter Bediener startet den Motor bei geöffnetem Plan.
            s = json.loads(lib.call(b'', 0))
            args = f"op=start&deg=0&wheel100=50&dir=1&free=1&restart=0&k={s['k']}&at={s['time']}"
            lib.call(args.encode(), 0)
            assert lib.code() == 200
            expect(element('mode')).to_have_text('Rechtslauf')
        expect(element('wireDialog')).to_be_hidden()
        assert element('openPlans').is_disabled() or element('openPlans').is_hidden()
        element('stop').tap()
        expect(element('mode')).to_have_text('Gestoppt')
        expect(element('openPlans')).to_be_enabled()
        print('PASS', name, 'plan gated while moving, stop button accessible')
        if not demo:
            element('openPlans').tap()
            expect(element('wireDialog')).to_be_visible()
            lost = True
            expect(element('mode')).to_have_text('Kein Kontakt')
            expect(element('wireDialog')).to_be_hidden()
            lost = False
            expect(element('mode')).to_have_text('Gestoppt')
            lib.pressFlash(12500)
            page.reload()
            element('goSettings').tap()
            element('openPlans').tap()
            expect(element('wireProfile')).to_have_value('uln2003')
            element('wireClose').tap()
            expect(page.locator('input[name=driver]:checked')).to_have_count(0)
            expect(element('saveHardware')).to_be_disabled()
            assert not json.loads(lib.call(b'', 0))['configured']
            print('PASS connection loss closes dialog, initial example preserves unconfigured state')
        assert not failures, failures
        page.close()
    browser.close()
