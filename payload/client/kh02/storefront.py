"""Select a local installation after AP has authenticated the seed and slot."""
import asyncio
from dataclasses import asdict
import json
import os
from pathlib import Path
import re

from . import platform_choice
from .steam_profiles_v187_candidate import profile_path, plain_directory


def installations():
    from .steam_discovery import discover
    from .epic_launch import epic_executables
    stores = set()
    try:
        games, _, _ = discover()
    except FileNotFoundError:
        games = []
    if games:
        stores.add('steam')
    manifests = Path(os.environ['ProgramData']) / 'Epic/EpicGamesLauncher/Data/Manifests'
    if epic_executables(manifests):
        stores.add('epic')
    return stores


def previous_stores(root, key):
    def owns(namespace):
        directory = profile_path(namespace, key)
        plain_directory(directory)
        if not directory.exists():
            return False
        marker = directory / 'profile.json'
        if marker.is_symlink() or not marker.is_file():
            raise ValueError('Existing seed folder has no valid ownership record.')
        value = json.loads(marker.read_text(encoding='utf8'))
        if value.get('scope') != asdict(key) or value.get('binding') != platform_choice.scope_binding(key):
            raise ValueError('Existing seed folder belongs to a different player or seed.')
        return True

    result = {'steam'} if owns(root) else set()
    epic = root / 'epic'
    plain_directory(epic)
    if epic.is_dir():
        for account in epic.iterdir():
            if re.fullmatch('[0-9a-f]{32}', account.name) and owns(account):
                result.add('epic')
    return result


async def ask_store(ctx):
    from kivy.uix.boxlayout import BoxLayout
    from kivy.uix.button import Button
    from kivy.uix.popup import Popup
    answer = asyncio.get_running_loop().create_future()
    row = BoxLayout(spacing=8)
    popup = Popup(title='Which copy of KH 0.2 will you play for this seed?', content=row,
                  size_hint=(.85, None), height=140, auto_dismiss=False)
    def select(value):
        if not answer.done():
            answer.set_result(value)
    for label, value in [('Steam', 'steam'), ('Epic Games Store', 'epic')]:
        button = Button(text=label)
        button.bind(on_release=lambda _, value=value: select(value))
        row.add_widget(button)
    closed = asyncio.create_task(ctx.exit_event.wait())
    try:
        popup.open()
        await asyncio.wait([answer, closed], return_when=asyncio.FIRST_COMPLETED)
        return None if closed.done() else answer.result()
    finally:
        popup.dismiss()
        closed.cancel()
        answer.cancel()


async def select_store(ctx, root, *, detect=installations, ask=ask_store):
    key = ctx.current_snapshot().key
    available = await asyncio.to_thread(detect)
    previous = previous_stores(root, key)
    selected = platform_choice.choose(root, key, available, existing=previous)
    if selected is None:
        selected = await ask(ctx)
        if selected is None:
            return None
        platform_choice.choose(root, key, available, existing=previous, requested=selected)
    if ctx.current_snapshot().key != key:
        raise ValueError('The connected AP seed changed during storefront selection.')
    # Preparation records the choice after verifying the selected installation.
    return selected
