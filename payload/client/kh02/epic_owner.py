"""EGS consumable adapter using the existing client history and receipt logic.

The caller supplies an admitted context and the sealed native transport. This
module neither connects to a server nor discovers, launches or modifies saves.
Other gameplay systems remain deliberately unavailable on this EGS candidate.
"""
import asyncio
import struct
import threading
from dataclasses import replace
from types import SimpleNamespace

from .epic_controlled_transport_candidate import WindowsControlledTransport
from .objective_transport_v119_candidate import ObjectiveTransport as ReceiptQueryTransport
from .coordinated_history_candidate import CoordinatedHistory
from .controller_cleanup_candidate import CleanupReceipt

SUPPORTED = frozenset((0x020209, 0x02020D, 0x02020A))
ALL_CONSUMABLES = frozenset((0x020209,0x02020D,0x02020E,0x02020A,0x02020F,0x020210,0x020211))


class EpicClientOwner:
    # Reuse the production algorithms, not a second implementation of receipts.
    _offload = WindowsControlledTransport._offload
    _sync = WindowsControlledTransport._sync
    # An incoming AP reward can revoke a pending read's authority. Reuse the
    # production read-only deferral; uncertain grants still stop delivery.
    probe = ReceiptQueryTransport.probe
    _deliver = WindowsControlledTransport.deliver

    def __init__(self, transport, context, key, cookie, history, record, *, wardrobe=False, maps=False,
                 zodiacs=False, all_consumables=False):
        if not callable(record):
            raise ValueError('Durable attempt recorder required')
        snapshot = context.current_snapshot()
        if snapshot.key != key or snapshot.received_items()[:len(history)] != tuple(history):
            raise ValueError('Prepared history must match the current context')
        self.transport = transport
        self.wardrobe = wardrobe
        self.maps = maps
        self.zodiacs = zodiacs
        self.consumables = ALL_CONSUMABLES if all_consumables else SUPPORTED
        self.session = SimpleNamespace(context=context)
        self.prepared = SimpleNamespace(storage=SimpleNamespace(key=key), cookie=cookie)
        self.record = record
        self._release_lock = threading.RLock()
        self._async_lock = asyncio.Lock()
        self._token = self._attempt = 0
        self.delivery_fault = False
        self.acknowledgments = []
        self.last_query_diagnostic = None
        self.history = CoordinatedHistory(context, key, history)

    def query_record(self, diagnostic):
        # Keep bounded diagnostics even when a transient read is deferred.
        self.last_query_diagnostic = dict(diagnostic)

    @property
    def block(self):
        return self.transport.block

    def revoke(self):
        with self._release_lock:
            if self.block is not None:
                self.block.authority = 0

    def _send(self, command):
        transport = self.transport
        if transport.pending_sequence is not None:
            raise RuntimeError('Previous native response is uncertain; do not retry')
        sequence = transport.last_published + 1
        # The native response overwrites the proposal, so identify a read before dispatch.
        observation = False
        if command == 11 and self.block.proposal_size == 40:
            magic, epoch, cookie, load, action, reserved = struct.unpack(
                '<4Q2I', bytes(self.block.proposal[:40]))
            observation = (magic == 0x3631314f5041 and epoch and load and
                           cookie == self.prepared.cookie and action in (2, 4, 11) and reserved == 0)
        death_read = command==15 and self.block.proposal_size==32 and struct.unpack('<QQQII',bytes(self.block.proposal[:32]))==(0x393432444c5041,0,self.block.query_epoch,0,0) and self.block.query_epoch!=0
        reply = transport._request(command, sequence)
        if reply is None:
            raise RuntimeError(f'No native reply to command {command}, sequence {sequence}: '
                               f'{getattr(transport,"last_request_diagnostic",None)}')
        identity=(reply.magic,reply.version,reply.size,reply.sequence,reply.owner_cookie,reply.generation,reply.entry_restored)
        if identity!=(0x4B435254,1,48,sequence,self.prepared.cookie,1,0):
            raise RuntimeError(f'Foreign or malformed command {command} reply: {reply!r}')
        if reply.in_flight:
            if death_read and reply.active==1 and reply.status in (1,2):return replace(reply,status=3)
            if command==3 and reply.active==1 and reply.status in (1,3):
                # An authentic read can coincide with file I/O. Discard its
                # data and let the next ordinary poll take a fresh snapshot.
                return replace(reply,status=3)
            if observation and reply.active == 1 and reply.status in (1, 2):
                # All three observation readers discard status 2 and poll afresh.
                return replace(reply, status=2)
            raise RuntimeError(f'Command {command} did not quiesce: {reply!r}')
        return reply

    async def deliver(self, observed, item):
        cosmetic = self.wardrobe and 0x020300 <= item.item_id <= 0x020333 and item.item_id != 0x02032D
        cosmetic = cosmetic or (self.maps and 0x02022F <= item.item_id <= 0x020232)
        cosmetic = cosmetic or (self.zodiacs and 0x020223 <= item.item_id <= 0x02022E)
        if item.item_id not in self.consumables and not cosmetic:
            self.revoke()
            raise ValueError('Item is outside this EGS candidate\'s supported delivery types')
        result = await self._deliver(observed, item)
        if result is None:
            return None  # Exact no-effect response. Re-probe on the next tick.
        outcome = self.acknowledgments[-1]['outcome']
        if not cosmetic and outcome['after'] != outcome['before'] + 1:
            self.revoke()
            self.delivery_fault = True
            raise RuntimeError('Consumable count did not increase; do not retry')
        return result

    async def tick(self):
        """Deliver at most one new item; disconnected/transition states defer."""
        observed = await self.probe()
        if observed is None:
            return {'state': 'waiting'}
        pending = [i for i in self.history.native_history if i not in observed[1].items]
        if not pending:
            return {'state': 'complete', 'items': len(observed[1].items)}
        await self.deliver(observed, pending[0])
        return {'state': 'delivered', 'index': pending[0].index}

