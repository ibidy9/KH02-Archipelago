"""EGS policy lane composed from the production policy/receipt algorithms."""
import ctypes as c
import sys
from pathlib import Path
from .epic_transport import ControlledBlock
from .epic_owner import EpicClientOwner
from .production_policy_command import NativePolicyCommand
from .production_transport import WindowsProductionTransport
from .difficulty_transport_candidate import DifficultyRequest, DifficultyPending, WindowsDifficultyTransport
from .item_delivery import StatDelivery
from .goal_items_v79_candidate import WAYFINDER_IDS
from .receipt_policy import build_policy

REWARDS=(0x020205,0x020206,0x020207,0x02020b,0x02020c)
class ProgressionBlock(ControlledBlock):
    _fields_=[('policy_command',NativePolicyCommand),('policy_challenge',c.c_uint64),
              ('policy_scope',c.c_ubyte*32),('policy_ready',c.c_uint32),('policy_reserved',c.c_uint32)]

class EpicDifficultyBlock(ProgressionBlock):
    _fields_=[('difficulty_request',DifficultyRequest),('difficulty_state',DifficultyPending),('difficulty_observed',c.c_uint64)]

from .notification_delivery import NotificationDelivery
from .notification_names_v115_candidate import item_name
from .notification_transport_v115_candidate import NotificationTransport

class ProgressionOwner(EpicClientOwner):
    queue_difficulty=WindowsDifficultyTransport.queue_difficulty
    _queue_difficulty=WindowsDifficultyTransport._queue_difficulty
    query_difficulty=WindowsDifficultyTransport.query_difficulty
    difficulty_status=WindowsDifficultyTransport.difficulty_status
    show_notice=NotificationTransport.show_notice
    policy_binding_values=WindowsProductionTransport.policy_binding_values
    publish_policy=WindowsProductionTransport.publish_policy

    def __init__(self,*args,actions=False,magic=False,worlds=False,**kwargs):
        super().__init__(*args,**kwargs)
        self.actions=actions
        self.magic=magic
        self.worlds=worlds

    async def tick(self):
        observed=await self.probe()
        if observed is None:return {'state':'waiting'}
        current=self.history.native_history
        allowed=frozenset((0x020233,0x020234,0x020235))|frozenset(WAYFINDER_IDS.values())|self.consumables|frozenset(REWARDS)|frozenset(range(0x020223,0x020233))|frozenset(range(0x020300,0x020334))
        if self.worlds:allowed |= frozenset(range(0x020212,0x020216))
        if self.actions:allowed|=frozenset(range(0x020216,0x02021a))
        if self.magic:allowed|=frozenset((0x020204,0x020208,0x02021d,0x02021e,0x02021f))
        if any(i.item_id not in allowed for i in current):
            self.revoke();raise ValueError('Unsupported item in EGS progression history')
        if not hasattr(self,'policy_records'):
            self.policy_records=[]
            def record(entry):
                self.record(dict(entry,attempt='policy-'+str(entry['sequence'])))
                if entry['state']=='acknowledged':self.policy_records.append(dict(entry))
            self.policy_delivery=StatDelivery.from_transport(self,policy=build_policy(current),record=record)
            if getattr(self,'notice_queue',None) is not None:
                self.policy_delivery=NotificationDelivery(self,queue=self.notice_queue,
                    inner=self.policy_delivery,item_name=lambda value:item_name(self.session.context,value))
        else:self.policy_delivery.policy=build_policy(current)
        result=await self.policy_delivery.reconcile_one()
        if result is None:return {'state':'waiting'}
        if result=='complete':return {'state':'complete','items':len(observed[1].items)}
        return {'state':'delivered','lane':result}
