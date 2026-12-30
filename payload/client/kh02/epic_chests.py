"""Reuse production chest decoding/reporting with the EGS receipt owner."""
import sys
from pathlib import Path
from .epic_progression import ProgressionOwner
from .chest_transport_v125_candidate import ChestTransport
from .objective_checks_v116_candidate import ObjectiveReporter

class ChestOwner(ProgressionOwner):
    read_chests=ChestTransport.read_chests
    objective_report_current=ChestTransport.objective_report_current
    def _check_session(self):
        # EGS uses the lower-level route transport, not Steam's startup-session
        # wrapper. Validate its real bound process plus our AP history here.
        transport=self.transport
        if (not transport.started or transport.closed or not transport.process or
            transport.block is None or self.delivery_fault or transport.game_exited() or
            transport.policy.owner_cookie!=self.prepared.cookie or transport.policy.generation!=1):
            raise RuntimeError('Chest reporting requires the attached EGS owner')
        snapshot=self.session.context.current_snapshot()
        prefix=self.history.native_history
        if (snapshot.key!=self.prepared.storage.key or
            snapshot.received_items()[:len(prefix)]!=prefix):
            raise ValueError('Chest reporting AP scope or acknowledged history changed')
    def game_exited(self):return self.transport.game_exited()
    def setup_checks(self):
        self.reporter=ObjectiveReporter(self.session.context,key=self.prepared.storage.key,
            cookie=self.prepared.cookie,read=self.read_chests,current=self.objective_report_current)
    async def report_checks(self):return await self.reporter.poll()
