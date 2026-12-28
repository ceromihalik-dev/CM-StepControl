"""Prüft das entpackte Projekt gegen das für GitHub bestimmte Komplettpaket."""
from pathlib import Path
import hashlib
import json
import re
import sys
import zipfile

root = Path(__file__).resolve().parents[1]
def check():
    manifest = (root / 'updates/latest.json').read_bytes()
    doc = json.loads(manifest)
    version = doc['version']
    if not re.fullmatch(r'\d+\.\d+\.\d+',version):
        raise ValueError('Versionsnummer')
    stem = 'CM-StepControl-' + version
    archive = root / (stem + '-Komplettpaket.zip')
    required = {'CM_StepControl.bin', stem+'.cmu', stem+'-Setup.exe',
                stem+'-Anschlussplaene.pdf', stem+'-Kurzanleitung.pdf',
                'updates/latest.json','Vorschau.html','Anschlussplaene.html',
                'Quellcode/CM_StepControl/CM_StepControl.ino',
                'Quellcode/CM_StepControl/Page.h', 'Quellcode/Tests/test.sh',
                'Quellcode/Einzelsetup/README.md','Pruefbericht.txt',
                '00-Start.txt','Aenderungen.txt'}
    with zipfile.ZipFile(archive) as z:
        prefix = stem+'/'
        sums = z.read(prefix+'SHA256.txt').decode('utf-8-sig').splitlines()
        files = {line[66:]:line[:64] for line in sums}
        expected = {prefix+name for name in files} | {prefix+'SHA256.txt'}
        if len(files)!=len(sums) or len(z.namelist())!=len(expected) or set(z.namelist())!=expected:
            raise ValueError('Archiv und Prüfliste weichen voneinander ab')
        if not required.issubset(files) or 'tools/esptool.exe' not in files or not any(re.fullmatch(r'Quellcode/esptool-[\d.]+-source.zip',f) for f in files):
            raise ValueError('Unvollständiges Paket')
        for name, digest in files.items():
            if '..' in name.split('/') or '\\' in name or ':' in name or name.startswith('/') or name.lower().endswith(('flash.bin','-komplettpaket.zip','.env','.pem','.key')):
                raise ValueError(name)
            content = z.read(prefix+name)
            if hashlib.sha256(content).hexdigest()!=digest or (name in required and content!=(root/name).read_bytes()):
                raise ValueError('Abweichung bei '+name)
        for key in ['cmu','setup']:
            if files[doc[key]['file']]!=doc[key]['sha256']:
                raise ValueError(key)
    digest = hashlib.sha256(archive.read_bytes()).hexdigest()
    if archive.name not in (root/'README.md').read_text(encoding='utf-8') or digest+'  '+archive.name not in (root/'SHA256.txt').read_text(encoding='utf-8').splitlines():
        raise ValueError('Downloadlink oder Prüfsumme fehlt')
    print('OK', archive.name, digest)

if __name__ == '__main__':
    try:
        check()
    except (OSError,ValueError,KeyError,zipfile.BadZipFile) as exc:
        sys.exit('Paketprüfung fehlgeschlagen: '+str(exc))
