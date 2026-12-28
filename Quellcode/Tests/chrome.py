from playwright.sync_api import sync_playwright
import os
def run(p):
 return p.chromium.launch(executable_path=os.environ.get('CHROMIUM'), args=['--disable-dev-shm-usage','--disable-gpu'])
if __name__=='__main__':
 with sync_playwright() as p:
  b=run(p)
  page=b.new_page()
  page.set_content('<p>ok</p>')
  print(page.content())
  b.close()
