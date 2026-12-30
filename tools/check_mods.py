from pathlib import Path as P
from zipfile import ZipFile
import sys,json,io,tempfile,hashlib
v=P(__file__).resolve().parent
out=P(sys.argv[1]).resolve()
sys.path.insert(0,str(v.parent/'payload'))
from client.kh02.steam_runtime import select
from client.kh02.installed_mod import verify_installed_mod
sha=lambda b:hashlib.sha256(b).hexdigest()
with tempfile.TemporaryDirectory() as td:
 root=P(td)
 with ZipFile(out/'kh02.apworld') as z:
  raw=z.read('kh02/client-payload.zip')
  m=json.loads(z.read('kh02/client-manifest.json'))
  assert sha(raw)==m['sha256']
  with ZipFile(io.BytesIO(raw)) as f:
   assert {k:sha(f.read(k)) for k in f.namelist()}==m['files']
   f.extractall(root)
 with ZipFile(out/'kh02-steam-mod.zip') as z:z.extractall(root/'steam')
 verify_installed_mod(root,root/'steam/Binaries/Win64')
 rows=json.loads((root/'runtime-catalog.json').read_bytes())['runtimes']
 assert len(rows)==8
 for row in rows:select(root,mode=row['mode'],starting_world=row['starting_world'])
 with ZipFile(out/'KH02-Epic-Mod.zip') as z:
  cat=json.loads((root/'epic/catalog.json').read_bytes())
  assert {k:sha(z.read(k)) for k in z.namelist() if k!='KH02-AP-UE4SS-LICENSE.txt'}==cat['mod']
  data=z.read(next(k for k in z.namelist() if k.endswith('Kh02EgsReceipt.dll')))
  assert b'Kh02SdkMovementOwnershipV1' in data
  assert sha(data).encode() in z.read(next(k for k in z.namelist() if k.endswith('dlls/main.dll')))
 print('PASS packaged manifest, Steam installed mod, eight runtime selections, Epic mod catalog and ownership interface')


