"""Private Epic launcher candidate. The AP client owns the socket and the session."""
import asyncio
import ctypes
import json
import logging
import struct
import zlib
import os
from pathlib import Path
from types import SimpleNamespace

from CommonClient import server_loop, ClientCommandProcessor
from .steam_difficulty import DifficultySession
from .stable_runtime_v245 import RuntimeLease
from .epic_traps_v244 import TrapService
from .epic_deathlink_v249 import DeathLinkService
from .steam_context_v187_candidate import SteamContext
from .epic_steam_platform import StartupReader,require_closed,running_games

from .notification_queue import NotificationQueue
from .epic_launch import discovery,documents_folder,prepare,cleanup,EPIC_BUILD
from .epic_transport import make_transport
from .epic_objectives import ObjectiveOwner
from .epic_tide import TideObserver
from .epic_storage_wire import Evidence

class EpicReader(StartupReader):
    executable_hash=EPIC_BUILD
    @staticmethod
    def evidence_is_valid(value,*,created,binding,root):
        expected=Path(root).as_posix().rstrip('/')+'/'
        return ((value.magic,value.version,value.size,value.mode,value.install_status,value.fault,
                 value.overflow,value.flight,value.startup_error)==(0x4b484649,1,ctypes.sizeof(Evidence),3,1,0,0,0,0)
                and value.created==created and value.root==expected and bytes(value.binding).hex()==binding
                and 0<value.count<=32 and all(e.complete==1 and e.name=='KH0.2BbS' and e.path==expected+'KH0.2BbS.png'
                                              for e in value.events[:value.count]))

def system_data_ready(root):
    """Wait for Epic to finish writing its own seed-local container before installing save hooks."""
    path = Path(root) / 'KH0.2BbS.png'
    if path.is_symlink():
        raise ValueError('Linked Epic save container refused')
    try:
        with path.open('rb') as stream:
            data = stream.read(4 * 1024 * 1024 + 1)
    except (FileNotFoundError, PermissionError):
        return False
    if len(data) > 4 * 1024 * 1024 or not data.startswith(bytes.fromhex('89504e470d0a1a0a')):
        return False
    offset = 8
    save_chunks = 0
    while offset + 12 <= len(data):
        size, kind = struct.unpack_from('>I4s', data, offset)
        end = offset + 8 + size
        if end + 4 > len(data):
            return False
        if offset == 8 and (kind, size) != (b'IHDR', 13):
            return False
        if zlib.crc32(memoryview(data)[offset+4:end]) != struct.unpack_from('>I', data, end)[0]:
            return False
        if kind == b'sqEX' and size > 0:
            save_chunks += 1
        offset = end + 4
        if kind == b'IEND':
            return size == 0 and offset == len(data) and save_chunks == 1
    return False


class EpicCommands(ClientCommandProcessor):
    def _cmd_difficulty(self, value="status"):
        """Choose beginner, standard, proud, or critical. Reload your AP save after confirmation."""
        session=getattr(self.ctx,'difficulty',None)
        if session is None:
            self.output('Prepare your AP seed first.')
            return False
        try:
            self.output(session.command(value))
            return True
        except ValueError as error:
            self.output(str(error))
            return False

class EpicContext(SteamContext):
    command_processor=EpicCommands
    def make_gui(self):
        from kvui import GameManager
        class EpicManager(GameManager):
            base_title='Kingdom Hearts 0.2 â€” Epic Games Store'
        return EpicManager

async def admitted(context):
    while not context.exit_event.is_set():
        if context.history_fault:raise ValueError(context.history_fault)
        try:
            return context.xp_admission.current(context)
        except (ValueError,RuntimeError):
            await asyncio.sleep(.25)

async def run(package,server=None,slot=None,*,gui=True,profiles=None):
    context=EpicContext(server,None)
    context.auth=slot
    if gui:context.run_gui()
    notify=logging.getLogger('Client').info
    context.server_task=asyncio.create_task(server_loop(context,server))
    try:
        await serve_connected(package,context,notify,gui=gui,profiles=profiles)
    finally:
        await context.shutdown()


