"""Offline editor for CZH1 / UIH1. Python 3.10+, standard library only."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct
import sys
import zlib

SUB = b'CZH1'
UI = b'UIH1'
FIELDS = {SUB: ('text', 'zena', 'muz'), UI: ('text',)}
CONTROL = re.compile(r'~[^~\r\n]*~|~|</?[bBiI]>|%(?:\d+\$)?[-+#0]?[\d.]*[diuxXfs%]|%|\{[^{}]*\}|(?:https?://|www\.)[^\s~]+|(?<!\w)@[\w.]+|#[\w_]+|[\t\r\n]')
BAD = re.compile(r'[\0-\x08\x0b\x0c\x0e-\x1f\x7f\ufffd]')

def check(condition, message):
    if not condition:
        raise ValueError(message)

def valid(text, magic):
    check(isinstance(text, str) and text.strip() and not BAD.search(text), 'Prázdný nebo poškozený text')
    check(len(text.encode()) <= (5000 if magic == SUB else 32768), 'Příliš dlouhý řetězec')

def read(path):
    path = Path(path)
    check(16 <= path.stat().st_size <= 256 * 1024**2, 'Neplatná velikost souboru')
    data = path.read_bytes()
    magic, n = struct.unpack_from('<4sI', data)
    check(magic in FIELDS, 'Neznámý formát. Použij CSB z veřejného vydání.')
    is_sub = magic == SUB
    start = 20 if is_sub else 16
    ns = struct.unpack_from('<I', data, 8)[0] if is_sub else 0
    size, crc = struct.unpack_from('<II', data, start-8)
    width = 16 if is_sub else 12
    first = start + 8*ns
    check(0 < n <= (2_000_000 if is_sub else 500_000) and ns <= 65536, 'Neplatný počet záznamů')
    check(len(data) == first + width*n + size and size >= 33, 'Porušená délka souboru')
    check(zlib.crc32(data[start:]) == crc, 'Nesouhlasí kontrolní součet CRC32')
    speakers = {}
    last_id = -1
    for h, gender in struct.iter_unpack('<II', data[start:first]):
        check(h > last_id and gender in (1, 2), 'Neplatná tabulka mluvčích')
        speakers[h] = gender
        last_id = h
    pool = data[-size:]
    check(pool[-1] == 0, 'Chybí ukončení textu')
    def string(pos):
        check(0 <= pos < size, 'Chybná pozice textu')
        value = pool[pos:pool.index(0, pos)].decode()
        valid(value, magic)
        return value
    items = {}
    prev = ''
    fmt = '<4I' if is_sub else '<3I'
    for row in struct.iter_unpack(fmt, data[first:-size]):
        pos = row[0 if is_sub else 1]
        check(pos+32 <= size, 'Chybná pozice klíče')
        key = ('' if is_sub else f'{row[0]:08X}:') + pool[pos:pos+32].hex()
        check(prev < key, 'Neplatné řazení nebo duplicitní klíč')
        prev = key
        items[key] = tuple(string(i) for i in row[1 if is_sub else 2:])
    return magic, speakers, items

def encode(magic, speakers, items):
    sub = magic == SUB
    payload, pool = bytearray(), bytearray()
    for h, gender in sorted(speakers.items()):
        payload.extend(struct.pack('<II', h, gender))
    for key in sorted(items):
        texts = items[key]
        check(len(texts)==len(FIELDS[magic]), 'Chybný počet variant')
        prefix, _, sha = key.rpartition(':')
        check(bool(re.fullmatch('[0-9a-f]{64}', sha)), 'Chybný otisk')
        check((not prefix) if sub else re.fullmatch('[A-F0-9]{8}', prefix), 'Chybné ID')
        pos = len(pool)
        pool.extend(bytes.fromhex(sha))
        offsets = {}
        for text in texts:
            valid(text, magic)
            if text not in offsets:
                offsets[text] = len(pool)
                pool.extend(text.encode()+b'\0')
        positions = [offsets[x] for x in texts]
        if sub:
            payload.extend(struct.pack('<4I',pos,*positions))
        else:
            payload.extend(struct.pack('<3I',int(prefix,16),pos,*positions))
    payload.extend(pool)
    header = struct.pack('<4sI', magic, len(items))
    if sub:
        header += struct.pack('<I',len(speakers))
    return header + struct.pack('<II',len(pool),zlib.crc32(payload)) + payload

def revision(path, magic, items):
    edits = {}
    fields = FIELDS[magic]
    with Path(path).open(encoding='utf-8-sig') as f:
        for i, line in enumerate(f, 1):
            if not line.strip():
                continue
            r = json.loads(line)
            check(isinstance(r,dict) and set(r)=={'id',*fields}, f'Řádek {i} má nesprávná pole')
            key = r['id']
            check(key in items and key not in edits, f'Řádek {i} má neznámé nebo opakované ID')
            new = tuple(r[name] for name in fields)
            for before, after in zip(items[key],new):
                valid(after,magic)
                check(CONTROL.findall(before)==CONTROL.findall(after), f'Řádek {i} mění značky nebo odkazy')
                check(re.findall(r'\d+',before)==re.findall(r'\d+',after), f'Řádek {i} mění číslice')
            edits[key] = new
    check(edits,'Soubor oprav je prázdný')
    return edits

def scene_items(items, label):
    """Keep the original order of a candidate sequence when exporting edits."""
    label = label.upper()
    check(re.fullmatch('[0-9A-F]{8}', label), 'Zadej osm znaků ID repliky.')
    index = Path(__file__).with_name('sceny.tsv')
    with index.open(encoding='ascii') as f:
        chosen = next((line.split() for line in f if label in line), None)
    check(chosen and label in chosen, 'Toto ID nemá známou skupinu. Použij --id.')
    wanted = dict.fromkeys(chosen)
    for key in items:
        code = key[:8]
        if code in wanted:
            check(wanted[code] is None, 'Nejednoznačné ID. Použij --id.')
            wanted[code] = key
    check(all(wanted.values()), 'Slovník neodpovídá seznamu scén. Použij DialogyCZ.csb ze stejné verze.')
    return ((k, items[k]) for k in wanted.values())

def main():
    parser = argparse.ArgumentParser(description='Kontrola a úpravy českého slovníku bez přístupu ke hře nebo síti.')
    cmd = parser.add_subparsers(dest='operation',required=True)
    for op in ('overit','vypsat','upravit'):
        sub = cmd.add_parser(op)
        sub.add_argument('slovnik', type=Path)
        if op=='vypsat':
            group=sub.add_mutually_exclusive_group(required=True)
            group.add_argument('--text',help='Část českého textu')
            group.add_argument('--id',help='Začátek ID, u rozhraní např. EB2C3A0A')
            group.add_argument('--scena',help='Související repliky v DialogyCZ.csb podle osmimístného ID')
            group.add_argument('--original',help='Přesný anglický řetězec včetně mezer a značek')
            group.add_argument('--vse',action='store_true')
            sub.add_argument('--ven',type=Path,required=True,help='Nový soubor JSONL')
        if op=='upravit':
            sub.add_argument('opravy',type=Path)
            sub.add_argument('--ven',type=Path,required=True,help='Nový soubor CSB')
    args=parser.parse_args()
    magic, speakers, items = read(args.slovnik)
    print(f'Platný slovník {magic.decode()} • {len(items)} záznamů • {len(speakers)} ID mluvčích')
    if args.operation=='overit':
        print('SHA-256',hashlib.sha256(args.slovnik.read_bytes()).hexdigest())
        return
    check(not args.ven.exists(), 'Cílový soubor už existuje. Použij nové jméno.')
    if args.operation=='vypsat':
        if args.original is not None:
            digest = hashlib.sha256(args.original.encode()).hexdigest()
        def match(key, texts):
            if args.vse or args.scena is not None:return True
            if args.original is not None:return key.endswith(digest)
            if args.id is not None:return key.casefold().startswith(args.id.casefold())
            return any(args.text.casefold() in s.casefold() for s in texts)
        count=0
        output=None
        try:
            rows = items.items()
            if args.scena is not None:
                check(magic == UI, 'Pro --scena otevři DialogyCZ.csb.')
                rows = scene_items(items, args.scena)
            for key, texts in rows:
                if not match(key,texts):continue
                if output is None:output=args.ven.open('x',encoding='utf8',newline='\n')
                obj={'id':key,**dict(zip(FIELDS[magic],texts))}
                print(json.dumps(obj,ensure_ascii=False),file=output)
                count+=1
        finally:
            if output is not None:output.close()
        check(count, 'Žádná shoda. Zkus kratší část věty.')
        print('Vypsáno',count)
    else:
        edits=revision(args.opravy,magic,items)
        changed=sum(items[k]!=v for k,v in edits.items())
        check(changed,'Žádný z vybraných textů se nezměnil')
        items.update(edits)
        encoded=encode(magic,speakers,items)
        with args.ven.open('xb') as f:f.write(encoded)
        check(read(args.ven)==(magic,speakers,items), 'Výsledek neprošel zpětnou kontrolou')
        print('Upraveno a znovu ověřeno',changed)

if __name__=='__main__':
    try:main()
    except (ValueError,TypeError,OSError,struct.error) as error:
        print('Chyba –',error,file=sys.stderr)
        sys.exit(1)
