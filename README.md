# Better Graphics

UE4SS companion for Better Graphics in Sword Art Online: Fatal Bullet. It removes `BrightModulationColor` from the `HairBase00` palette in memory, without replacing `MeshVisualCustomizeData` or touching any other palette.

## Install

Requires UE4SS for Fatal Bullet, build `17e30d5c`. Download the ZIP from [Releases](https://github.com/eluwave/Better-Graphics/releases) and extract it into `SAOFB/Binaries/Win64/ue4ss/Mods`. You should have `BetterGraphics/dlls/main.dll` and `BetterGraphics/enabled.txt`. Restart the game.

Keep the Better Graphics Blueprint mod and your existing color mods installed. This download contains only the runtime patch. If a replacement asset puts another parameter after `BrightModulationColor`, the patch skips it so the remaining colors keep their original values. Check `ue4ss/UE4SS.log` for `[Better Graphics]`.

To disable it, remove `BetterGraphics/enabled.txt` and restart the game.

## Build

Use MSVC x64, Git, UE4SS source at `17e30d5c` with its Unreal submodule initialized, and the matching Shipping x64 DLL.

```powershell
.\build.ps1 -Ue4ssSource 'C:\src\RE-UE4SS' -Ue4ssDll 'C:\game\ue4ss\UE4SS.dll'
```

## Credits

- **eluwave** for Better Graphics.
- **UE4SS Team** for developing and maintaining UE4SS.

[SAO Modding Discord](https://discord.gg/7DDZ8G7eH8)
