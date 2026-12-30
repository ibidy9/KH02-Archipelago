"""Remember a local store choice by AP seed/player, without touching game saves.

Discovery supplies available installations. The UI asks only when choose() returns
None. Call remember() after the selected installation/account has been verified.
"""
from dataclasses import asdict
import json
from pathlib import Path

from .storage_session_candidate import scope_binding
from .steam_profiles_v187_candidate import plain_directory

PLATFORMS = frozenset(('steam', 'epic'))


def _path(root, key):
    return Path(root)/'platform-choices'/(scope_binding(key)+'.json')


def read(root, key):
    path = _path(root, key)
    plain_directory(path.parent)
    if path.is_symlink():
        raise ValueError('Platform choice must not be a link')
    if not path.exists():
        return None
    value = json.loads(path.read_text(encoding='utf8'))
    if (value.get('version') != 1 or value.get('scope') != asdict(key)
            or value.get('platform') not in PLATFORMS):
        raise ValueError('Saved platform choice does not match this seed/player')
    return value['platform']


def choose(root, key, available, *, existing=(), requested=None):
    """Resolve a choice; never auto-switch an existing seed to another store.

    existing contains platforms of validated local profiles for this exact key.
    It lets the caller recognize profiles created before this registry existed.
    """
    available, existing = frozenset(available), frozenset(existing)
    if not available <= PLATFORMS or not existing <= PLATFORMS:
        raise ValueError('Unknown game platform')
    if requested is not None and requested not in PLATFORMS:
        raise ValueError('Unknown requested platform')
    saved = read(root, key)
    if saved is None and len(existing) == 1:
        saved = next(iter(existing))
    if saved is not None:
        if requested is not None and requested != saved:
            raise ValueError(f'This seed uses {saved}; switching saves between stores is not supported')
        if saved not in available:
            raise ValueError(f'This seed uses {saved}; its game installation is unavailable')
        return saved
    if requested is not None:
        if requested not in available:
            raise ValueError('Selected game installation is unavailable')
        return requested
    if not available:
        raise ValueError('No supported game installation was found')
    if len(existing) > 1:
        return None  # Preserve both profiles and ask; never guess between runs.
    return next(iter(available)) if len(available) == 1 else None


def remember(root, key, platform):
    if platform not in PLATFORMS:
        raise ValueError('Unknown game platform')
    current = read(root, key)
    if current is not None:
        if current != platform:
            raise ValueError('This seed already has a different platform choice')
        return
    path = _path(root, key)
    plain_directory(path.parent)
    path.parent.mkdir(parents=True, exist_ok=True)
    value = dict(version=1, scope=asdict(key), platform=platform)
    # Exclusive creation prevents concurrent clients overwriting a choice.
    # Interrupted/invalid records are refused, never interpreted as a new seed.
    try:
        with path.open('x', encoding='utf8') as stream:
            json.dump(value, stream, indent=2)
    except FileExistsError:
        if read(root, key) != platform:
            raise ValueError('Another client selected a different platform')
