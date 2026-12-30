import struct,tempfile,unittest
from types import SimpleNamespace as NS
from client.kh02.steam_launch_v187_candidate import initial_slot
from client.kh02.steam_preparation_v187_candidate import RAW_SIZE,RECORD_OFFSET,RECORD_SIZE,resume_records,supported_effects,encode_setup
from client.kh02.received import DeliveryKey,ReceivedItem
from client.kh02.save_association_candidate import DurableAssociation
from client.kh02.notification_queue import NotificationQueue
from client.kh02.stat_effects import MAX_HP_ITEM_ID,MAX_MP_ITEM_ID

key=DeliveryKey('Parity',0,1)
def data(*slots):
 raw=bytearray(RAW_SIZE)
 struct.pack_into('<4sIII',raw,0,b'SAVE',1,RAW_SIZE,0)
 rows=[]
 for n in slots:
  start=RECORD_OFFSET+n*RECORD_SIZE
  rec=bytes([n+1])*RECORD_SIZE
  raw[start:start+RECORD_SIZE]=rec
  rows.append(DurableAssociation(key,rec,()))
 return bytes(raw),rows

class Parity(unittest.TestCase):
 def test_slots(self):
  for slots in [(0,),(1,),(2,),(99,),(2,0),(2,1),(3,2),(0,1,2)]:
   raw,rows=data(*slots)
   n=initial_slot(raw,None)
   self.assertEqual(n,next(x for x in [1,0,*range(2,100)] if x in slots))
   kw=dict(key=key,history=(),cookie=11,target=n)
   entries=resume_records(raw,rows,**kw)
   self.assertEqual(len(entries),len(slots))
   wire=encode_setup(**kw,entries=entries,supported=supported_effects(),generation='a'*32,journal_path=r'C:\test\journal.sqlite',publication_prefix='b'*32)
   self.assertEqual(struct.unpack_from('<I',wire,116)[0],n)
   with self.assertRaisesRegex(ValueError,'not associated'):
    resume_records(raw,[r for r in rows if r.record[0]!=n+1],**kw)
  with self.assertRaises(ValueError):initial_slot(data()[0],None)
  for n in [-1,100,True]:
   with self.assertRaises(ValueError):encode_setup(target=n)
 def test_banners(self):
  items=tuple(ReceivedItem(i,v,2) for i,v in enumerate([MAX_HP_ITEM_ID,MAX_MP_ITEM_ID,MAX_HP_ITEM_ID]))
  snap=NS(key=key,received_items=lambda:items,items=[NS(item=x.item_id,location=i,player=2,flags=0) for i,x in enumerate(items)])
  names={MAX_HP_ITEM_ID:'Max HP',MAX_MP_ITEM_ID:'Max MP'}
  for steam in [False,True]:
   with tempfile.TemporaryDirectory() as root:
    for reload in [False,True]:
     q=NotificationQueue(root,key)
     try:
      for i in range(4):
       q.observe(snap,NS(key=key,items=items[:i]),names.get)
       row=q.next()
       self.assertIsNone(row)
     finally:q.close()
import ast,asyncio,json,zipfile
from pathlib import Path
from unittest.mock import patch,AsyncMock
from contextlib import contextmanager
def load_parts(source,names,**scope):
 tree=ast.parse(source)
 tree.body=[n for n in tree.body if getattr(n,'name',None) in names]
 exec(compile(tree,'packaged','exec'),scope)
 return NS(**scope)
class Extra(unittest.TestCase):
 def test_access(self):
  with zipfile.ZipFile(Path(__file__).resolve().parents[2]/'delivery/kh02.apworld') as z:
   ev=load_parts(z.read('kh02/access_v261.py'),['evaluate']).evaluate
   loc=json.loads(z.read('kh02/data/access-rules-v261.json'))['locations']
   world=NS(owns=lambda state,name,count=1: state.get(name,0)>=count)
   for n,spell,required in [(131727,'Progressive Blizzard',2),(131729,'Progressive Thunder',1)]:
    row=loc[str(n)]
    for level in range(3):
     state={spell:level}
     self.assertEqual(ev(world,state,row['rule']),level>=required)
     self.assertEqual(ev(world,state,row['yellow']),level>=required-1)
 def test_expiry_and_lease(self):
  events=[]
  @contextmanager
  def lease(**kw):
   events.append('lock')
   try:yield
   finally:events.append('release')
  async def disconnect():events.append('disconnect')
  async def wait():events.append('wait')
  ctx=NS(disconnect=disconnect,exit_event=NS(is_set=lambda:False,wait=wait))
  parts=load_parts((Path(__file__).resolve().parents[1]/'payload/client/kh02/epic_client.py').read_text(encoding='utf-8'),['serve_connected','check_launch_expiry'],__package__='client.kh02',RuntimeLease=lease,require_closed=None,serve_exclusive=AsyncMock(return_value=True))
  with patch('client.kh02.epic_storage_wire.filetime',return_value=100):
   parts.check_launch_expiry(101)
   with self.assertRaises(TimeoutError):parts.check_launch_expiry(100)
  asyncio.run(parts.serve_connected(None,ctx,lambda msg:None,gui=True,profiles=None))
  self.assertEqual(events,['lock','release','disconnect','wait'])


