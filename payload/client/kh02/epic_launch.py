"""EGS setup from the slot settings and item history on the authenticated AP socket."""
import hashlib
import json
import os
from pathlib import Path
import re
import secrets
import struct
from types import SimpleNamespace

from .goal_items_v79_candidate import WAYFINDER_IDS
from .epic_profiles import open_epic_profile, EPIC_BUILD
from .epic_save_copy import copy_and_decode
from .epic_title_container import is_owned_title_container
from .epic_storage_wire import wire,resume_wire
from .fresh_setup_candidate import encode_setup as fresh_setup
from .resume_setup_candidate import encode_setup as resume_setup
from .multi_record_journal_candidate import initialize
from .steam_profiles_v187_candidate import plain_directory,profile_path
from .steam_preparation_v187_candidate import read_associations,resume_records,RECORD_OFFSET,RECORD_SIZE
from .platform_choice import choose,remember

WORLDS=('Castle Town','The World Within','Forest of Thorns','Depths of Darkness')
REQUIREMENTS=('wayfinders','zodiacs','wardrobe_sets')
SUPPORTED=tuple(sorted({0x020233,0x020234,0x020235,*WAYFINDER_IDS.values(),*range(0x020204,0x02021a),0x02021d,0x02021e,0x02021f,
                        *range(0x020223,0x020233),*(i for i in range(0x020300,0x020334) if i!=0x02032d)}))
def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def epic_executables(manifests, listing=None, manual=None):
    """Find complete Windows installs in Epic's current or legacy catalog."""
    relative = 'KINGDOM HEARTS 0.2 Birth by Sleep/Binaries/Win64/KINGDOM HEARTS 0.2 Birth by Sleep.exe'
    manual = manual or Path(os.environ['LOCALAPPDATA'])/'KH02AP'/'epic-folder.txt'
    if manual.is_file() and not manual.is_symlink():
        folder=Path(manual.read_text(encoding='utf-8-sig').strip().strip('"'))
        if folder.is_absolute() and len(folder.drive)==2:
            selected=folder/relative
            if selected.is_file() and digest(selected)==EPIC_BUILD:
                return {selected.resolve()}
    if listing is None:
        import winreg
        folder = Path(os.environ['LOCALAPPDATA']) / 'com.epicgames.eglv2'
        try:
            with winreg.OpenKey(winreg.HKEY_CURRENT_USER, r"Software\Epic Games\EpicGamesLauncher") as key:
                folder = Path(winreg.QueryValueEx(key, 'AppDataPath')[0])
        except FileNotFoundError:
            pass
        listing = folder / 'installations.jsonl'
    roots = set()
    if listing.is_file():
        with listing.open(encoding='utf-8-sig') as stream:
            for line in stream:
                if not line.strip():
                    continue
                try:
                    entry = json.loads(line)
                except ValueError:
                    continue
                if not isinstance(entry,dict):
                    continue
                if (entry.get('artifactId') == 'd1a8f7c478d4439b8c60a5808715dc05'
                        and entry.get('platform') == 'Windows' and entry.get('complete') is True
                        and entry.get('dir')):
                    roots.add(Path(entry['dir']))
    for file in Path(manifests).glob('*.item'):
        try:
            entry = json.loads(file.read_text(encoding='utf-8-sig'))
        except (OSError, ValueError):
            continue
        if (isinstance(entry,dict) and entry.get('DisplayName') == 'KINGDOM HEARTS HD 2.8 Final Chapter Prologue'
                and not entry.get('bIsIncompleteInstall') and entry.get('InstallLocation')):
            roots.add(Path(entry['InstallLocation']))
    return {(root / relative).resolve() for root in roots if root.is_absolute() and (root / relative).is_file()}


def discovery(manifests,documents):
    game='KINGDOM HEARTS HD 2.8 Final Chapter Prologue'
    games = epic_executables(manifests)
    if len(games)!=1:raise ValueError('Set the Epic KH 2.8 folder in %LOCALAPPDATA%/KH02AP/epic-folder.txt and restart the client.')
    exe=games.pop()
    if not exe.is_file() or digest(exe)!=EPIC_BUILD:raise ValueError('Unsupported Epic KH 0.2 executable.')
    accounts=Path(documents)/game/'Epic Games Store'
    if not accounts.is_dir():raise ValueError('Open vanilla Epic 0.2 once to create your account folder.')
    ids=[p.name for p in accounts.iterdir() if p.is_dir() and re.fullmatch('[0-9a-f]{32}',p.name)]
    if not ids:raise ValueError('Open vanilla Epic 0.2 once to create your account folder.')
    if len(ids)!=1:raise ValueError('Multiple local Epic accounts found. Cannot safely select a save account.')
    return exe,ids[0]

