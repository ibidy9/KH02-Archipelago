import unittest,asyncio
from types import SimpleNamespace as NS
from client.kh02.epic_owner import EpicClientOwner
from client.kh02.epic_controlled_transport_candidate import ControlledBlock
from client.kh02.received import DeliveryKey,ReceivedItem
from client.kh02.receipt_set_candidate import ReceiptSet
class Reply(unittest.IsolatedAsyncioTestCase):
 async def test_replies(self):
  key=DeliveryKey("Parity",0,1)
  item=ReceivedItem(0,0x020209,2)
  prior=ReceiptSet(key,1,1,1,())
  for changed in (None,'entered','epoch','sequence','kind','reserved','before','after','status'):
   b=ControlledBlock()
   o=object.__new__(EpicClientOwner)
   o.__dict__.update(transport=NS(block=b),_async_lock=asyncio.Lock(),_token=2,_attempt=0,delivery_fault=False,
      history=NS(ready=True,native_history=(item,)),prepared=NS(storage=NS(key=key),cookie=1),
      wardrobe=False,maps=False,zodiacs=False,consumables={item.item_id},record=lambda entry:None,
      acknowledgments=[],revoke=lambda:None)
   async def reply(fn,cmd):
    x=b.outcome
    x.epoch=4;x.sequence=o._attempt;x.kind=1;x.status=0x273;x.before=x.after=0xffffffff
    if changed:setattr(x,changed,getattr(x,changed)^1)
    if o._attempt==2:
     x.status=1;x.entered=1;x.before=0;x.after=1
    return NS(status=0x273 if o._attempt==1 else 1,active=1)
   o._offload=reply
   if changed:
    with self.assertRaises(RuntimeError):await o.deliver((4,prior),item)
    self.assertTrue(o.delivery_fault)
   else:
    self.assertIsNone(await o.deliver((4,prior),item))
    self.assertEqual((await o.deliver((4,prior),item)).items,(item,))

