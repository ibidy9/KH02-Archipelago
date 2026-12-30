"""Bind the EGS acceptance owner's authenticated objective reads to the shared Tide witness."""
import mmap
import struct
from types import SimpleNamespace
from .goal_access_candidate import Goal
from .goal_completion_v2_candidate import GoalAdmission, GoalCompletion, GoalProofStore
from .goal_observer_v73_candidate import GoalObserver, MAGIC, SIZE, PublicationUnavailable
from .goal_witness_v71_candidate import WitnessBinding

class TideObserver:
    poll=GoalObserver.poll
    close=GoalObserver.close

    def __init__(self, owner, profile, generation, pid, created):
        self.owner=owner
        self.process=f'{pid}:{created}'
        self.generation=generation
        self.goal=Goal.DEMON_TIDE
        self.store=GoalProofStore(profile/'goal',owner.prepared.storage.key,self.goal)
        self.completion=GoalCompletion(self.store)
        self.socket=None
        self.bindings={}
        self.memory=mmap.mmap(-1,SIZE,tagname=f'Local\\KH02APGoalObservationV72-{pid}')
        if self.memory[:]!=bytes(SIZE):
            self.close()
            raise RuntimeError('Existing Tide publication preserved')
        self.memory[:16]=struct.pack('<4I',MAGIC,1,SIZE,0)
        previous=owner.objective_reporter.read
        async def read():
            value=await previous()
            if value:
                observation,receipt,epoch=value
                if (owner.objective_report_current(observation) and receipt.key==self.store_key and
                    observation.epoch==epoch and observation.load_id==receipt.load_id and
                    observation.cookie==receipt.owner_cookie==owner.prepared.cookie):
                    admission=GoalAdmission(receipt.key,generation,self.process,observation.owner,epoch)
                    binding=WitnessBinding(admission,receipt.owner_cookie,receipt.load_id,self.goal)
                    binding.validate()
                    key=(binding.cookie,epoch,binding.load_id,admission.owner)
                    if key not in self.bindings and len(self.bindings)>=128:raise ValueError('Too many Tide admissions')
                    self.bindings[key]=binding
            return value
        self.store_key=owner.prepared.storage.key
        owner.objective_reporter.read=read

    def _process_current(self):
        if self.owner.game_exited():raise ValueError('EGS process ended')

    async def report(self):
        try:
            witnessed=self.poll()
        except PublicationUnavailable:
            return
        if witnessed:
            context=self.owner.session.context
            socket=context.current_snapshot().connection.socket
            if self.socket is not socket and await self.completion.report(context):
                self.socket=socket
