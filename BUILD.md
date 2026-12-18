# Build & patch notes

## Build

Use MSVC x64, Git, and Fatal Bullet UE4SS source at `17e30d5c`. Initialize the `deps/first/Unreal` submodule and use the matching Shipping x64 `UE4SS.dll`.

```powershell
.\build.ps1 -Ue4ssSource 'C:\src\RE-UE4SS' -Ue4ssDll 'C:\game\ue4ss\UE4SS.dll' -PakDirectory 'C:\mods\graphics'
```

Supply the directory containing the matching BPBetterGraphics_5_P.pak and BPBetterGraphics_5_P.sig. Both files are copied unchanged. The script writes the ZIP to `dist/`. Pass `-ModsDirectory` to also install into an existing UE4SS Mods directory.

## Runtime checks

- The DLL uses the Steam 1.9.0 PAK platform and checks the executable before mounting. Keep the original PAK name and embedded Content mount point.
- Look for `[Better Graphics] Mounted` and `[Better Graphics] Spawned` in UE4SS.log. Check the title screen, enter a map, travel, and reload the same map. Expect one graphics actor per active world.
- If the log reports a legacy install, move the old pair outside Content/Paks and restart. Restart after any change to the PAK. Live reloading cannot undo replacements already loaded by the game.

## Hair palette behavior

- Removes `BrightModulationColor` from `HairBase00` in memory. It doesn't replace `MeshVisualCustomizeData` or modify other palettes.
- If a replacement asset puts another parameter after `BrightModulationColor`, the patch skips it to preserve the remaining colors.
- Check `ue4ss/UE4SS.log` for `[Better Graphics]`. To disable the patch, remove `BetterGraphics/enabled.txt` and restart the game.

## Credits

- **eluwave** — Better Graphics.
- **Sol 6.2**
- **UE4SS Team** — UE4SS.
