"""Erzeuge oder prüfe updates/latest.json für das Web-Update und das USB-Setup."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct
from make_update import wrap
from embed_plans import embed

ROOT = Path(__file__).resolve().parents[1]
TARGET = 'CM-StepControl-ESP8266-4M-D7'
BASE = 'https://raw.githubusercontent.com/ceromihalik-dev/CM-StepControl/main/'
TOOL_HASH = '069db0f1e4d8f929f36d0f60243499eb670626c03a686376728998aaaad2f664'


def digest(data):
    return hashlib.sha256(data).hexdigest()


def describe(name, data):
    return dict(file=name, size=len(data), sha256=digest(data))


def make_manifest(root, version, notes):
    if not isinstance(version, str) or not re.fullmatch(r'(?:0|[1-9][0-9]{0,7})(?:\.(?:0|[1-9][0-9]{0,7})){2}', version):
        raise ValueError('Stabile Versionsnummer angeben, zum Beispiel 1.10.0')
    if not isinstance(notes, str) or not 1 <= len(notes) <= 500 or not notes.isprintable() or '\ufffd' in notes:
        raise ValueError('Änderungshinweis mit 1 bis 500 druckbaren Zeichen angeben')
    stem = 'CM-StepControl-' + version
    cmu_name, exe_name = stem + '.cmu', stem + '-Setup.exe'
    fw = (root / 'CM_StepControl.bin').read_bytes()
    cmu = (root / cmu_name).read_bytes()
    if wrap(fw) != cmu:
        raise ValueError('CMU und BIN passen nicht zusammen')
    for s in (f'CM StepControl {version} ', f'"fw":"{version}"', f'id="currentFw">{version}<',
              BASE, TARGET, 'updates/latest.json'):
        if s.encode() not in fw:
            raise ValueError('Firmware enthält nicht die erwartete Kennung ' + s)
    exe = (root / exe_name).read_bytes()
    if not 1024**2 <= len(exe) <= 32*1024**2 or not exe.startswith(b'MZ'):
        raise ValueError('Setup-Größe oder Dateiformat ungeeignet')
    pe = struct.unpack_from('<I', exe, 60)[0]
    if exe[pe:pe+6] != b'PE\x00\x00\x64\x86':
        raise ValueError('Windows-Setup für x64 erforderlich')
    for s in (f'name="CM.StepControl.Setup" processorArchitecture="amd64" type="win32" version="{version}.0"',
              digest(fw), TOOL_HASH, BASE, TARGET, 'updates/latest.json'):
        if s.encode() not in exe:
            raise ValueError('Setup enthält nicht die erwartete Kennung ' + s)
    if exe.count(fw) != 1:
        raise ValueError('Setup muss genau einmal die zugehörige Firmware enthalten')
    plans = (root / 'Anschlussplaene.html').read_bytes()
    if exe.count(plans)!=1 or digest(plans).encode() not in exe:
        raise ValueError('Setup enthält nicht die aktuellen Anschlusspläne')
    for f in (root / 'Quellcode/CM_StepControl/Page.h', root / 'Vorschau.html'):
        original=f.read_text('utf-8')
        if original != embed(original, plans.decode('utf-8')):
            raise ValueError(f.name+' enthält veraltete Anschlusspläne')
        if f.name=='Page.h':
            html=original.partition('R"CMWEB(')[2].partition(')CMWEB"')[0].encode()
            if not html or html not in fw:
                raise ValueError('Firmware enthält nicht die geprüfte Weboberfläche')
    tool = root / 'tools' / 'esptool.exe'
    if tool.exists():
        tooldata = tool.read_bytes()
        if digest(tooldata) != TOOL_HASH or exe.count(tooldata) != 1:
            raise ValueError('Eingebettetes esptool stimmt nicht mit dem Original überein')
    doc = dict(schema=1, version=version, target=TARGET, notes=notes,
               cmu=describe(cmu_name, cmu), setup=describe(exe_name, exe))
    return (json.dumps(doc, ensure_ascii=False, indent=2) + '\n').encode()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true', help='Vorhandene Versionsdatei ohne Änderung prüfen')
    parser.add_argument('--version', help='Version von Firmware und Setup')
    parser.add_argument('--notes', help='Änderungshinweis für beide Oberflächen')
    args = parser.parse_args()
    path = ROOT / 'updates/latest.json'
    try:
        if args.check:
            raw = path.read_bytes()
            if len(raw) > 16384:
                raise ValueError('Versionsdatei zu groß')
            doc = json.loads(raw)
            if not isinstance(doc, dict):
                raise ValueError('Ungültige Versionsdatei')
            ver = doc.get('version')
            if args.version is not None and ver != args.version:
                raise ValueError('Unerwartete Version')
            if args.notes is not None and doc.get('notes') != args.notes:
                raise ValueError('Abweichender Änderungshinweis')
            if raw != make_manifest(ROOT, ver, doc.get('notes')):
                raise ValueError('Versionsdatei stimmt nicht mit den Paketen überein')
            print('OK', ver, 'BIN, CMU, Windows-Setup und updates/latest.json')
        else:
            result = make_manifest(ROOT, args.version, args.notes)
            path.parent.mkdir(exist_ok=True)
            pending = path.with_suffix('.json.tmp')
            pending.write_bytes(result)
            pending.replace(path)
            print(result.decode(), end='')
    except (OSError, ValueError) as exc:
        parser.error(str(exc))


if __name__ == '__main__':
    main()
