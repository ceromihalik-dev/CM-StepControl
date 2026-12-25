from playwright.sync_api import sync_playwright
from pathlib import Path
def run(p):
 return p.chromium.launch(executable_path=str(Path(__file__).parent/'chrome-headless-shell-linux64/chrome-headless-shell'), args=['--no-sandbox','--disable-dev-shm-usage','--disable-gpu'])
if __name__=='__main__':
 with sync_playwright() as p:
  b=run(p)
  page=b.new_page()
  page.set_content('<p>ok</p>')
  print(page.content())
  b.close()
