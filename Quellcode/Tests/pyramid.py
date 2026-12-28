"""Cross-check every setpoint against the CAD dimensions and simulated STEP edges."""
import ctypes as c
import json
from pathlib import Path

lib = c.CDLL(str(Path(__file__).with_name("motion.so").resolve()))
lib.call.restype = c.c_char_p
lib.call.argtypes = [c.c_char_p, c.c_int]
assert not lib.initDevice()

def state(ms=0):
    return json.loads(lib.call(b"", ms))

def command(body, expected=200):
    s = state()
    response = lib.call(f"{body}&k={s['k']}&at={s['time']}".encode(), 0)
    assert lib.code() == expected, (body, expected, lib.code(), response)
    return json.loads(response)

start = "op=start&free=1&restart=0&deg=0&dir="
schedule = "op=program&me=0&ms=930&mt=1120&md=127&le=0&ls=720&lt=840&ld=64&pd=1&pc=255"
for key in ["0","-1","1.25","24","27","201","256","356","9999999999999999",""]:
    command(f"{start}1&wheel100={key}", 400)
    command(f"{schedule}&plan100={key}", 400)
command(f"{start}1&wheel100=50&rpm=2", 400)
command(f"{schedule}&plan100=50&pr=2", 400)
print("PASS invalid, off-grid, overflow and conflicting legacy/new inputs rejected")

def measure(rpm100):
    s0 = state(4000)  # allow for start or change of speed
    s1 = state(60000)
    assert s1["reason"] == 1 and s1["wheel100"] == rpm100
    # Round STEP period to whole microseconds as in the firmware.
    req = rpm100 / 100
    motor = req * 118.3 / 29.6
    period = round(60e6 / 3200 / motor)
    count = s1["done"] - s0["done"]
    assert abs(count - 60e6/period) < 1, (rpm100, count, 60e6/period)
    err = abs(60e6 / period / 3200 * 29.6 / 118.3 - req)
    assert err < .0005, (rpm100, period, err)
    return period, err, count

errors = []
print("Pyramid rpm   Motor rpm   STEP us   Forward steps/min   Reverse steps/min")
for n in range(25,201,5):
    counts = []
    for direction in (1, -1):
        m = command(f"{start}{direction}&wheel100={n}")
        assert m["dir"] == direction and m["wheel100"] == n
        period, err, count = measure(n)
        errors.append(err)
        counts.append(count)
        command("op=stop")
    p = 225 - n
    assert command(f"{schedule}&plan100={p}")["plan100"] == p
    lib.reboot(0)
    r = state()
    assert r["wheel100"] == n and r["plan100"] == p and r["reason"] != 1
    print(f"{n/100:11.2f} {n/100*118.3/29.6:11.5f} {period:9} {counts[0]:19} {counts[1]:19}")
print(f"PASS all 36 speeds both ways, one minute each after ramp, max timer rounding error {max(errors):.7f} rpm")
print("PASS all 36 manual and schedule speeds survive a power cycle independently")
command(f"{start}1&wheel100=200")
for n in (200, 25, 135, 80):
    command(f"op=speed&wheel100={n}")
    measure(n)
command("op=stop")
print("PASS direct speed changes in both directions while moving")
for old in range(1,9):
    assert command(f"{start}1&rpm={old}")["wheel100"] == old * 25
    command("op=stop")
    assert command(f"{schedule}&pr={old}")["plan100"] == old * 25
print("PASS legacy manual and schedule requests 1..8 convert to 0.25..2.00 rpm")
