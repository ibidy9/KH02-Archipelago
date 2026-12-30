"""Objective reporting through the same admitted EGS owner as chest checks."""
import sys
from pathlib import Path
from .epic_chests import ChestOwner
from .objective_transport_v122_candidate import ObjectiveTransport
from .objective_checks_v116_candidate import ObjectiveReporter

from .level_transport_v186_candidate import LevelTransport
from .level_reporting_v186_candidate import ProgressReporter, ProgressJournal

class ObjectiveOwner(ChestOwner):
    read_progress=LevelTransport.read_progress
    progress_reporter=None

    def setup_castle_progress(self,profile):
        key=self.prepared.storage.key
        self.progress_journal=ProgressJournal(profile/'progress.sqlite',key=key)
        self.progress_reporter=ProgressReporter(self.session.context,key=key,
            cookie=self.prepared.cookie,read=self.read_progress,current=self.objective_report_current,
            journal=self.progress_journal)

    read_objectives=ObjectiveTransport.read_objectives
    def setup_checks(self):
        super().setup_checks()
        self.objective_reporter=ObjectiveReporter(self.session.context,key=self.prepared.storage.key,
            cookie=self.prepared.cookie,read=self.read_objectives,current=self.objective_report_current)
    def setup_rush_goal(self,profile,generation,process):
        from .goal_access_candidate import Goal
        from .goal_completion_v2_candidate import GoalCompletion,GoalProofStore,GoalAdmission
        key=self.prepared.storage.key
        context=self.session.context
        goal=GoalCompletion(GoalProofStore(profile/'goal',key,Goal.BOSS_RUSH))
        async def read_with_goal():
            snapshot=context.current_snapshot()
            value=await self.read_objectives()
            if value is None or not context.snapshot_is_current(snapshot):
                goal.invalidate()
                return None
            observation,membership,epoch=value
            if (snapshot.key!=key or membership.key!=key or membership.owner_cookie!=self.prepared.cookie
                    or observation.load_id!=membership.load_id or epoch!=observation.epoch):
                raise ValueError('Goal observation differs from receipt admission')
            admission=GoalAdmission(key,generation,process,observation.owner,epoch)
            def current(candidate):
                return (candidate==admission and self.objective_report_current(observation)
                        and context.snapshot_is_current(snapshot))
            if goal.observe(admission,observation.states[41]&15,is_current=current):
                if getattr(self,'goal_socket',None) is not snapshot.connection.socket:
                    if await goal.report(context):
                        self.goal_socket=snapshot.connection.socket
            return value
        self.objective_reporter.read=read_with_goal

    async def report_checks(self):
        objectives=await self.objective_reporter.poll()
        progress=await self.progress_reporter.poll() if self.progress_reporter else ()
        return tuple(objectives)+tuple(progress)+tuple(await super().report_checks())
