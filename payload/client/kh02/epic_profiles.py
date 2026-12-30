"""Experimental Epic profile adapter; no installation, discovery or save adoption.

Reuse the existing AP scope/profile registry inside a separate storefront/account
namespace. An account ID is an explicit verified input, never a guessed login.
"""
import json
from pathlib import Path
import re
from client.kh02.steam_profiles_v187_candidate import open_profile, plain_directory, profile_path

EPIC_BUILD = 'e4a9e731be7b58012dc8f189f3a033c0828aba4116405dba08122c934a17fa05'


def account_id(value):
    if type(value) is not str or not re.fullmatch('[0-9a-f]{32}', value) or int(value,16)==0:
        raise ValueError('Explicit nonzero Epic account identity required')
    return value


def verify_account(profile, epic_id):
    expected = dict(version=1,storefront='epic',account_id=account_id(epic_id))
    marker = Path(profile)/'epic-account.json'
    if marker.is_symlink() or not marker.is_file() or json.loads(marker.read_text()) != expected:
        raise ValueError('Epic account/profile ownership differs; no save adoption')


def open_epic_profile(root, key, slot_data, *, epic_id, player_name):
    selected = account_id(epic_id)
    namespace = Path(root)/'epic'/selected
    plain_directory(namespace)
    expected = profile_path(namespace,key)
    existed = expected.exists()
    if existed:
        verify_account(expected,selected)
    path, metadata = open_profile(namespace,key,slot_data,player_name=player_name)
    if not existed:
        with (path/'epic-account.json').open('x',encoding='utf8') as f:
            json.dump(dict(version=1,storefront='epic',account_id=selected),f,indent=2)
    return path, metadata
