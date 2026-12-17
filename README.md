# Slow-Boom for Unreal Engine 5

Everything needed to build **स्लो-बूम (Slow-Boom)**, the slow-motion missile game set in Pune, in Unreal Engine 5: the full requirements document, all assets, and every level as data in Unreal units.

![Slow-Boom](docs/images/game_missile.jpg)

**This repo is the plan and the parts. It does not contain a playable Unreal project yet.** The playable original is the Godot version, [`teoarjun/slow-boom`](https://github.com/teoarjun/slow-boom).

| Start here | |
|---|---|
| [Full document](docs/SLOW_BOOM_UE5_DOCUMENT.md) | Requirements, gameplay numbers, architecture, materials, screens, tests, build order |
| [Asset catalogue](docs/ASSETS.md) | Every mesh, character and sound, with pictures |
| `assets/` | 171 static meshes, 11 rigged characters, 9 sounds, textures, HUD icons, fonts |
| `data/` | Levels, characters, mesh list, Hindi text |

## Get the files

Assets are stored with Git LFS. Without it you get small text files instead of models.

```bash
git lfs install
git clone https://github.com/teoarjun/slow-boom-unreal.git
```

Then follow [section 4.3](docs/SLOW_BOOM_UE5_DOCUMENT.md#43-first-import-test): import three test files and check them before importing the rest.

## Export the assets again

Only needed if the Godot game changes. Copy `tools/godot_export/` to `tools/` in a copy of the Godot project, then run:

```bash
godot --headless --path . --import
godot --path . res://tools/export.tscn -- --out=/path/to/slow-boom-unreal/assets
godot --path . --resolution 1600x900 res://tools/verify.tscn -- --out=/path/to/slow-boom-unreal/assets --shots=/existing/folder
```

The last command rebuilds the levels from the exported files and saves pictures to compare. Fonts, HUD icons and the Hindi text table are not part of this export.

## Licences

Characters: Quaternius, CC0. Font: Baloo 2, SIL OFL. Details are in [section 19](docs/SLOW_BOOM_UE5_DOCUMENT.md#19-licences).
