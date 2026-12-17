# Slow-Boom for Unreal Engine 5

Everything needed to build **Slow-Boom**, the slow-motion missile game set in Pune, in Unreal Engine 5: the full requirements document, all assets, and every level as data in Unreal units.

![Slow-Boom](docs/images/game_missile.jpg)

**This repo is the plan and the parts. It does not contain a playable Unreal project yet.** The playable original is the Godot version, [`teoarjun/slow-boom`](https://github.com/teoarjun/slow-boom).

| Start here | |
|---|---|
| [Full document](docs/SLOW_BOOM_UE5_DOCUMENT.md) | Requirements, gameplay numbers, architecture, materials, screens, tests, build order |
| [Asset catalogue](docs/ASSETS.md) | Every mesh, character and sound, with pictures |
| `assets/` | 171 static meshes, 11 rigged characters, 9 sounds, textures, HUD icons, fonts |
| `data/` | Levels, characters, mesh list, all game text |

## The reality of this project

| | |
|---|---|
| **What it is** | A build plan, exported assets and level data. Nobody has opened the files in Unreal yet |
| **Made by** | [teoarjun](https://github.com/teoarjun), directing AI |
| **AI used** | Claude Opus 5.5 in Claude Code wrote the document and the export tool. Muse was also used by the creator on the Slow-Boom project, outside these logs |
| **Tools** | Godot 4.8 (runs the original game and exports it), Python for checks, Git LFS. Unreal Engine 5.8 is the target, not a tool used so far: the development PC cannot run it |
| **Time** | 24 minutes from prompt to published repo, on 18 December 2026. The original game took about 5 hours 20 minutes the day before |
| **Not made by AI here** | The characters are free CC0 models by Quaternius, recoloured and changed by code. The font is Baloo 2 |

The prompt, unedited:

```text
i want to make this exact game in Unreal Engine 5 also, create a full document along with assets & publish into github. 
Make sure to add full requirement
```

All prompts, the timeline and the open problems of the original game: [How Slow-Boom was made](https://github.com/teoarjun/slow-boom/blob/main/docs/MAKING_OF.md).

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

The last command rebuilds the levels from the exported files and saves pictures to compare. Fonts, HUD icons and the text table are not part of this export.

## Licences

Characters: Quaternius, CC0. Font: Baloo 2, SIL OFL. Details are in [section 19](docs/SLOW_BOOM_UE5_DOCUMENT.md#19-licences).
