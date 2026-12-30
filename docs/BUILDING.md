# Source and offline checks

The repository contains the APWorld under worlds/kh02 and the extracted client under payload. The two mods' settings and Lua scripts are in mods. The public tracker is in poptracker/kh02-ap. The code walkthrough and cheatsheet describe the earlier Steam review. Some paths in those historical notes have changed.

## Verify a release

Use Windows and Python 3.13. Place the five release files in a delivery directory beside the repository. Run these commands from the repository root in PowerShell.

    python -B tools/verify_release.py ../delivery
    $env:PYTHONPATH = "payload"
    python -B -m unittest discover -s tests

The verifier compares the archives and nested client with the source, checks the game mod catalogs and selects each Steam runtime offline. It uses temporary directories. No game, AP server or installed mod is needed.

## Native code

The gameplay code is provided as the actual assembled inputs for each store. Steam has separate fresh and resume variants for four starting worlds. Epic has a shared gameplay DLL and its own startup. The duplicate files preserve the exact inputs per variant.

Use Zig 0.16.0 on Windows. tools/native-commands.json contains argument arrays for each gameplay variant and Epic startup. Execute from the repository root with Zig on PATH. Use a separate output folder for each command, retaining the DLL basename after -o. Steam variants all produce Kh02FreshTransport.dll. For Steam startup run

    python tools/build_ue4ss_startup.py --zig <zig.exe> --output <new-directory>

The Steam UE4SS host builds with tools/build_ue4ss_host.py. Epic uses native/epic/host/tools/build_ue4ss_host.py. Both require an x64 MSVC developer environment, the KH-compatible UE4SS SDK, its ImGui and Zydis dependencies, and a matching UE4SS import library. See --help for arguments. Each store's native folder includes its runtime-catalog.json. Stage matching transports relative to the catalog before compiling the host.

## Distribution boundary

This checkout does not provide a one-command build from scratch. The external UE4SS framework, cooked game paks and Python SQLite runtime are binary inputs supplied in the release downloads. The client manifest covers the nested payload archive and its members. The host checks approved runtime hashes. Compiling the same code can change Windows build IDs. Rebuilding requires updating the corresponding catalogs, host, mod inventories and client manifest and retesting the resulting packages. Never bypass these checks to substitute DLLs.