def documents_folder():
    import ctypes
    buf=ctypes.create_unicode_buffer(32768)
    if ctypes.windll.shell32.SHGetFolderPathW(None,5,None,0,buf):raise OSError('Windows Documents folder unavailable')
    return Path(buf.value)

def seed_word(config, xp_halves, death_link=False, mickey="vanilla"):
    rates=(2,3,4,6,8)
    rate=rates.index(xp_halves)
    return (0x45470000 | (('vanilla','randomized_depths','randomized_all_worlds').index(mickey)<<9) | (int(death_link)<<8) | (rate<<5) | WORLDS.index(config.starting_world) |
            (('boss_rush','demon_tide').index(config.selected_goal.value)<<2) |
            (REQUIREMENTS.index(config.requirement.value)<<3))

def save_payload(key,history,word,journal,raw,associations):
    cookie=secrets.randbits(63) or 1
    opts=dict(key=key,history=history,supported=SUPPORTED,cookie=cookie,
              generation=secrets.token_hex(16),journal_path=str(journal))
    if raw is None:
        payload=bytearray(fresh_setup(**opts))
    else:
        # Prefer manual slot 1, then Continue, then the first occupied slot.
        # Never skip a populated record just because its receipts are unknown.
        def occupied(slot):
            start=RECORD_OFFSET+slot*RECORD_SIZE
            return any(raw[start:start+RECORD_SIZE])
        target=next((n for n in (1,0,*range(2,100)) if occupied(n)),None)
        if target is None:
            raise ValueError('Unverified empty Epic save. Existing files preserved.')
        entries=resume_records(raw,associations,key=key,history=history,cookie=cookie,target=target)
        payload=bytearray(resume_setup(**opts,entries=entries,publication_prefix=secrets.token_hex(16)))
        struct.pack_into('<I',payload,116,target)
    struct.pack_into('<I',payload,12,5 if raw is None else 6)
    struct.pack_into('<I',payload,60,word)
    struct.pack_into('<Q',payload,120,secrets.randbits(63) or 1)
    return cookie,bytes(payload)

def reserve_startup(root,exe,files,require_closed):
    """Called under the client lease. Recover only exact files we published."""
    require_closed()
    marker=root/'epic'/'last-startup.json'
    plain_directory(marker.parent)
    if marker.is_symlink():
        raise ValueError('Linked Epic startup marker preserved.')
    existing={}
    for name,size in [('kh02-ap-ready.bin',1104),('kh02-ap-resume.bin',144)]:
        path=exe.parent/name
        if path.is_symlink() or (path.exists() and (not path.is_file() or path.stat().st_size!=size)):
            raise ValueError('Unrecognized startup file preserved: '+name)
        if path.exists():
            existing[name]=path.read_bytes()
    if existing:
        prior=json.loads(marker.read_text()) if marker.is_file() else {}
        if prior.get('exe')!=str(exe) or any(
                prior.get('files',{}).get(n)!=hashlib.sha256(data).hexdigest()
                for n,data in existing.items()):
            raise ValueError('Previous Epic startup files cannot be verified. Close the earlier client. Files preserved.')
        cleanup(exe,existing,require_closed)
    temporary=marker.with_name('startup-'+secrets.token_hex(8)+'.tmp')
    with temporary.open('x') as stream:
        json.dump(dict(exe=str(exe),files={n:hashlib.sha256(data).hexdigest() for n,data in files.items()}),stream)
    os.replace(temporary,marker)

