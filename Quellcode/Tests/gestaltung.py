from pathlib import Path
from chrome import run,sync_playwright
from playwright.sync_api import expect
base=Path(__file__).resolve().parent
preview=base.parent/'Vorschau.html'
if not preview.is_file():preview=base.parent.parent/preview.name
with sync_playwright() as pw:
 b=run(pw)
 p=b.new_page(viewport={'width':390,'height':844},has_touch=True,is_mobile=True,offline=True)
 p.set_default_timeout(3900)
 errs=[];p.on('pageerror',lambda e: errs.append(str(e)))
 p.goto(preview.as_uri())
 p.locator('#tabMotor').tap()
 expect(p.locator('#mode')).to_have_text('Bereit')
 for w,h in [(320,568),(360,640),(375,667),(390,844),(412,920),(1280,800)]:
  p.set_viewport_size(dict(width=w,height=h));p.wait_for_timeout(60)
  assert p.evaluate('document.documentElement.scrollWidth <= window.innerWidth')
  rect=p.locator('#stop').bounding_box();right=p.locator('#right').bounding_box()
  assert rect['y']+rect['height']<=h and rect['y']>=right['y']+right['height']-1
  assert p.evaluate("!document.querySelector('header').innerText.includes('CM StepControl')")
 print('PASS 6 viewports, motor buttons and stop do not overlap')
 p.set_viewport_size(dict(width=390,height=844))
 r=p.locator('#rpm').bounding_box()
 for v in range(25,201,5):
  x=round(r['x']+14+(r['width']-28)*(v-25)/175)
  p.touchscreen.tap(x,int(r['y']+r['height']/2))
  expect(p.locator('#num')).to_have_text(f'{v/100:.2f}'.replace('.',','));ball=p.locator('#controller .ball').bounding_box()
  assert abs(ball['x']+14-x)<1.5
 print('PASS 36 speed positions and thumb alignment by touch')
 p.locator('#endless').tap()
 for button,sign in [('left',-1),('right',1)]:
  p.locator('#'+button).tap()
  p.wait_for_function('m=>parseFloat(document.getElementById("axis").style.transform.slice(7))*m>5',arg=sign,timeout=2100)
  p.wait_for_timeout(500)
  assert p.evaluate("""()=>{const a=document.querySelector('#axis').getScreenCTM(),c=document.querySelector('.dial svg').getScreenCTM();return Math.abs(a.e-(100*c.a+c.e))<.2 && Math.abs(a.f-(32*c.d+c.f))<.2}""")
  p.locator('#stop').tap();expect(p.locator('#mode')).to_have_text('Gestoppt');p.wait_for_timeout(440)
  angle=p.locator('#axis').evaluate("e=>getComputedStyle(e).transform");p.wait_for_timeout(650)
  assert angle==p.locator('#axis').evaluate("e=>getComputedStyle(e).transform")
 print('PASS blade movement follows both directions around fixed hub, stops with motor')
 assert not errs,errs
 b.close()
