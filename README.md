# Kingdom Hearts 0.2 Archipelago Randomizer

An Archipelago multiworld randomizer for **Kingdom Hearts 0.2 Birth by Sleep – A Fragmentary Passage**, included in Kingdom Hearts HD 2.8 Final Chapter Prologue.

Find abilities, magic, world access, wardrobe pieces, and other rewards throughout your game—or receive them from friends playing other games in the same multiworld.

**Windows public beta for Steam and Epic Games Store**

## Features

- **Randomized rewards:** treasure chests, objectives, Castle gears, boss encounters, world exits, Lingering Memories, and level checks from 51 through 70.
- **Ability unlocks:** Cartwheel, Barrier, Counter Blast, Aerial Recovery, Doubleflight, Air Slide, Shotlock, and Spellweaver.
- **Progressive magic:** unlock Firaga, Blizzaga, and Thundaga, then their corresponding Grand Magic. Curaga is a separate unlock.
- **Independent world access:** find access to Castle Town, The World Within, Forest of Thorns, and Depths of Darkness. The starting world defaults to random. You can choose a specific world in your YAML.
- **Starting loadout options:** choose which abilities and spells you begin with. Random starts only include Depths if you begin with Cartwheel or Barrier.
- **Two goals:** defeat Demon Tide or Zodiac Phantom at the end of the boss rush. Choose Wayfinders, Zodiac relics, or complete wardrobe sets as the goal-unlock requirement.
- **Wardrobe randomization:** all 51 unlockable pieces are included. Objectives are checks independent of their original wardrobe rewards.
- **Wardrobe-set goal:** collect one complete three-piece set in each category: head, arms, back, and pattern.
- **Randomized HP and MP bonuses**, maps, Zodiac relics, and consumables.
- **Clear-data content from the start:** extra chests, objectives, and Lingering Memories are available without a completed vanilla save.
- **In-game AP notifications** for received items and items found for other players.
- **Optional Mickey randomization:** keep his normal behavior, unlock him for Depths, or unlock him for all worlds.
- **XP multiplier, repeatable boss consumable rewards, optional Stun and MP Recharge traps, and DeathLink.**
- **Critical available from the start**, with client commands to change difficulty during a run.
- **Separate AP saves for each seed**, world restarts, and retries for Castle's Demon Tower, Phantom Aqua 3, the Forest Ivy Rail, and the final Forest Darkside.
- **PopTracker support:** an overview, world maps and checks, objectives, and wardrobe sets.

In multiworlds, `local_consumables_percentage` and `local_wardrobe_percentage` each default to **50%**. Each setting keeps a random share of that pool in your world, rounded down. The rest can appear anywhere. Set either to 0 to leave placement unrestricted or 100 to keep all eligible items local. Progression wardrobe pieces, traps, and items explicitly set to non-local are exempt.

The YAML also lets you prevent important items from being placed behind Zodiac Phantom when that difficult fight is optional.

## Downloads

