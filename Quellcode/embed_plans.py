"""Synchronisiert die eigenständigen Anschlusspläne mit Firmware und Offline-Vorschau."""
from pathlib import Path
import argparse

BASE = Path(__file__).resolve().parents[1]


def between(s, start, end):
    return s.split(start, 1)[1].split(end, 1)[0]


def embed(target, plan):
    css = between(plan,'<style id="wireStyle">','</style>')
    body = '<div id="wireRoot">' + between(plan,'<div id="wireRoot">','<script id="wireScript">').rstrip()
    js = between(plan,'<script id="wireScript">','</script>')
    if ')CMWEB"' in plan:
        raise ValueError('Ungültiger C++-Rohstring')
    for section, text, html in [('STYLE',css,False), ('BODY',body,True), ('SCRIPT',js,False)]:
        def mark(kind):
            prefix, suffix = ('<!--','-->') if html else ('/*','*/')
            return prefix+kind+'_WIRE_'+section+suffix
        start, end = mark('BEGIN'), mark('END')
        if target.count(start)!=1 or target.count(end)!=1:
            raise ValueError('Markierungen fehlen für '+section)
        pre, _, post = target.partition(start)
        tail = post.partition(end)[2]
        target = pre+start+'\n'+text.strip()+'\n'+end+tail
    return target


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check',action='store_true')
    args=parser.parse_args()
    plan=(BASE/'Anschlussplaene.html').read_text('utf-8')
    for f in (BASE/'Quellcode/CM_StepControl/Page.h', BASE/'Vorschau.html'):
        original=f.read_text('utf-8')
        result=embed(original,plan)
        if args.check:
            if original!=result:
                parser.error(f.name+' enthält einen veralteten Anschlussplan')
        else:
            f.write_bytes(result.encode('utf-8'))
        print('OK',f.name)


if __name__=='__main__':
    main()
