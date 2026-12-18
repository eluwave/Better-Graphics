# Better Graphics

Better Graphics for Sword Art Online Fatal Bullet bundles the graphics Blueprint, replacement assets and hair palette fix in one UE4SS mod. Requires Steam Fatal Bullet 1.9.0 and Fatal Bullet UE4SS `17e30d5c`.

## Install or upgrade

1. Close the game. If upgrading, move `BPBetterGraphics_5_P.pak` and `BPBetterGraphics_5_P.sig` out of `SAOFB/Content/Paks/LogicMods` and outside the game's Paks tree.
2. Extract the ZIP into `SAOFB/Binaries/Win64/ue4ss/Mods/`, replacing the old BetterGraphics files. The PAK, SIG and enabled.txt belong directly inside BetterGraphics, alongside the dlls folder.
3. Restart the game. Other Blueprint mods can keep using BPModLoaderMod. Better Graphics starts its own actor.

To disable the entire mod, remove `BetterGraphics/enabled.txt` and restart. To uninstall, remove the BetterGraphics folder. If the old PAK remains in LogicMods, the DLL leaves Blueprint loading to BPModLoaderMod to avoid duplicates.

[Build and troubleshooting](https://github.com/eluwave/Better-Graphics/blob/main/BUILD.md) · [Discord](https://discord.gg/7DDZ8G7eH8)
