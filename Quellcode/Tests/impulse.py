"""Simulate short GPIO0 readings exactly as seen in the ESP8266 control loop."""
import ctypes as c,json,sys
from pathlib import Path
lib=c.CDLL(str(Path(sys.argv[1]).resolve()))
lib.call.restype=c.c_char_p
lib.initDevice()
def post(s='',dt=0):
 return json.loads(lib.call(s.encode(),dt))
for dt in [1600,3450,4150]:
 state=post()
 assert post(f'op=start&k={state["k"]}&at={state["time"]}&rpm=5&deg=0&free=1&dir=1&restart=0')['reason']==1
 post('',dt)
 pin=c.c_uint32.in_dll(lib,'GPI')
 pin.value=0
 post('',1)
 pin.value=1
 s=post('',10)
 print('1.25 pyramid rpm, continuous, autonomous, 1 ms low at',dt,'ms, angle', round(s['done']*360/3200),'deg, reason', s['reason'], 'rejected',s.get('glitches','-'))
 if 'glitches' in s: assert s['reason']==1
 else: assert s['reason']==6
 post('op=stop')
