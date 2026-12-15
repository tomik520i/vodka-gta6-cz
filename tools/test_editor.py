"""End-to-end tests using the release dictionaries and disposable output."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
import korektura as k

BASE=Path(__file__).resolve().parent
DIST=BASE.parent/'dist'
SUB=DIST/'TitulkyCZ.csb'
UI=DIST/'RozhraniCZ.csb'
DIALOG=DIST/'DialogyCZ.csb'
def run(*args,ok=True):
    p=subprocess.run([sys.executable,'-X','utf8',str(BASE/'korektura.py'),*map(str,args)],
                     capture_output=True,text=True,encoding='utf8')
    if ok != (p.returncode==0):raise AssertionError((p.stdout,p.stderr))
    return p

class TestEditor(unittest.TestCase):
    def test_roundtrip(self):
        for pack in (UI,SUB,DIALOG):
            self.assertEqual(k.encode(*k.read(pack)),pack.read_bytes())
    def test_scene(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp)/'scena.jsonl'
            run('vypsat',DIALOG,'--scena','5a81d9c2','--ven',p)
            rows=[json.loads(line) for line in p.read_text('utf8').splitlines()]
            ids=[row['id'][:8] for row in rows]
            self.assertLess(ids.index('AAF4AC02'),ids.index('5A81D9C2'))
            self.assertGreater(len(rows),20)
            self.assertEqual(len(ids),len(set(ids)))
            self.assertIn('base',rows[ids.index('5A81D9C2')]['text'])
            p2=Path(tmp)/'chyba.jsonl'
            run('vypsat',DIALOG,'--scena','5A81','--ven',p2,ok=False)
            self.assertFalse(p2.exists())
    def test_phone(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp)/'andy.jsonl'
            result=Path(tmp)/'RozhraniCZ.csb'
            run('vypsat',UI,'--id','EB2C3A0A','--ven',p)
            obj=json.loads(p.read_text('utf8'))
            self.assertIn('chtěla',obj['text'])
            obj['text']='Ahoj! Jen jsem tě chtěla poprosit, ať to s mojí kámoškou nepokazíš.'
            p.write_text(json.dumps(obj,ensure_ascii=False)+'\n','utf8')
            run('upravit',UI,p,'--ven',result)
            a=k.read(UI)[2]
            b=k.read(result)[2]
            self.assertEqual([x for x in a if b[x]!=a[x]],[obj['id']])
            self.assertEqual(b[obj['id']],(obj['text'],))
            run('upravit',UI,p,'--ven',result,ok=False)
    def test_reject(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp)/'keys.jsonl'
            result=Path(tmp)/'bad.csb'
            run('vypsat',UI,'--id','15eb5081','--ven',p)
            obj=json.loads(p.read_text('utf8'))
            self.assertIn('~BLIP_',obj['text'])
            for bad in ('Zkopírovat klíč', obj['text']+' 99', '',obj['text']+'\x00'):
                p.write_text(json.dumps(dict(obj,text=bad))+'\n','utf8')
                run('upravit',UI,p,'--ven',result,ok=False)
                self.assertFalse(result.exists())
            data=bytearray(UI.read_bytes())
            data[-2]^=1
            result.write_bytes(data)
            run('overit',result,ok=False)
    def test_variants(self):
        with tempfile.TemporaryDirectory() as tmp:
            d=Path(tmp)
            key=hashlib.sha256(b'I did it!').hexdigest()
            src=d/'input.csb'
            src.write_bytes(k.encode(k.SUB,{42:1},{key:('Hotovo!','Udělala jsem to!','Udělal jsem to!')}))
            export=d/'rep.jsonl'
            run('vypsat',src,'--original','I did it!','--ven',export)
            obj=json.loads(export.read_text('utf8'))
            obj['zena']='Zvládla jsem to!'
            export.write_text(json.dumps(obj)+'\n','utf8')
            run('upravit',src,export,'--ven',d/'output.csb')
            magic,sp,items=k.read(d/'output.csb')
            self.assertEqual((magic,sp,items[key]),(k.SUB,{42:1},('Hotovo!','Zvládla jsem to!','Udělal jsem to!')))

if __name__=='__main__':unittest.main()