async def serve_connected(package,context,notify,*,gui,profiles):
    with RuntimeLease(require_closed=require_closed):
        failed = await serve_exclusive(package,context,notify,gui=gui,profiles=profiles)
    # Release exclusive ownership after cleanup, even if the error window stays open.
    if failed and gui and not context.exit_event.is_set():
        await context.disconnect()
        notify('Delivery stopped. Details are in the KH02Client log. Close and reopen the client to reconnect.')
        await context.exit_event.wait()

def check_launch_expiry(expires):
    from .epic_storage_wire import filetime
    if filetime() >= expires:
        raise TimeoutError("Epic launch preparation expired. Close KH 0.2 and reconnect before launching again.")


async def serve_exclusive(package,context,notify,*,gui,profiles):
    launch=native=owner=tide=traps=death=None
    failed=False
    assets=package/'epic'
    try:
        if not context.pinned_key:
            notify('Connect to your AP server with KH 0.2 closed.')
        if await admitted(context) is None:return
        exe,account=discovery(Path(os.environ['ProgramData'])/'Epic/EpicGamesLauncher/Data/Manifests',documents_folder())
        root=profiles or Path(os.environ['LOCALAPPDATA'])/'KH02AP/profiles'
        launch=prepare(context,assets,root,exe,account,require_closed)
        context.difficulty=DifficultySession(launch.profile/"preferences",launch.key,notify=notify)
        context.steam_difficulty=context.difficulty
        notify("Use /difficulty to view your preference or /difficulty beginner|standard|proud|critical to change it on reload.")
        reader=EpicReader(exe,exe.parent/'dinput8.dll',expected_dll_sha256=launch.catalog['startup'],packaged_dll=assets/'dinput8.dll')
        notify('AP is prepared. Launch Epic KH 2.8, select 0.2, and wait at the title screen.')
        waiting_for_system_data=False
        wrong_store_reported=False
        seen_process=False
        while not context.exit_event.is_set():
            check_launch_expiry(launch.expires)
            games=await asyncio.to_thread(running_games)
            if len(games)==1 and Path(games[0]['path']).resolve()!=exe.resolve() and not seen_process:
                if not wrong_store_reported:
                    notify('This seed is prepared for Epic. Close the other copy of KH 0.2, then launch 0.2 through Epic. Waiting here.')
                    wrong_store_reported=True
                await asyncio.sleep(1)
                continue
            if seen_process and not games:
                raise RuntimeError('Epic KH 0.2 closed before attachment.')
            if games:seen_process=True
            proof=reader.observe(launch,games=games)
            if proof and games[0]['window']:
                log=exe.parent/'UE4SS.log'
                if log.exists():
                    with log.open('rb') as f:
                        f.seek(max(0,f.seek(0,2)-524288))
                        text=f.read().decode('utf8','replace')
                    if all(s in text for s in (f'[KH02ReceiptBridge] READY pid={proof.pid} abi=1','[KH02ReceiptHost] UNREAL_READY','[KH02ReceiptLua] REGISTERED')):
                        if await asyncio.to_thread(system_data_ready, launch.root):
                            break
                        if not waiting_for_system_data:
                            notify('Waiting for Epic to finish creating system data. Accept the in-game creation prompt and stay at the title screen.')
                            waiting_for_system_data=True
            await asyncio.sleep(1)
        else:return
        await admitted(context)
        if context.exit_event.is_set():return
        snapshot=context.current_snapshot()
        if snapshot.key!=launch.key or snapshot.received_items()[:len(launch.history)]!=launch.history:
            raise ValueError('AP history changed identity before attachment.')
        plan=dict(exe_size=exe.stat().st_size,exe_sha256=EPIC_BUILD,progression=True,difficulty=True,traps=True,death_link=context.death_link_state.enabled,chests=True,notices=True,
                  cookie=launch.cookie,transport=str(launch.transport),transport_sha256=launch.catalog['transport'])
        if not context.snapshot_is_current(snapshot):raise ValueError('AP connection changed before attachment.')
        native=make_transport(plan,proof.pid,proof.created,games[0]['window'],launch.payload)
        def record(entry):
            with (launch.directory/'delivery.jsonl').open('a',encoding='utf8') as f:
                f.write(json.dumps(entry)+'\n')
        owner=ObjectiveOwner(native,context,launch.key,launch.cookie,launch.history,record,
                wardrobe=True,maps=True,zodiacs=True,all_consumables=True,actions=True,magic=True,worlds=True)
        # Initial history already encoded in setup. A later socket packet is appended through normal sync.

        owner.proof=native
        owner.notice_queue=NotificationQueue(launch.profile/'notices',launch.key)
        context.notice_queue=owner.notice_queue
        context.native_revoke=owner.revoke
        traps=TrapService(owner,launch.profile/"traps",launch.key)
        if context.death_link_state.enabled:
            owner.game_exited=native.game_exited
            death=DeathLinkService(owner,context)
        owner.setup_checks()
        owner.setup_castle_progress(launch.profile)
        if launch.config.selected_goal.value=='boss_rush':
            owner.setup_rush_goal(launch.profile,launch.generation,f'{proof.pid}:{proof.created}')
        else:
            tide=TideObserver(owner,launch.profile,launch.generation,proof.pid,proof.created)
        try:
            await asyncio.to_thread(native.start)
        except RuntimeError as exc:
            diagnostic=getattr(native,'arm_diagnostic',{}) or {}
            if 'setup_stage' not in diagnostic:
                raise
            raise RuntimeError(f"{exc} (Epic setup stage {diagnostic['setup_stage']}: "
                               f"{diagnostic.get('setup_stage_name','unknown')}, "
                               f"detail {diagnostic.get('setup_detail')})") from exc
        notify('AP is attached. You can start or load this seed now.')
        active=False
        while not native.game_exited() and not context.exit_event.is_set():
            if context.history_fault:raise ValueError(context.history_fault)
            try:context.current_snapshot()
            except RuntimeError:
                if death:death.defer()
                traps.defer()
                await asyncio.sleep(.5)
                continue
            try:
                status=await owner.tick()
            except RuntimeError:
                diagnostic=getattr(native,'last_request_diagnostic',{}) or {}
                if diagnostic.get('command')==3 and diagnostic.get('outcome')=='game_exited' and native.game_exited():
                    break
                raise
            if status['state']!='waiting':
                if not active:notify('AP is active.');active=True
                await owner.report_checks()
                await context.difficulty.tick(owner)
            if status["state"]=="complete":
                service=SimpleNamespace(context=context,notice_queue=owner.notice_queue,delivery=owner.policy_delivery)
                await traps.tick(service)
            else:
                traps.defer()
            if death:await death.tick(active=status["state"]!="waiting",can_apply=status["state"]=="complete" and owner.notice_queue.next() is None)
            if tide:await tide.report()
            await asyncio.sleep(.25)
    except Exception as error:
        logging.getLogger('Client').exception('Epic client stopped: %s',error)
        failed=True
        if gui and not context.exit_event.is_set():
            notify('Close KH 0.2 if it is running, then close this client.')

        elif not gui:raise
    finally:
        if owner:owner.revoke()
        if launch:
            if native and native.started and not native.game_exited():
                try:await asyncio.to_thread(owner._send,2)
                except Exception:logging.getLogger('Client').exception('Stopping delivery')
            if await asyncio.to_thread(running_games):
                notify('Close KH 0.2 normally to finish cleanup.')
            while await asyncio.to_thread(running_games):await asyncio.sleep(.5)
            if native and native.process:
                native.remove_message_hook()
                native.release()
            if death:death.close()
            if traps:traps.close()
            if tide:tide.close()
            if owner:
                if getattr(owner,'progress_journal',None):owner.progress_journal.close()
                if getattr(owner,'notice_queue',None):owner.notice_queue.close()
            cleanup(exe,launch.files,require_closed)
            notify('EGS session closed. Your AP save is in its seed profile.')
    return failed