def prepare(context,assets,root,exe,account,require_closed):
    require_closed()
    config,snapshot=context.goal_admission.current(context)
    xp,xsnapshot=context.xp_admission.current(context)
    if snapshot!=xsnapshot:raise ValueError('AP slot and history do not match')
    history=snapshot.received_items()
    if any(i.item_id not in SUPPORTED for i in history):raise ValueError('Unrecognized item in AP history. Check your APWorld version.')
    settings=dict(schema_version=4,item_schema_version=5,game='Kingdom Hearts 0.2 Birth by Sleep',randomized_world_access=True,minimal_clear_content=True,critical_available=True,starting_world=config.starting_world,goal=config.selected_goal.value,
                  goal_requirement=config.requirement.value,xp_multiplier_halves=xp.halves,mickey=xp.mickey.mode)
    key=snapshot.key
    existing=('steam',) if profile_path(root,key).exists() else ()
    choose(root,key,['epic'],existing=existing,requested='epic')
    receipt_dir='receipts'
    catalog=json.loads((assets/'catalog.json').read_text())
    transport=exe.parent/'Kh02EgsReceipt.dll'
    if digest(transport)!=catalog['transport']:raise ValueError('Epic runtime changed')
    for name,sha in catalog['mod'].items():
        target=exe.parents[3]/name
        plain_directory(target.parent)
        if not target.is_file() or target.is_symlink() or digest(target)!=sha:
            raise ValueError('Install the matching Epic mod before connecting. Missing or changed: '+name)
    remember(root,key,'epic')
    profile,meta=open_epic_profile(root,key,settings,epic_id=account,player_name=context.auth)
    directory=profile/'sessions'/secrets.token_hex(8)
    directory.mkdir()
    journals=tuple((profile/receipt_dir).glob('*.sqlite'))
    if any(p.is_symlink() for p in journals):raise ValueError('Linked receipt journal')
    associations=read_associations(journals)
    decoded=copy_and_decode(profile,directory,epic_id=account,require_closed=require_closed,decoder_script=assets/'decode_epic_save_copy.ps1')
    title_only=decoded is not None and is_owned_title_container(decoded[0],profile,meta,associations)
    if decoded is None and associations:raise ValueError('Existing receipt history is missing its save.')
    journal=profile/receipt_dir/(directory.name+'.sqlite')
    initialize(journal)
    cookie,payload=save_payload(key,history,seed_word(config,xp.halves,context.death_link_state.enabled,xp.mickey.mode),journal,None if decoded is None or title_only else decoded[0],associations)
    ready=wire(exe,profile/'saves',profile/'claims',bytes.fromhex(meta['binding']),hashlib.sha256(payload).digest())
    files={'kh02-ap-ready.bin':ready}
    if decoded:
        # A proven empty title container needs fresh gameplay with the existing
        # file still pinned to its hash, directory, binding and launch nonce.
        authorization=resume_wire(ready,decoded[1])
        if title_only:
            authorization=b'KH02ES01'+authorization[8:]
        files['kh02-ap-resume.bin']=authorization
    if not context.snapshot_is_current(snapshot):raise ValueError('AP connection changed during preparation')
    reserve_startup(root,exe,files,require_closed)
    (directory/'prepared-ready.bin').write_bytes(ready)
    (directory/'launch.json').write_text(json.dumps(dict(profile=str(profile),profile_generation=meta['generation'],
        binding=meta['binding'],mode='resume' if decoded and not title_only else 'fresh',
        container_state='title_only' if title_only else 'populated' if decoded else 'missing')))
    require_closed()
    written={}
    try:
        # Publish readiness last. Loading the game is always a player action.
        for name in sorted(files,reverse=True):
            path=exe.parent/name
            temporary=path.with_name(name+'.'+directory.name+'.tmp')
            with temporary.open('xb') as stream:
                try:
                    stream.write(files[name])
                    stream.flush()
                    os.fsync(stream.fileno())
                except BaseException:
                    stream.close()
                    temporary.unlink()
                    raise
            try:
                # Windows rename fails if the destination exists. Only complete files become visible.
                temporary.rename(path)
                written[name]=files[name]
            finally:
                temporary.unlink(missing_ok=True)
    except BaseException:
        cleanup(exe,written,require_closed)
        raise
    return SimpleNamespace(profile=profile,directory=directory,cookie=cookie,payload=payload,history=history,
        key=key,config=config,binding=meta['binding'],root=str(profile/'saves'),generation=meta['generation'],
        files=written,catalog=catalog,transport=transport,expires=struct.unpack_from('<Q',ready,24)[0])

def cleanup(exe,files,require_closed):
    require_closed()
    for name,expected in files.items():
        path=exe.parent/name
        if path.is_symlink() or (path.exists() and path.read_bytes()!=expected):raise ValueError('Startup file changed; preserving it.')
    for name in files:
        (exe.parent/name).unlink(missing_ok=True)




