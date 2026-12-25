"""Erzeugt zwei kleine Testsegmente und prüft das CMU-Werkzeug."""
from pathlib import Path
import sys
import struct
import hashlib
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import make_update as cmu


def part(blocks):
    src = bytearray([0xe9,len(blocks),2,0x40,0,0,0,0])
    check = 0xef
    for block in blocks:
        src += struct.pack('<II', 0x40100000, len(block)) + block
        for b in block:
            check ^= b
    return src + bytes((-len(src)-1)%16) + bytes([check])


def set_crc(src):
    src[0x1010:0x1018] = bytes(8)
    struct.pack_into('<II',src,0x1010,len(src),cmu.crc8266(src))


src = part([bytes(24),bytes(20)]).ljust(4096,b'\xaa')
src += part([bytes(5679)+cmu.MARKER,bytes(19),bytes(63),bytes(24),bytes(16)])
set_crc(src)
wrapped = cmu.wrap(src)
assert wrapped[48:]==src and hashlib.sha256(src).digest()==wrapped[16:48]
for index in (0,1,2,3,4096,0x1010,0x1016,src.find(cmu.MARKER),len(src)-1,4099):
    bad=src.copy()
    bad[index]^=1
    if index>0x1018:
        set_crc(bad)
    try: cmu.wrap(bad)
    except ValueError: pass
    else: raise AssertionError(index)
Path(sys.argv[1]).write_bytes(wrapped)
print('PASS CMU generator, board/marker, CRC and segment checks, identical payload')
