"""Verpackt das unveränderte ESP8266-Bild in eine CMU-Datei für den lokalen Upload."""
import argparse
from hashlib import sha256
from pathlib import Path
import struct

MARKER = b'CM-StepControl:NodeMCU:4M:OTA1:TMC2209\0D7-PROFILES'
MAGIC = b'CM4OTA1\0'
HEADER = struct.Struct('<8sII32s')


def crc8266(data):
    state = 0xffffffff
    for octet in data:
        state ^= octet << 24
        for _ in range(8):
            state = ((state << 1) ^ (0x04c11db7 if state & 0x80000000 else 0)) & 0xffffffff
    return state


def wrap(data):
    size = len(data)
    if not 8192 <= size <= 1024*1024 or size % 16:
        raise ValueError('Firmwaregröße für dieses Board ungeeignet')
    if data[:4] != bytes.fromhex('e9020240') or data[4096:4100] != bytes.fromhex('e9050240'):
        raise ValueError('Firmware für ESP8266 mit DIO, 4 MB, 40 MHz erforderlich')
    marker = data.find(MARKER, 0x1018)
    if marker == -1:
        raise ValueError('Projektkennung fehlt. Keine passende StepControl-Firmware')
    length, crc = struct.unpack_from('<II', data, 0x1010)
    # Der Core fügt Länge und CRC nach den beiden Segmentprüfsummen ein.
    clear = data[:0x1010] + bytes(8) + data[0x1018:]
    if length != size or crc8266(clear) != crc:
        raise ValueError('Länge oder ESP8266-CRC falsch')
    for offset, limit in [(0, 4096), (4096, size)]:
        pos = offset + 8
        check = 0xef
        for _ in range(clear[offset+1]):
            if pos + 8 > limit:
                raise ValueError('Segmentkopf abgeschnitten')
            count = struct.unpack_from('<I', clear, pos+4)[0]
            pos += 8
            if pos + count > limit:
                raise ValueError('Segment abgeschnitten')
            for octet in clear[pos:pos+count]:
                check ^= octet
            pos += count
        end = pos | 15
        if end >= limit or clear[end] != check or (offset == 4096 and end+1 != size):
            raise ValueError('Segmentgröße oder Prüfsumme falsch')
    return HEADER.pack(MAGIC, size, marker, sha256(data).digest()) + data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('bin', type=Path)
    parser.add_argument('cmu', type=Path)
    args = parser.parse_args()
    if args.cmu.suffix != '.cmu' or args.bin.resolve() == args.cmu.resolve():
        parser.error('Eine separate .cmu-Zieldatei angeben')
    try:
        packed = wrap(args.bin.read_bytes())
        args.cmu.write_bytes(packed)
    except (ValueError, OSError) as exc:
        parser.error(str(exc))
    print(f'{args.cmu.name}   {len(packed)} Byte   SHA-256 {sha256(packed).hexdigest()}')


if __name__ == '__main__':
    main()