Use the [release downloads](https://github.com/ibidy9/KH02-Archipelago/releases) for Windows. Install one APWorld and the mod for the copy of KH 2.8 you play.

| Download | Who needs it |
| --- | --- |
| `kh02.apworld` | Players and seed generators. Includes the KH 0.2 Client for both stores. |
| `kh02-steam-mod.zip` | Steam players |
| `KH02-Epic-Mod.zip` | Epic Games Store players |
| `kh02-poptracker-0.4.14.zip` | Optional tracker for either store |
| `PLAYER-INSTALL.txt` | Offline instructions |

Use [Archipelago](https://github.com/ArchipelagoMW/Archipelago/releases) 0.6.8 for the tested setup. GitHub's source archives are for developers. UE4SS is included in each mod.

## Install the mod

Run 0.2 once through your store before installing so the game creates its local data. Close the game and client. If updating, back up your old mod and replace the KH02 AP files together with the APWorld. Keep your saves. Check any file conflicts with other mods first, especially `dinput8.dll`, `dwmapi.dll` and an existing UE4SS install.

- **Steam** — Browse local files for KH 2.8. Open **KINGDOM HEARTS 0.2 Birth by Sleep**. Extract the Steam ZIP here, merging `Binaries` and `Content`.
- **Epic** — Open the KH 2.8 installation folder. Extract the Epic ZIP here, **one level above** `KINGDOM HEARTS 0.2 Birth by Sleep`. That folder is already in the ZIP.

Check inside the 0.2 folder for `Binaries\Win64\Mods\KH02ReceiptHost\dlls\main.dll` and both AP paks in `Content\Paks\~mods`. Epic also has `Binaries\Win64\Kh02EgsReceipt.dll`. If you play both copies, install each mod only in its own game folder.

## Set up Archipelago

1. In Archipelago Launcher, choose **Install APWorld** and select `kh02.apworld`. Restart the launcher afterward.
2. Use **Options Creator** to create a YAML for **Kingdom Hearts 0.2 Birth by Sleep**. Choose your player name, starting loadout, goal, and other settings.
3. Give that YAML to the person generating your multiworld, or use it to generate your own. **The generator also needs this APWorld installed.**
4. Host the generated seed and keep the server address, port, and your exact player name.
5. For [PopTracker](https://github.com/black-sliver/PopTracker/releases) 0.34.1 or newer, put its ZIP in your PopTracker `packs` folder without extracting it, then select the KH 0.2 pack.

## Starting a session

1. Sign in to the store you want to use. Keep 0.2 closed.
2. Open **KH 0.2 Client** in Archipelago Launcher. Connect with your server address (host:port), player name and any room password.
3. If both games are detected, choose Steam or Epic when asked. The client remembers the choice locally for that seed and player. Use the same store and account when resuming.
4. Wait for **AP is prepared**. Launch KH 2.8 through the selected store and choose 0.2. Accept the system data prompt if it appears.
5. Wait at the title screen for **AP is attached**. Choose **New Game** for a fresh seed. To resume, load your AP save. If you see your vanilla saves, stop and close the game.
6. Keep the client open. If using PopTracker, connect to the same room and player.

If Epic isn't detected, put the full path of the collection folder containing `KINGDOM HEARTS 0.2 Birth by Sleep` on one line in `%LOCALAPPDATA%\KH02AP\epic-folder.txt`. Restart the client. Remove that override when it's no longer needed.

## Saves and ending a session

AP uses its own seed-specific saves. Existing vanilla saves are not used for an AP run. If you see your vanilla saves, stop before loading one and check that the client was prepared and attached.

When finished, **close the game normally, then close the client**. The mod stays installed for your next AP session. Closing the client alone does **not** disable the mod.

If you close the client first, its window stays open while it waits for the game to close. Close the game normally and let cleanup finish. If cleanup reports an error, keep the message and recovery files for troubleshooting.

**Open a fresh KH client window for each new game session.** Reconnecting an old window does not prepare another game launch.

## Switching between AP and vanilla

To play vanilla, first close the game normally, let the client finish cleanup, and close the client. Open the **KINGDOM HEARTS 0.2 Birth by Sleep** installation folder.

Create a folder **outside the game installation**, such as `KH02 AP disabled` on your Desktop. Make `paks` and `loaders` folders inside it, then move these four files:

| From | File | Move into |
| --- | --- | --- |
| `Content\Paks\`mods` | `KH02_AP_RestartPrototype_P.pak` | Your backup's `paks` folder |
| `Content\Paks\`mods` | `TresGame-WindowsNoEditor_99_P.pak` | Your backup's `paks` folder |
| `Binaries\Win64` | `dinput8.dll` | Your backup's `loaders` folder |
| `Binaries\Win64` | `dwmapi.dll` | Your backup's `loaders` folder |

Launch normally **without the KH client** to use your vanilla saves. Move the files rather than deleting them, and leave all saves, AP profiles, and other files alone. Removing only the paks does not disable the native AP loaders. If another mod shares these loaders, disabling them may disable that mod too.

**To return to AP:** with the game closed, move each file back to its original folder. Don't overwrite an unexpected existing file. Open a fresh KH client, connect to your seed, and wait for **“AP is prepared”** before launching. Your AP saves remain in their seed profile throughout.

## Removing old seed saves

Each seed and player slot has its own profile. Keep the save files and item history together. Never copy a single slot between stores or seeds. Reconnecting to the same seed reuses it; playing new seeds adds more folders. The client never deletes old profiles automatically.

1. Close the game normally, let cleanup finish, then close the KH client.
2. Paste `%LOCALAPPDATA%\KH02AP\profiles` into File Explorer's address bar.
3. For Epic, first open `epic` and the account folder. Find the seed you no longer want. Folder names start with the seed name, followed by the player slot (`P1`, for example) and an identifier. Open `profile.json` in Notepad and check its `label` for the seed and player name. Don't edit it.
4. Move the **entire seed folder** somewhere else to keep a backup, or delete that folder if you are finished with it.

Keep the folder intact when backing it up: saves and item-receipt history belong together. Don't delete individual files inside a profile to troubleshoot a run you want to keep. Removing a profile removes that seed's local progress, not its server-side checks, and does not affect vanilla saves or other seed profiles. To resume a backed-up profile, restore the whole folder to its original location while the game and client are closed; don't merge it with a newly created profile.

## Changing difficulty

Enter one of these commands in the KH client:

```text
/difficulty beginner
/difficulty standard
/difficulty proud
/difficulty critical
```

Wait for confirmation, then **reload your AP save**. Difficulty changes apply on loading, not immediately during gameplay. Use `/difficulty status` to check your selection and `/help` for available commands.

The Mines entrance requires Doubleflight. Before you receive it, the entrance stays locked and displays a reminder when you approach.

## Known limitations

- Demon Tide is only accessible when Demon Tide is the selected goal.
- Objective 51 is not available as an AP check and cannot be completed in this randomizer.
- Mickey's navigation outside Depths can be imperfect. He can warp to catch up, but may remain outside some boss barriers while still assisting.
- Very long item or player names can extend beyond the popup background.
- Tracker map positions are guides; please report any remaining misplaced markers.

## Reporting issues

Include your store, Archipelago version, current world, save slot and the steps that led to the issue. For attachment problems, include the relevant lines from KH02Client logs in Archipelago's logs folder. Remove passwords, addresses, account identifiers and personal paths before posting. Keep your profile intact.

## Credits

OpenAI Codex generated most of the implementation and assisted with investigation, testing tools, and debugging. The maintainer designed the randomizer settings and logic and performed extensive manual in-game testing. The maintainer reviewed the main Steam implementation paths before the Epic port and discussed their behavior, safety checks, and failure handling. The scope and limits are recorded in [the code walkthrough](docs/CODE-WALKTHROUGH.md); the later Epic changes were tested separately and were outside that walkthrough.

Built for [Archipelago](https://archipelago.gg/) and [PopTracker](https://github.com/black-sliver/PopTracker). Wardrobe and Wayfinder reference artwork was sourced from [KHWiki](https://www.khwiki.com/). Kingdom Hearts and its game assets belong to their respective owners. This is an unofficial fan project.

Magic and map icons in PopTracker are sourced from [Kingdom Hearts Re:Collection](https://televo.github.io/kingdom-hearts-recollection/), maintained by Televo. Individual asset sources are recorded in the pack; underlying game artwork remains the property of its respective owners.

## License

Original project code is available under the [MIT License](LICENSE). Third-party code retains its own license. Kingdom Hearts artwork, names, and other game assets are not covered by this project's MIT license and remain the property of their respective owners.

## Source and contributions

For a quick guide to the implementation, see the [code-review cheatsheet](docs/CODE-REVIEW-CHEATSHEET.md).

See [BUILDING.md](docs/BUILDING.md) for source layout and build instructions, [CONTRIBUTING.md](CONTRIBUTING.md) for development guidelines, and [third-party notices](THIRD_PARTY_NOTICES.md) for attribution.
