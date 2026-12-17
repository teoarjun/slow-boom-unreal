# Slow-Boom (स्लो-बूम) in Unreal Engine 5: full requirements and build document

This document has everything needed to build the same game in Unreal Engine 5: what to install, what the game must do, every gameplay number, how to structure the Unreal project, and which file in this repo supplies each asset.

The source of truth is the finished Godot 4.8 prototype, [`teoarjun/slow-boom`](https://github.com/teoarjun/slow-boom), version 0.1.0, commit `54a5323`. All numbers here were read from its code and converted to Unreal units.

| Menu | Aiming |
|---|---|
| ![Menu](images/game_menu.jpg) | ![HUD](images/game_hud.jpg) |
| **Steering the missile** | **Explosion** |
| ![Missile](images/game_missile.jpg) | ![Explosion](images/game_explosion.jpg) |

## Contents

1. [The game in one page](#1-the-game-in-one-page)
2. [What you need](#2-what-you-need)
3. [Requirements](#3-requirements)
4. [Importing the assets](#4-importing-the-assets)
5. [Project setup](#5-project-setup)
6. [Architecture](#6-architecture)
7. [Gameplay specification](#7-gameplay-specification)
8. [Levels](#8-levels)
9. [Characters and animation](#9-characters-and-animation)
10. [Look: materials, light and effects](#10-look-materials-light-and-effects)
11. [Sound](#11-sound)
12. [Screens and HUD](#12-screens-and-hud)
13. [Saving and graphics quality](#13-saving-and-graphics-quality)
14. [Performance](#14-performance)
15. [Tests](#15-tests)
16. [Building for each platform](#16-building-for-each-platform)
17. [Build order](#17-build-order)
18. [Risks and open decisions](#18-risks-and-open-decisions)
19. [Licences](#19-licences)

---

## 1. The game in one page

A third-person action game set in bright, cartoon Pune streets. The hero carries one weapon, a missile launcher. When a missile is fired, time slows down, the camera rides behind the missile, and the player steers it by hand into a group of goons. Vehicles and gas cylinders set each other off, buildings fall apart, and the more goons one missile beats, the more stars it earns.

| | |
|---|---|
| **Genre** | Single-player third-person action |
| **Main platform** | Phones in landscape (Android, then iPhone). Also plays on PC with mouse, keyboard or gamepad |
| **Length** | Three missions of 150, 180 and 240 seconds |
| **Language** | Hindi, all text |
| **Violence** | No blood. A beaten goon flies off and dissolves into sparks |
| **Story** | Criminals have taken the airport. Fight through two streets, then defuse the bomb without hurting the hostages |

**One turn of play:** aim → fire → steer in slow motion → explosion and chain reaction → stars → time returns to normal.

**Included:** menu with five heroes, intro, three missions, results, touch controls, saving, three graphics levels.

**Not included, because the original does not have them:** multiplayer, shop, ads, accounts, online scores, music, voice, other weapons, a pause menu.

---

## 2. What you need

### 2.1 Engine version

Use **Unreal Engine 5.8**, with its latest hotfix. It was released on 17 June 2026. Unreal 5.9 appeared on 10 December 2026; stay on 5.8 unless you need something from 5.9, and do not change version halfway through. Google Play accepts uploads only from 5.7 or newer [[1]](#sources).

### 2.2 Development computer

These are Epic's recommended figures [[2]](#sources)[[3]](#sources).

| Part | Windows (best choice) | Linux |
|---|---|---|
| System | Windows 11; at least Windows 10 22H2 | Ubuntu 22.04 |
| Processor | Quad-core, 2.5 GHz or faster | Same |
| Memory | 32 GB | 32 GB |
| Graphics card | DirectX 12, 8 GB or more | GeForce 2080 class, 8 GB or more, driver 570 or newer |
| Compiler | Visual Studio 2026 | clang 20.1.8 (the engine's v26 toolchain) |

Epic gives no minimum memory figure. Treat 16 GB as a practical floor for a project this small, with slow C++ builds. Keep about 200 GB of SSD space free for the engine, phone tools and build cache; this is an estimate, not an Epic figure.

### 2.3 Phone builds

| | Android [[1]](#sources) | iPhone and iPad [[4]](#sources) |
|---|---|---|
| Tools | Android Studio Koala 2024.1.2 Patch 1, NDK r27c, build-tools 35.0.1, OpenJDK 21.0.3 | A Mac with macOS 15 and Xcode 26.1.1 |
| SDK | Target API 35, compile with at least 34, install on 26 and up | iOS SDK 26, target iOS 17 or later |
| Oldest device | Android 8, 64-bit Arm | iPhone 11 |
| Account | Google Play developer account, to publish | Apple developer account |

Unreal's **Turnkey** (Platforms menu) can install the Android tools.

### 2.4 Other software

| Software | Why |
|---|---|
| Git and Git LFS | This repo and every `.uasset` file |
| Blender 4 or newer | Only if a mesh needs changing |
| Godot 4.8-stable | Optional: play the original beside your version, or export assets again |

### 2.5 Skills

- Unreal C++: movement, traces, timers, subsystems
- Blueprints and UMG for screens
- Materials, including a Custom HLSL node
- Niagara, at a basic level
- One Hindi reader to check text on screen

One person with all of these can build it. No modelling, animation or sound work is needed.

### 2.6 Unreal plugins

| Plugin | State | Use |
|---|---|---|
| Interchange Framework and Interchange Editor | On | glTF import |
| Enhanced Input | On | Controls |
| Niagara | On | Effects |
| Android or iOS platform support | On | Phone builds |
| Chaos Destruction, Geometry Collections | Not used | Buildings use the cell system in 7.9 |
| Online Subsystem, OpenXR and others you do not use | Off | Smaller app |

---

## 3. Requirements

**Must** means the game is not finished without it. **Should** means it may follow after the first playable version. The last column points to the exact rules; each row is also its own acceptance check.

### 3.1 Functional

| ID | Requirement | Level | Details |
|---|---|---|---|
| **Flow** | | | |
| F-01 | The menu shows the title, three missions with best stars, the hero, a hero picker, graphics choice and a start button | Must | 12.2 |
| F-02 | The menu preselects the first mission that has no stars | Must | 12.2 |
| F-03 | Starting mission 1 for the first time in a session plays a skippable four-caption intro over the airport | Must | 12.3 |
| F-04 | A mission ends in a result card with stars, four statistics and buttons for next, again and menu | Must | 12.5 |
| F-05 | R restarts the mission, Esc returns to the menu | Must | 7.1 |
| **Hero** | | | |
| F-10 | The hero walks, sprints and jumps relative to the camera, and turns to face the way they run | Must | 7.2 |
| F-11 | Health is 100 and refills after 4 seconds without damage | Must | 7.2 |
| F-12 | Holding V shows the hero from the front | Should | 7.4 |
| F-13 | Five heroes can be chosen; they differ only in looks | Must | 9.1 |
| **Missile** | | | |
| F-20 | Firing launches one missile from the launcher towards the crosshair | Must | 7.3 |
| F-21 | The player steers with mouse, keys, stick or thumb, at full speed even while the world is slow | Must | 7.3 |
| F-22 | Firing again in flight detonates the missile on the spot | Must | 7.3 |
| F-23 | Sprint boosts the missile and burns fuel faster | Must | 7.3 |
| F-24 | The missile explodes on contact, within 80 cm of a person, or when fuel runs out | Must | 7.3 |
| F-25 | Only one missile exists at a time, and the hero cannot move or be hurt until its chain has finished | Must | 7.5 |
| **Slow motion** | | | |
| F-30 | Time eases to 0.3 in flight, 0.14 then 0.38 in an explosion, and back to 1 | Must | 7.5 |
| F-31 | A meter drains in flight; when it is empty, flight runs at 0.75 | Must | 7.5 |
| F-32 | Sound pitch drops with time | Must | 11 |
| **Destruction** | | | |
| F-40 | Every explosion can set off vehicles, which explode after a short fuse and set off others | Must | 7.8 |
| F-41 | Buildings lose the cells an explosion touches, and cells without support fall | Must | 7.9 |
| F-42 | Flying building pieces beat goons and hurt hostages | Must | 7.10 |
| F-43 | Landmarks, walls and the gate never break | Must | 8 |
| **Goons and hostages** | | | |
| F-50 | Goons patrol, shoot slow visible bullets when they see the hero, and raise their hands while a missile flies | Must | 7.6 |
| F-51 | Any explosion or building piece that reaches a hostage loses the mission | Must | 7.7 |
| **Goals** | | | |
| F-60 | Beating 75% of goons opens the gate; walking through wins (missions 1 and 2) | Must | 7.11 |
| F-61 | Beating 80% arms the defuse ring; standing in it for 3 seconds wins (mission 3) | Must | 7.12 |
| F-62 | A mission is lost on time, health, missiles, a hurt hostage or a hit bomb | Must | 7.1 |
| F-63 | Stars are given per missile and per mission | Must | 7.13 |
| F-64 | A marker shows the way to the open gate or armed bomb, with the distance in metres | Must | 12.4 |
| **Input and saving** | | | |
| F-70 | Mouse and keyboard, gamepad and touch all play the whole game | Must | 7.14 |
| F-71 | Hero, best stars and graphics choice are saved | Must | 13 |
| F-72 | Until the player picks a graphics level, the game lowers it by itself when slow | Must | 13 |

### 3.2 Quality

| ID | Requirement | Level |
|---|---|---|
| Q-01 | 60 fps on a mid-range phone at Medium, also during a full chain; never below 30 fps. Agree the exact test phone before starting | Must |
| Q-02 | Landscape only. Layout works from 16:9 to 20:9 and keeps clear of notches | Must |
| Q-03 | All Hindi text joins correctly, with no boxes or broken conjuncts: check क्ष, त्र, ऊँ, र्ट | Must |
| Q-04 | The same shot in both versions gives a similar result: goons beaten within one, same win or loss | Must |
| Q-05 | Screens match the original images in `docs/images` in colour and layout | Must |
| Q-06 | Plays fully offline, with no account and no data collection | Must |
| Q-07 | No crash or growing memory after playing each mission ten times in a row | Must |
| Q-08 | Android download under 200 MB. This is a proposed target; measure an empty packaged project first | Should |
| Q-09 | No characters, logos or assets from other games | Must |

---

## 4. Importing the assets

### 4.1 What is in the repo

| Folder | Contents |
|---|---|
| `assets/meshes` | 171 static meshes: vehicles, props, landmarks, weapons, effects, level pieces, building cells |
| `assets/characters` | 11 rigged characters, each with the same 62-bone skeleton and 10 clips |
| `assets/audio` | 9 sounds |
| `assets/textures`, `assets/ui`, `assets/fonts` | Noise, soft dot, ground shade, HUD icons, Baloo 2 |
| `data/levels` | Every object of each mission and the menu, in Unreal centimetres |
| `data/characters.json` | Names, scale, weapon attachment |
| `data/strings_hi.csv` | All 78 Hindi interface texts with English meanings, ready for a String Table |
| `data/mesh_catalog.json` | Size, triangles and tint slots of each mesh |

[ASSETS.md](ASSETS.md) lists every file, with pictures.

![Left: the original game. Right: the same view rebuilt only from this repo's files](images/export_check.jpg)

*Left: the original game. Right: the same views rebuilt only from the files in this repo, to prove that shapes, colours, positions and weapon grips are right. Outlines, shop names and the ground shade are missing on the right because Unreal draws those at run time.*

This check was made in Godot. **The files have not yet been opened in Unreal**, so do test 4.3 before importing everything.

### 4.2 Axes and units

The meshes are already turned so that after Unreal's normal glTF import:

- Static meshes **face +X**, with +Y to the right and +Z up.
- Characters **face +Y**, like Unreal's own mannequin. Turn the mesh component by -90° yaw, as usual.
- One glTF metre becomes 100 cm. Leave import scale at 1.

To convert anything else you read in the Godot code:

```text
Unreal X =  -Godot z × 100      Unreal yaw (degrees) = -Godot yaw (degrees)
Unreal Y =   Godot x × 100
Unreal Z =   Godot y × 100
```

### 4.3 First import test

Import only these and check them before anything else.

| File | Pass when |
|---|---|
| `SM_Missile` | The red nose points along +X; the mesh is about 133 cm long |
| `SM_ColourCheck` | Along **+Y**: white, grey, red, yellow, indigo, grey, grey. The second box, seen through a plain Unlit material with Vertex Color → Emissive, matches a flat colour `#808080` beside it |
| `SK_Meera` | One skeleton of 62 bones, 10 clips, 189 cm tall, standing on the ground |

If the colour check is **too bright**, Unreal kept the colours sRGB-encoded: apply `pow(VertexColor.rgb, 2.2)` in `MF_VertexColour` (10.2). If the meshes are **plain white**, set the import pipeline's *Vertex Color Import Option* to *Replace*. If they are still white, the importer dropped the colours: open the GLB in Blender and export FBX.

### 4.4 Import settings

| Asset | Settings |
|---|---|
| Static meshes | Nanite off. Lightmap UVs off. Vertex colours: Replace. **Full Precision UVs on**, because UV0 and UV1 hold data. No automatic collision, except as 4.5 says |
| Characters | First `SK_Meera` with a new skeleton, then all others onto that skeleton. Import the clips once, from Meera |
| Textures | `T_Grain` and `T_SunShade_*`: sRGB off. UI textures: UI group, no mipmaps |
| Sounds | `S_Whoosh`: looping on |
| Fonts | One composite Font asset with the three TTF files as typefaces SemiBold, Bold and ExtraBold |
| Text | Create a String Table `ST_Game`, then import `data/strings_hi.csv` |

**Extra data in the meshes.** Vertex alpha is the finish: 1 = matte, 0.5 = glossy, 0 = self-lit. UV0.x is the tint slot (10.3). UV1 is a smoothed normal for the outline (10.5).

### 4.5 Collision

Use simple boxes, never the mesh shape. The level files list every fixed box under `collision_boxes`. Vehicles, buildings, gate and bomb use the sizes in section 7. Trees, stalls and scooters already have their boxes in the list; lamps, pots and kerbs have none.

---

## 5. Project setup

Create a **C++, Games, Blank** project named `SlowBoom`, target *Mobile*, quality *Scalable*, no starter content. Put this repo's `assets` and `data` under `SourceAssets/`, outside `Content/`.

### 5.1 Content folders

```text
Content/SlowBoom/
  Characters/  Meshes/  Materials/  VFX/  Audio/  Textures/  UI/  Fonts/
  Data/      ST_Game, DA_Mission_L1..L3, DA_Menu, DA_Hero_*, DA_Tuning
  Maps/      Menu, Mission
Source/SlowBoom/
  Core/  Player/  Weapons/  World/  AI/  Camera/  UI/  Tests/
```

### 5.2 Project settings

| Setting | Value | Why |
|---|---|---|
| Mobile rendering | Vulkan and Metal, Forward shading, Mobile HDR on | Glow and colour grading need HDR |
| Anti-aliasing, mobile | MSAA 4x | Clean outlines, as in the original |
| Lumen, Nanite, Virtual Shadow Maps, ray tracing, Substrate | Off | Not needed for flat cartoon light |
| Global illumination and reflections | None | Same |
| Static lighting | Off | Shade is baked at run time (10.6) |
| Auto exposure, motion blur, ambient occlusion, lens flare | Off | They change the flat colours |
| Orientation | Sensor Landscape | Q-02 |
| Default touch interface | None | The game draws its own |
| Aspect ratio axis constraint | **Maintain Y-Axis FOV** | Wide phones then see more at the sides, not less height |
| Text shaping | Full Shaping (HarfBuzz) | Hindi (Q-03) |
| Default culture | `hi` | |
| Physics substepping | On | Steady debris |
| Fixed frame rate | Off; phone limit 60 | |

### 5.3 Collision channels

| Object type | Stops at | Seen by |
|---|---|---|
| World | Everything | Hero, goons, debris, all traces |
| Hero | World | Goon bullets |
| Goon | World | Missile, aiming |
| Debris | World, Debris | Nothing |
| Hostage | Nothing | Missile |

The camera and line-of-sight traces hit World only. The hero and goons pass through each other and through debris.

---

## 6. Architecture

Write rules, movement and destruction in **C++**. Use Blueprints for materials, effects, sounds and screen layout. Keep every number from section 7 in one data asset, `DA_Tuning`, so it can be adjusted without compiling.

### 6.1 Classes

| Unreal class | Parent | Job | Godot file |
|---|---|---|---|
| `USlowBoomGameInstance` | GameInstance | Chosen hero, quality, save game, "intro seen" | `core/game.gd` |
| `USlowMoSubsystem` | TickableWorldSubsystem | **Only** place that changes time dilation and global pitch | `core/slowmo.gd` |
| `AMissionGameMode` | GameModeBase | Opens a mission, shows intro and results | `main.gd` |
| `AMissionDirector` | Actor | Timer, missiles, quota, stars, win and loss, **all** explosions | `world/level.gd` |
| `AMissionBuilder` | Actor | Places everything from the mission data asset | `world/level_data.gd` |
| `AHeroCharacter` | Character | Movement, health, firing | `characters/player.gd` |
| `AMissionPlayerController` | PlayerController | Enhanced Input, touch, look and fire queue | `core/game.gd`, `ui/touch_controls.gd` |
| `AMissile` | Actor | Flight, steering, fuse | `weapons/missile.gd` |
| `AMissionCamera` | CameraActor | Four camera modes | `camera/game_camera.gd` |
| `AGoon` | Character | Patrol, sight, shooting, tumbling | `characters/goon.gd` |
| `AHostage` | Actor | Raises hands, fails the mission when hit | `characters/hostage.gd` |
| `AGoonBullet` | Actor, pooled | Slow bullet | `weapons/bullet.gd` |
| `AExplosiveVehicle` | Actor | Fuse, explosion, pieces | `world/vehicle.gd` |
| `ACellBuilding` | Actor | Cells, collapse | `world/building.gd` |
| `UDebrisSubsystem` | TickableWorldSubsystem | Pool of 110 pieces and their hits | `world/debris.gd` |
| `AFortGate`, `ABomb` | Actor | Goals | `world/gate.gd`, `bomb.gd` |
| `USunShadeComponent` | ActorComponent | Ground shade | `Level.bake_shade` |
| `UQualitySubsystem` | GameInstanceSubsystem | Graphics levels | `core/quality.gd` |
| `IBlastable` | Interface | `OnBlast(FVector Centre, float Radius)` | `on_blast()` |

### 6.2 Rules that keep it working

1. **One door for explosions.** Everything calls `AMissionDirector::Blast(Centre, Radius)`. It plays the effect, sound and shake, then calls `OnBlast` on goons, vehicles, buildings, bomb and hostages, then on debris. Copy the list before looping, because it changes during the loop.
2. **One owner of time.** Only `USlowMoSubsystem` calls `SetGlobalTimeDilation`.
3. **Know which clock you use.** `DeltaTime` in Tick is game time and slows down. Real time is `DeltaTime / CurrentDilation`. Section 7 marks each value as *game* or *real*. `FTimerHandle` timers run on game time.
4. **Lose later, not now.** When a hostage or the bomb is hit in the middle of `Blast`, set the result and finish it on the next tick.
5. **Spread the first frame.** Spawn mission objects behind the loading screen, not while the timer runs.

### 6.3 Mission states

```mermaid
stateDiagram-v2
    [*] --> Aim
    Aim --> Flight: fire, missiles left
    Flight --> Impact: hit, fuse, fuel empty or second press
    Impact --> Aim: 1.9 s quiet, or 7 s in total
    Aim --> Won: through the gate or bomb defused
    Aim --> Lost: time, health or missiles gone
    Flight --> Lost: time gone
    Impact --> Lost: time gone, hostage hurt or bomb hit
    Won --> [*]
    Lost --> [*]
```

---

## 7. Gameplay specification

Lengths are in cm, speeds in cm/s, angles as marked.

### 7.1 Mission rules

| Rule | Value |
|---|---|
| Timer | Runs on *game* time, so it slows down with the world |
| Last 10 seconds | One beep per second |
| Goons needed | `ceil(total × quota)` |
| Lost: time | Timer reaches 0 |
| Lost: health | Health reaches 0 |
| Lost: missiles | None left **after** the last chain has ended, and the quota is not reached |
| Lost: hostage or bomb | Any explosion that reaches them (7.7, 7.12) |
| After the end | Time eases to 1 when won and 0.35 when lost (ease speed 4); bullets vanish; the result card appears after 1.6 *real* seconds |
| R, Esc | Restart at once; back to the menu at once |

### 7.2 Hero

| Value | Number |
|---|---|
| Capsule | radius 35, height 175 |
| Run, sprint | 700, 1000 |
| Acceleration and braking | 6000 |
| Jump speed, gravity | 750, 2000 |
| Look speed | 0.0024 radians (0.1375°) per mouse pixel |
| Look up and down limits | +43° up, -63° down. Start at -6.9° |
| Body turn | Exponential, rate 14 per second, towards the running direction |
| After firing | Faces the aim direction for 0.8 s |
| Health | 100. Refills 18 per second once 4 s have passed without damage |
| Fire cooldown | 0.5 s |
| Cannot fire | While V is held |
| Cannot move or be hurt | During flight, explosion, intro and results |

Movement is immediate, with no air-control penalty: set Air Control to 1, Falling Lateral Friction to 0 and Braking Friction to 0, and use Max Acceleration and Braking Deceleration of 6000.

### 7.3 Missile

| Value | Number | Clock |
|---|---|---|
| Start point | 50 forward, 28 right, 150 up from the hero's feet, turned with the hero | |
| Start direction | Towards the aim point (7.4); if that is nearer than 200, straight ahead | |
| Speed | 4000; boosted 6800 (× 1.7) | game |
| Fuel | 5 s, about 200 m; burns 1.7 times faster when boosted | game |
| Steering, mouse or thumb | Same look speed as the hero | real |
| Steering, keys or left stick | 1.7 rad/s sideways, 1.4 rad/s up and down. **W points the nose up** | real |
| Steering, right stick | 3.17 rad/s at full tilt | real |
| Pitch limit | ±80° | |
| Roll (looks only) | `clamp(turn this frame × 16, ±0.9 rad)`, ease rate 7 | real |
| Contact | Line trace along this frame's step plus 50, against World, Goon and Hostage, ignoring the hero | |
| Near miss | Sphere of radius 80 at the new position, against Goon and Hostage | |
| Explosion radius | 500 | |

Steering in real time while the world runs at 0.3 is what makes the missile feel nimble. Do not multiply it by dilation.

### 7.4 Camera

Field of view in the table is for 16:9. Unreal uses the horizontal angle; Godot's vertical one is in brackets.

| Mode | Position | Field of view |
|---|---|---|
| Hero | Pivot 165 above the feet; 75 right, 420 back | 100.3° (68°); 102.4° (70°) when sprinting above 800 |
| Hero, front view (V) | 260 in front of the face, no side offset, pitch -4.6° | 100.3° (68°) |
| Missile | 260 behind, 55 above; never below 30 from the ground | 112.3° (80°); 123.0° (92°) boosted |
| Explosion | Circles at 0.22 rad/s, 1200 away, height 550 + 15% of the distance, looks 150 above the centre | 93.8° (62°) |
| Cinematic | Given by a path (intro) | 100.3° (68°) |

All camera movement uses *real* time:

- **Following:** the pivot trails the hero at rate 11 and snaps when more than 300 away. The missile camera's rotation also follows at rate 11.
- **Changing mode:** blend for 0.4 s with smoothstep. Field of view eases at rate 6.
- **Chain reaction:** each explosion moves the centre 45% towards it and adds 120 to the distance, up to 1800.
- **Walls:** trace from the pivot to the camera against World. On a hit, use `lerp(pivot, hit, clamp(1 - gap / distance, 0.3, 0.88))`. Gap is 0 normally and 160 for the explosion camera, which traces from 300 above the centre.
- **Shake:** each explosion adds `radius in metres × 0.13`, at most 1.2 in total; it fades by 1.6 per second. Offset is random sideways and up, ± `shake² × 16`.
- **Near and far:** 10 and 32000.

**Aim point:** take the settled hero camera pose, not the blended one. Start 460 ahead of it and trace 20000 forward against World and Goon. Use the hit, or the end of the trace.

### 7.5 Slow motion

| Moment | Target | Ease speed |
|---|---|---|
| Flight, meter not empty | 0.30 | 6 |
| Flight, meter empty | 0.75 | 6 |
| Explosion, first 0.7 real s since the latest blast | 0.14 | 10 |
| Explosion, after that | 0.38 | 10 |
| Back to play | 1.00 | 5 |

```text
on new target:  from = current dilation; t = 0
every frame:    t = min(t + realDelta × easeSpeed × 0.35, 1)
                dilation = lerp(from, target, smoothstep(0, 1, t))
                global pitch = lerp(0.45, 1.0, dilation)
realDelta is capped at 0.1 s
```

**Explosion phase.** "Quiet time" is real time since the latest blast. Each blast sets it to 0; each beaten goon lowers it to at most 0.5. The phase ends when quiet time passes 1.9 s or the whole phase passes 7 s.

**Meter.** From 1 to 0 in 9 *real* seconds of flight. Refills in 12 *game* seconds while aiming. Each beaten goon adds 0.08.

### 7.6 Goons

| Value | Number |
|---|---|
| Capsule, gravity | Same as the hero |
| Patrol | Walk at 180 to a random point in a square of ± patrol radius around home; wait 0.8 to 2.5 s; repeat. Choose again when blocked by a wall |
| Sight | 3000, checked every 0.3 s by a trace from 150 above its feet to 160 above the hero's |
| Shooting | Turns to the hero (rate 9) and fires every 1.6 to 2.8 s. First shot after 1.0 to 2.6 s of seeing the hero |
| Bullet | 1700, lives 3 s, 9 damage, radius 10. Aims at 100 above the hero's feet |
| Bullet spread | Random offset per axis: ± 5% of the distance forward and sideways, ± 2.5% up |
| Bullet start | 90 forward, 30 right, 125 up |
| While a missile flies | Stops, raises hands, turns to the missile |
| Beaten by an explosion | When the point 90 above its feet is within radius + 40 |
| Thrown | 900 away from the centre plus 700 up; random spin; gravity 1600; no collision |
| Removed | After 0.9 s, or on touching the ground after 0.2 s, with the spark effect |
| Far away | Beyond 6000 from the camera: no animation, no thinking |
| Too close | Hidden within 190 of the camera |

### 7.7 Hostages (mission 3)

Six hostages stand still with hands up inside a blue ring. Capsule radius 40, height 175. The mission is lost when the point 90 above the feet is within **explosion radius + 50**, or when a lethal piece comes within its reach + 30. When the mission is won, they wave.

### 7.8 Vehicles

| Kind | Mesh | Collision box X × Y × Z | Explosion radius |
|---|---|---|---|
| Auto rickshaw | `SM_Rickshaw` | 260 × 150 × 180 | 420 |
| Car | `SM_Car` | 400 × 190 × 150 | 520 |
| Tempo truck | `SM_Tempo` | 480 × 210 × 250 | 600 |
| Gas cylinders | `SM_Gas` | 120 × 120 × 110 | 440 |
| Fuel tanker | `SM_Tanker` | 700 × 240 × 280 | 800 |
| Luggage cart | `SM_Cart` | 220 × 140 × 120 | 320 |

`d` is the distance from the explosion to the box centre, and `L` is the vehicle's length.

1. The vehicle is lit when `d ≤ radius + 0.35 × L`. It can be lit only once.
2. The fuse is 0 when `d < 0.6 × L`. Otherwise it is `clamp(d in metres × 0.035, 0.08, 0.3)` *game* seconds. In slow motion this gives the domino ripple.
3. Then: spawn nine panels and three wheels as **harmless** debris, call `Blast` at the box centre, remove the vehicle.

Panels are `SM_DebrisPanel` scaled to 20–35% of length, 30–60% of width and 12–50 cm thick, in the paint colour, 20% lighter paint, `#2b2d4a` and `#878e9c` in turn. They fly at 400 away from the explosion, plus ±500 sideways and 600 to 1300 up. Wheels fly at ±700 sideways and 500 to 1100 up.

### 7.9 Buildings

A building is a grid of **300 cm cells**. Its origin is the ground centre and its front faces **-X**. Cell `(x, y, z)` means column, floor, depth:

```text
cell centre = ( -((z + 0.5 - cells_deep / 2) × 300),
                  (x + 0.5 - cells_wide / 2) × 300,
                  (y + 0.5) × 300 )
```

The level files list every cell as `[x, y, z, mesh, detail mesh or null]`. Detail meshes are railings and shop goods, hidden beyond 3200.

**Drawing.** Use one Instanced Static Mesh component per cell mesh for the whole level, and pass the building's colours as per-instance custom data (10.3). Removing a cell removes its instances.

**Collision.** One box for the whole building while intact. After the first hit, one box per remaining cell.

**When an explosion reaches it** (`r = radius × 0.72`):

1. *Smashed*: every cell whose box is closer than `r` to the centre.
2. If fewer than half of the ground-floor cells are left, the whole building collapses.
3. *Falling*: every upper cell in a collapse, or with any missing cell below it in its column.
4. Each smashed cell becomes four `SM_DebrisChunk` pieces (collision 180 × 143 × 143) in a 2 × 2 pattern. Speed: 500 to 1100 away from the explosion plus 200 to 600 up. Colours at random: wall, trim, wall 15% darker, `#e8835a`.
5. Each falling cell becomes one 288 cm physics box wearing its own cell mesh. Speed: 120 to 320 towards the building's front, ±80 sideways.
6. All of these pieces are **lethal**. The shop sign disappears on the first hit.

### 7.10 Debris

| Value | Number |
|---|---|
| Most pieces at once | 110. A new piece replaces the oldest |
| Collision box | 92% of the piece size |
| Mass | Volume in m³ as kg, between 0.2 and 8 |
| Gravity | 980, Unreal's default |
| Spin | Random ±5 rad/s per axis × `clamp(1.5 / diagonal in metres, 0.2, 1.4)` |
| Life | 5 to 8 game seconds, shrinking away in the last 0.5 |
| Lethal above | 265 (squared speed 7 m²/s²); tested every second frame |
| Reach | 40% of the piece's diagonal |
| Beats a goon | Closer than reach + 50 to the point 90 above its feet. The goon flies at half the piece's speed plus 600 up |
| Pushed by later explosions | If within the radius: impulse `(away + 0.6 up) × mass × 600` |

### 7.11 Gate (missions 1 and 2)

The gate's front faces **-X**. Its door is a 60 × 640 × 540 box. At the quota the door slides up 520 in 1.4 s (cubic, ease in and out), its collision goes off at once and a pale blue glow appears (`#40f2f5`, 16% opacity). The player wins when active and inside this space relative to the gate: X from -120 to 300, Y within ±320.

Fixed collision boxes, centre then size:

| Part | Centre | Size |
|---|---|---|
| Two towers | 0, ±550, 400 | 460 × 460 × 800 |
| Two side walls | 0, ±1050, 300 | 140 × 600 × 600 |
| Arch | 0, 0, 660 | 240 × 700 × 220 |

### 7.12 Bomb (mission 3)

Collision 150 × 180 × 190. The ring's radius is 260. It is red until the quota is reached, then blue-green (`#40f2f5`).

- Standing in the ring while active adds game time; **3 seconds** defuses the bomb and wins. Leaving makes progress run back at the same speed.
- A beep sounds three times per second while defusing, rising in pitch: `1 + progress × 0.3`.
- The lamp above it switches between `#ff412e` and `#892019` every second.
- The mission is lost when an explosion's centre is within its radius of the point 100 above the bomb, at any time before it is defused.

### 7.13 Stars

| | 1 star | 2 stars | 3 stars |
|---|---|---|---|
| One missile: goons beaten | 2 or 3 | 4 or 5 | 6 or more |
| Whole mission: average goons per missile | below 2.5 | 2.5 or more | 4 or more |

Winning always gives at least one star. Goons beaten by vehicles and falling pieces count for the missile that started the chain. The best result per mission is saved.

### 7.14 Controls

| Action | Keyboard and mouse | Gamepad | Touch |
|---|---|---|---|
| Move, steer | WASD or arrows | Left stick | Left 42% of the screen: floating stick, 80 px reach |
| Look, steer | Mouse | Right stick | Drag anywhere else, × 1.6 |
| Fire, detonate | Left click or F | Right shoulder | Red button |
| Sprint, boost | Shift | Left shoulder | Orange button |
| Jump | Space | A | Green button |
| Front view | V | Y | None |
| Restart | R | Back | None |
| Menu | Esc | B | None |

Stick dead zone: 0.2. Dragging on the fire button also aims. Remember a fire press until the next game update reads it, and clear it when control returns to the hero. Phones have no restart or menu button during a mission, as in the original; on Android map the system Back button to Menu.

---

## 8. Levels

`AMissionBuilder` reads a data asset made from `data/levels/L1.json`, `L2.json`, `L3.json` or `Menu.json`. Convert the JSON to data assets in the editor, so that the game does not read loose files on a phone. One `Mission` map serves all three.

| | 1: चौक वाली गली | 2: मोड़ वाली पेठ | 3: इंद्रप्रस्थ इंटरनेशनल |
|---|---|---|---|
| Idea | Straight street: learn chains | L-shaped street: goons hide round the corner | Open airfield: precision |
| Time | 150 s | 180 s | 240 s |
| Missiles | 9 | 9 | 10 |
| Goons, needed | 24, 18 | 29, 22 | 27, 22 |
| Vehicles | 11 | 11 | 10 |
| Buildings (cells) | 29 (446) | 32 (474) | 4 (122) |
| Goal | Gate at X 13800 | Gate at X 6750, Y 9200 | Bomb at X 5000 |
| Obstacle | Wall with one gap at X 7000 | Low arch at X 2400 | Barriers near the start |
| Landmarks | Aga Khan Palace, Shaniwar Wada gate | Shinde Chhatri, Pataleshwar mandapa, hill temple | Airliner (already inside `SM_L3_Static1`), terminal, control tower |
| Light | Morning | Noon | Golden hour |

| Mission 1 | Mission 2 | Mission 3 |
|---|---|---|
| ![Palace](images/game_l1_palace.jpg) | ![Chhatri](images/game_l2_chhatri.jpg) | ![Airport](images/game_l3_airport.jpg) |

**Fields in a level file**

| Field | Meaning |
|---|---|
| `title`, `hint`, `place`, `time_seconds`, `missiles`, `goon_quota` | Mission rules and text |
| `player_start`, `gate`, `bomb` | Location and yaw |
| `meshes` | Level pieces and landmarks, with location, yaw, sometimes scale. The first words of the name choose the material: `Road` → `M_Road`, `Skyline` → `M_Skyline`, the rest → `M_Toon` |
| `buildings` | Location, yaw, size, colours, sign, list of cells |
| `vehicles` | Kind, location, yaw, paint colour |
| `goons`, `hostages` | Location, character, patrol radius |
| `props` | Instances by mesh: use one Instanced Static Mesh component each |
| `collision_boxes` | Fixed boxes. `invisible_boundary` marks the walls around the level: leave these out of the sun shade (10.6) |
| `sun_shade_area`, `look` | For 10.6 and 10.1 |

**Shop signs.** `SM_SignBoard_W2` or `_W3` by building width, at building-local X = -(cells_deep × 150 + 10), Z = 282. The shop name goes 10 cm in front of it as a 3D text or a small text texture, colour `#ffdfb1`, hidden beyond 6000. Check that the text method you choose joins Hindi letters; if not, render each of the 12 names to a texture. The terminal's sign stands above its roof, colour `#cefaff`, always visible.

---

## 9. Characters and animation

![Characters and clips](images/sheet_characters.jpg)

### 9.1 Cast

| Type | File | Name | Component scale |
|---|---|---|---|
| Hero | `SK_Meera` | मीरा, field agent | 1 |
| Hero | `SK_Veer` | वीर, explosives expert | 1 |
| Hero | `SK_Tara` | तारा, drone pilot | 1 |
| Hero | `SK_Golu` | गोलू, old hand in the field | 1.18, 1.18, 1 |
| Hero | `SK_Robo` | रोबो-7, prototype | 1 |
| Goon | `SK_GoonA` | गुंडा | 1 |
| Goon | `SK_GoonB` | पहलवान | 1.22, 1.22, 1 |
| Goon | `SK_GoonC` | चश्मा | 1 |
| Hostage | `SK_GuestA`, `B` | यात्री, पायलट | 1 |
| Hostage | `SK_GuestC` | चाचा | 1.1, 1.1, 1 |

Goons always wear red and purple, so they stand out from the street. Colours are in the mesh; every character uses the one material `M_ToonCharacter`.

### 9.2 Clips

| Clip | Layer | Loop |
|---|---|---|
| `A_Idle`, `A_Run` | Whole body | Yes |
| `A_Jump` | Whole body, held pose | No |
| `A_Launcher`, `A_Gun`, `A_HandsUp`, `A_Hold` | Arms, held pose | Yes |
| `A_Wave` | Arms | Yes |
| `A_Kick` | Arms, one shot: recoil | No |
| `A_Hit` | Whole body, one shot: flinch | No |

### 9.3 Animation Blueprint

One `ABP_Person` serves everyone. From bottom to top:

1. **Legs:** switch between idle, run and jump, 0.14 s blend. Jump when off the ground and vertical speed is above 200. Run above 60. Run rate is `speed / 700` for the hero and 0.6 for a patrolling goon.
2. **Arms:** *Layered blend per bone* on `Shoulder_L` and `Shoulder_R` and everything below them, 0.14 s between poses. Fade the layer in and out at 7 per second. It is off for a walking goon, whose arms then swing with the run.
3. **Recoil:** the same bones, 0.04 s in, 0.22 s out.
4. **Flinch:** whole body, 0.06 s in, 0.2 s out.

| Who | Arms |
|---|---|
| Hero | Launcher |
| Goon standing or shooting; walking; during a missile | Gun; none; hands up |
| Hostage; after a win | Hands up; wave |
| Menu hero | Hold |

### 9.4 Weapon attachment

Attach `SM_Launcher` to the bone `Chest` and `SM_Rifle` to `Wrist_R`. The relative position and quaternion for each character are in `data/characters.json` under `weapon.unreal_relative`. If a weapon is turned wrongly, your importer orients bones differently: place it by eye in `A_Launcher` or `A_Gun` using the picture above, then save it as a socket. Hide rifles beyond 3200 and goons beyond 9000.

---

## 10. Look: materials, light and effects

The look is flat, sunny and saturated: three light steps, dark outlines on characters and important objects, almost no texture.

### 10.1 Light

There is one sun and one flat ambient colour. Values per mission are under `look` in each level file. Convert hex colours from sRGB to linear.

Use **Unlit** materials that calculate the cartoon light themselves, and feed them from a Material Parameter Collection, `MPC_Sun`: `SunDir`, `SunColour` (colour × intensity), `Ambient` (colour × 0.72), `Haze`. This is cheap on phones and looks the same on every device. Unreal 5.8's new Substrate Toon shading is marked experimental [[5]](#sources), and we found no statement that it works with the mobile renderer, so do not depend on it.

Add a Directional Light only for High quality, for the moving shadows in 10.6. Use Exponential Height Fog with height falloff 0, colour `fog_colour`, tuned to 0.0022 per metre: about 20% haze at 100 m. The sky is not fogged.

### 10.2 Main material: `M_Toon`

Material function `MF_VertexColour` returns linear vertex colour and alpha, so that the fix from 4.3 lives in one place. The light goes in a Custom node:

```hlsl
// VC: vertex colour (linear) + alpha, Tint: from 10.3, N: pixel normal, V: to camera, L: to sun, all world space
float3 base  = VC.rgb * Tint;
float  glow  = step(VC.a, 0.25);
float  gloss = step(VC.a, 0.75) * (1 - glow);
float  d     = dot(N, L);
float  ramp  = 0.18 + 0.42 * smoothstep(-0.04, 0.02, d) + 0.40 * smoothstep(0.42, 0.48, d);
float  edge  = smoothstep(0.62, 0.70, 1 - saturate(dot(N, V)));
float  spec  = smoothstep(0.965, 0.975, saturate(dot(N, normalize(L + V)))) * gloss * 0.45;
float3 lit   = base * (Ambient + ramp * Sun) + spec * Sun
             + (base * 0.5 + 0.12) * edge * max(Rim, gloss * 0.5);
return lerp(lit, base * 1.15, glow);      // to Emissive Color
```

`Rim` is 0 for buildings and the street, 0.35 for vehicles, weapons and props, 0.55 for characters.

| Material | Use |
|---|---|
| `M_Toon` | Nearly everything. Instances: `Street`, `Prop`, `Character` |
| `M_Road` | Ground, with the sun shade (10.6) |
| `M_Skyline` | Distant city: flat colour, faint window grid, 60% haze at the ground fading to none at 2400 |
| `M_Sky` | Sky dome |
| `M_Outline` | Outline (10.5) |
| `M_Puff` | Fire and smoke: two flat tones |
| `M_Glow` | Rings, gate glow, lamp: one colour with opacity |
| `M_Hologram` | Menu projection: blue `#1ab8ff`, pale edges, moving scan lines |
| `M_SoftDot` | Blob shadows (black, 75%) and sparks (additive) |

The exact formulas are in the original's `shaders/` folder, one short file each.

### 10.3 Tint slots

`floor(UV0.x + 0.5)` selects a colour to multiply with the vertex colour. Slot 0 means white.

| Slot | Colour | From |
|---|---|---|
| 1 | Wall | `wall` |
| 2 | Ground-floor wall | `lerp(wall, #b98f78, 0.35)`, mixed in sRGB |
| 3 | Trim | `trim` |
| 4 | Awning. On sign boards: awning × 0.9 | `awning` |
| 5 | Vehicle paint, debris panels | `paint` |
| 6 | Light strip on sign boards | `sign_light` |

For cell instances, pass slots 1 to 4 as 12 per-instance custom data floats. For vehicles, use Custom Primitive Data.

### 10.4 Colours and picture

| Interface | Hex | | World | Hex |
|---|---|---|---|---|
| Card, text edge | `#2a2060` | | Outline | Nearly black indigo, RGB 0.08, 0.07, 0.16 |
| Text | `#ffffff`, dim `#d9dcff` | | Dark parts | `#2b2d4a` |
| System, selected | `#45dcff` | | Road | `#7d84a0` |
| Main button, reward | `#ffd02e` | | Leaves | `#55c15f` |
| Danger, fire | `#ff4d5e` | | Other button | `#5a49c8` |

Post process: fixed exposure, saturation 1.22, contrast 1.04, light bloom only on parts brighter than 1.1. The original uses an ACES tone curve with exposure 1.05; Unreal's curve differs, so set the final exposure by placing screenshots side by side (Q-05).

### 10.5 Outlines

Draw each outlined mesh a second time, enlarged, showing only back faces. Use the mesh component's **Overlay Material** with `M_Outline`: Unlit, Two Sided, Masked, with opacity mask `(1 - TwoSidedSign) / 2`, which keeps only back faces, and this World Position Offset:

```text
offset = smoothed normal × width × clamp(distance to camera in metres × 0.12, 0.5, 2.2)
width  = 1.4 cm for characters, 2.2 cm for vehicles, weapons and props
```

Boxes have hard edges, so their normal would tear the outline open. UV1 holds a smoothed normal for this, octahedron-packed in the file's own axes. Decode it, then swap Y and Z to get Unreal local space:

```hlsl
float2 f = UV1 * 2 - 1;
float3 n = float3(f, 1 - abs(f.x) - abs(f.y));
float  t = saturate(-n.z);
n.xy += float2(n.x >= 0 ? -t : t, n.y >= 0 ? -t : t);
return normalize(float3(n.x, n.z, n.y));   // then Transform Vector: Local to World
```

If the outline collapses inward or tears, the importer flipped V: use `1 - UV1.y`. Characters have smooth normals already, so use the vertex normal for them; UV1 does not follow the animation.

Outlined: characters, vehicles, weapons, bomb, stalls, scooters, pots, trees. Not outlined: buildings, landmarks, lamps, kerbs.

### 10.6 Shadows

| Kind | How | Quality |
|---|---|---|
| Sun shade on the ground | Baked at run time, below | All |
| Blob under characters and vehicles | Flat quad with `T_SoftDot`, 12.5 cm above the ground. People: 110 × 110. Vehicles: length × 1.25, width × 1.5. Hidden beyond 4500 | All |
| Real shadows of moving things | Dynamic, one cascade, up to 3200 | High |

**Baking.** Over `sun_shade_area`, trace every 50 cm from 25 cm above the ground 6000 towards the sun, against World, ignoring the invisible boundary walls. A hit is shade. Write to a small texture, scale it up twice with filtering and give it to `M_Road`. Do it when a level starts and after each chain, because buildings break. There are 53,000 to 95,000 traces: run them in parallel or over several frames. The three `T_SunShade` images show the expected result and can serve as the starting texture.

```text
U = (WorldY - min_y) / size_y          V = 1 - (WorldX - min_x) / size_x
light on the road = Ambient + Sun × N·L × lerp(0.3, 1, smoothstep(0.35, 0.65, shade))
```

An Unlit road cannot receive the High-quality dynamic shadow. Make the High version of the road Default Lit with specular 0, or leave dynamic shadows out of the first version; they are a *Should*.

### 10.7 Effects

All effects run on game time, so they stretch in slow motion. `R` is the explosion radius.

**`NS_Explosion`**: a single burst using mesh particles.

| Part | Count | Life | Start speed | Size | Colour over life |
|---|---|---|---|---|---|
| Smoke, `SM_Puff` | 11 | 1.5 s | 0.5 to 1.5 R per s | 0.28 to 0.55 R | `f0433f` → `ff7a1f` → `8d7f94` → `c9c3d6` |
| Fire, `SM_Puff` | 12 | 0.6 s | 0.8 to 2.6 R per s | 0.26 to 0.58 R | `ffe45a` → `ffcf2e` → `ffa51f` → `ff7a1f` |
| Sparks, soft dot | 14 | 0.9 s | 2 to 4.5 R per s, gravity 1400 | 20 to 45 | `fff1cf` → `ff9a3c` → clear |
| Ring, `SM_Ring_Shockwave` | 1 | 0.4 s | Mesh scale grows from 0.3 to 1.7 R sideways and 0.4 R up, with R in metres | | `fff3c4`, 90% → 0 |

- Start smoke and fire spread over a sphere (0.5 R and 0.42 R), so the blast is already wide when time slows.
- Speed loss per second: smoke 1 to 1.4 R, fire 2.2 to 3.2 R. They rise at 300 and 200 per s².
- Size over life: 70 to 80% → 100% at a quarter → 0. No transparency: they shrink away.
- The original also lights nearby objects orange for 0.25 real seconds. With Unlit materials, pass one flash position and strength through `MPC_Sun`, or leave it out.

**`NS_GoonPop`**: 18 soft dots, 0.7 s, speed 100 to 400, size 10 to 24, `e9ffff` → `62e6e8` → clear.

**`NS_MissileTrail`**: 30 puffs in world space, 0.9 s, backwards at 100 to 250 within 12°, size 14 to 28, `ffe03a` → `ff8a24` → `fff6ec` → `dfe6f5`. It starts 110 cm behind the missile's centre. Attach `SM_MissileFlame` 75 cm behind the centre.

---

## 11. Sound

Nine short sounds, listed with volume and pitch in [ASSETS.md](ASSETS.md#assetsaudio). All are 2D, not positioned. Allow 14 at once plus the missile loop. Set pitch through the global pitch modulation in 7.5. The original has no music.

---

## 12. Screens and HUD

### 12.1 Shared rules

- Design at **1280 × 720**; set the DPI curve to scale by height, with 720 → 1.0. Wrap each screen in a Safe Zone.
- Font Baloo 2, always with a dark edge (`#2a2060`). Original outline setting: a quarter of the text size, between 5 and 18; Unreal measures outlines differently, so match the pictures.
- Cards and buttons: corner radius 16, with a 6 px darker lower lip. Pressed: 2 px lip.
- Screen animation uses real time.
- All text comes from `ST_Game`. No text in code.

### 12.2 Menu

Keep 64 px from the left edge.

- **Left:** title at 112 px, tilted by -2°; tagline; three mission cards of 440 × 76 with number, name, place and stars; the yellow start button of 300 × 72; control hints.
- **Centre right:** hero name and role on a 272 × 108 plate, with arrows on both sides and five dots.
- **Top right:** three graphics buttons.
- **Arrival:** fades in from `#45dcff` for 0.45 s. Double-clicking a mission starts it.

**Scene:** build from `Menu.json`. Camera at (-350, 30, 145) looking at (0, 30, 118), horizontal field of view 61.5°, with a slow drift of 5 cm. The hero stands at (-35, 98, 5) facing the camera, yaw about -174°, and can be turned by dragging. They hold a projector: a 20.5 cm bubble at the right wrist with a small model of the selected mission's landmark, drawn with `M_Hologram`.

| Mission | Model | Scale | Height in the bubble |
|---|---|---|---|
| 1 | `SM_Gate_Stonework` | 0.0155 | 13.5 |
| 2 | `SM_ShindeChhatri` | 0.018 | 8.5 |
| 3 | `SM_Airliner` | 0.0165 | 18.5 |

The bubble's centre is 23.5 above the projector. Scale the whole projector by 0.95. The projector is 8 cm above the wrist.

### 12.3 Intro

Fly over the real mission 3 level for 12.8 s: from (-800, -3400, 1700) to (2400, 3000, 700), looking from (5400, -600, 300) to (5400, 0, 300). Black-indigo bars cover the top 11% and bottom 14%. Four captions, 3.2 s each. Any button skips after 0.4 s. Then mission 1 starts.

### 12.4 In the mission

| Place | Shows |
|---|---|
| Top left | Hero name; health bar 264 × 20, green, red below 35; slow-mo bar 200 × 12, sky blue, with its label |
| Top centre | Time on a 156 × 60 card; red in the last 20 seconds |
| Top right | Goons beaten / needed; missile icon and count, red at 2 or fewer |
| Centre | Crosshair. In flight: corner brackets, fuel ring, fuel percent, time factor |
| Bottom centre | Messages on a pill, 3.5 s; mission hint 6 s at the start. In flight: help text |
| Left middle | After each missile: number of goons, a word, stars (each with a rising sound); 1.5 s |
| Screen edges | Red glow below 60% health |
| On the goal | Yellow diamond with metres; kept on screen when the goal is out of view |
| Bomb | Defuse bar 340 × 18 below the centre |

Touch buttons, measured from the bottom-right corner to their centres: fire (130, 140) radius 72; boost (280, 90) radius 46; jump (90, 290) radius 46. The touch area is 15% larger than the button.

![Touch controls](images/game_touch.jpg)

### 12.5 Result

![Result](images/game_result.jpg)

A dark shade from the left over the frozen scene: mission number and name, a large heading, the reason, stars when won, then goons, missiles, biggest blast and time left. Buttons: next (only after winning missions 1 and 2), again, menu. Fades in within 0.35 s.

---

## 13. Saving and graphics quality

Save in one `USaveGame`: hero number, best stars per mission, graphics level, and whether the player chose that level. Save after a win, a hero change and a graphics change. If the file is missing or damaged, start with Meera, no stars and High.

| | Low (कम) | Medium (मध्यम) | High (ऊँची) |
|---|---|---|---|
| 3D resolution | 75% | 100% | 100% |
| MSAA | 2x | 4x | 4x |
| Bloom | Off | On | On |
| Moving shadows | Off | Off | On |
| Detail distance | Short | Medium | Full |

**Automatic:** ignore the first 1.5 s, then measure average fps over 2 *real* seconds at a time. Below 48, go down one level and save. Never do this once the player has chosen, or while the app is in the background.

---

## 14. Performance

The original aims for fewer than 150 draw calls and 100,000 triangles. Use these as first targets for Unreal on a phone and measure early.

- **Instancing:** cells, kerbs, lamps, trees and stalls must be instanced. Missions 1 and 2 have over 440 cells each.
- **Goons:** up to 29. Turn off animation and movement ticks beyond 6000. Use Unreal's *Update Rate Optimizations* and one extra character LOD.
- **Pools:** create bullets and all 110 debris pieces when the level loads.
- **Debris:** box collision only; let it sleep; no overlap events.
- **Shaders:** fewer than ten materials. Collect PSOs, so the first explosion does not stutter.
- **Explosions:** solid meshes, little transparency.
- **Tick:** signs, props, hostages and buildings never tick.

Measure with `stat unit`, `stat rhi`, `stat game` and Unreal Insights, on the real phone, in the middle of the largest mission 1 chain.

---

## 15. Tests

The original has an automated test that plays the real game. Build the same checks as Functional Tests in a `Test` map, with an autopilot that steers the missile through given points (at most 0.06 rad per tick, 60 ticks per second). Positions are X, Y, Z.

| ID | Do | Must happen |
|---|---|---|
| T-01 | Switch through all five heroes | Same skeleton, no errors |
| T-02 | Start mission 1, then click | Intro plays with captions, then mission 1 runs |
| T-03 | Hold W for 1 s | Moves more than 400 forward, timer falls |
| T-04 | Hold S | Hero turns to face the camera |
| T-05 | Click | Missile exists, time below 0.5, camera within 500 of it |
| T-06 | Move the mouse 120 px left in flight | Missile turns more than 0.15 rad |
| T-07 | Click again | Explodes at once; time returns to 1 |
| T-08 | Mission 1: from (500, 0, 10) hit (2800, 150, 90) | At least 4 goons, at least 2 stars |
| T-09 | Hit a building front | It loses cells |
| T-10 | Drop a lethal 1 m box on a goon | Goon beaten |
| T-11 | From (3200, 0, 10) hit (5200, -100, 90) | At least 4 goons: cars and gas chain |
| T-12 | From (6200, 0, 10) through (6900, 0, 160), (7500, -30, 160) to (8400, -200, 100) | Passes the gap, at least 3 goons |
| T-13 | Reach the quota, walk through the gate | Gate opens, mission won, at least 1 star |
| T-14 | Mission 2: from (4200, 0, 10) through (5600, 0, 300), (6500, 500, 250), (6750, 1400, 200) to (6750, 2800, 90) | Turns the corner, at least 3 goons |
| T-15 | Set time to 0.3 s; separately, deal 200 damage | Lost each time |
| T-16 | Mission 3: hit (5400, 1200, 100) | Lost: hostage |
| T-17 | Mission 3: hit (5000, 0, 120) | Lost: bomb |
| T-18 | Mission 3: reach the quota away from the hostages, stand in the ring 3 s | Won |
| T-19 | Touch: left stick, right drag, fire button | Moves, turns, fires |

**By hand, before each release**

- Every row of 3.1 on a real Android phone and a real iPhone
- Every Hindi text, on screen, by a Hindi reader
- A 20:9 phone with a notch, and a 16:9 screen
- A phone call or app switch during flight: the game pauses and continues at the right speed
- Screenshots beside those in `docs/images`

---

## 16. Building for each platform

| | Steps |
|---|---|
| **Windows, Linux** | Platforms → Package Project → Shipping |
| **Android** | Set package name, target SDK 35, minimum 26, arm64 only, Vulkan, app bundle for Play, ASTC textures. Create a signing key and **keep it out of Git** |
| **iPhone** | On the Mac: set bundle name and team, landscape only, package, test through TestFlight |

`com.example.slowboom` in the original is a placeholder. Choose a real app name before the first store upload, because it cannot be changed later.

**Store material still to make:** 1024 × 1024 icon from `icon.svg`, splash screen, phone screenshots, Hindi and English descriptions, age-rating answers, privacy policy page.

**Git:** use Git LFS for `.uasset`, `.umap`, `.glb`, `.png`, `.wav` and `.ttf`. Ignore `Binaries/`, `Intermediate/`, `Saved/` and `DerivedDataCache/`.

---

## 17. Build order

Each stage ends in something that can be played or checked. Do not start the next before the check passes.

| Stage | Build | Finished when |
|---|---|---|
| 1. Pipeline | Project, settings, import test 4.3, `M_Toon`, outline | Meera and a car look like the pictures, **on a phone** |
| 2. Core shot | Hero, missile, camera, slow motion, in a grey test level | T-03 to T-07 pass, and it feels like the original side by side |
| 3. Destruction | Explosions, vehicles, buildings, debris | T-09 to T-11 pass at 60 fps on the test phone |
| 4. Mission 1 | Mission builder, goons, gate, rules, HUD | T-08 to T-13 pass; playable from start to finish |
| 5. Missions 2 and 3 | Remaining levels, hostages, bomb | T-14 to T-18 pass |
| 6. Screens | Menu, intro, results, saving, touch | All *Must* rows of F-01 to F-05 and F-70 to F-72; T-01, T-02, T-19 |
| 7. Finish | Sun shade, effects, sound, quality levels | Q-01 to Q-05 |
| 8. Release | Store builds and material | Section 15 by hand, on both phones |

Stage 2 decides whether the game is fun, and stage 3 whether phones can run it. Spend extra care there.

---

## 18. Risks and open decisions

| Risk | Plan |
|---|---|
| Unreal imports vertex colours or data UVs differently | Test 4.3 comes first; fallbacks are given there and in 10.5 |
| Debris physics is too slow on phones | Lower the limit of 110, then give falling cells simple scripted motion instead of physics |
| Hindi text breaks in 3D signs | Use textures for the 12 shop names |
| Slow motion makes physics jitter | Substepping; check at 0.14 |
| Android size is too large | Disable unused plugins; check an empty build in stage 1 |
| Results differ from the original, because the physics engines differ | Q-04 allows a small difference; adjust only `DA_Tuning` |

**To decide**

1. Which phones are the official test devices?
2. The final app name, package name and store accounts.
3. English as a second language? The string table already has the meanings.
4. Should phones get a pause button? The original has none, and we recommend adding one.
5. Multiplayer later? Slowing the whole world works only for one player, so that would need a new design.

---

## 19. Licences

| Item | Licence |
|---|---|
| Characters: *Ultimate Modular Men* and *Women* by [Quaternius](https://quaternius.com), recoloured and changed | CC0: free for any use, no credit required |
| Baloo 2 font, © 2019 The Baloo 2 Project Authors | SIL Open Font License. Ship `assets/fonts/OFL.txt` with the game, for example on a credits screen |
| All other meshes, sounds, textures and icons | Made for Slow-Boom by this project's own code |
| Unreal Engine | Epic's licence. Read the current royalty terms before selling the game |

The landmarks are inspired by real places in Pune and are not exact copies. The airport is fictional. Two third-party reference screenshots used during development of the original were left out on purpose.

## Sources

1. [Android development requirements](https://dev.epicgames.com/documentation/en-us/unreal-engine/android-development-requirements-for-unreal-engine), Epic Games
2. [Hardware and software specifications](https://dev.epicgames.com/documentation/en-us/unreal-engine/hardware-and-software-specifications-for-unreal-engine), Epic Games
3. [Linux development requirements](https://dev.epicgames.com/documentation/en-us/unreal-engine/linux-development-requirements-for-unreal-engine), Epic Games
4. [iOS, iPadOS and tvOS development requirements](https://dev.epicgames.com/documentation/en-us/unreal-engine/ios-ipados-and-tvos-development-requirements-for-unreal-engine), Epic Games. The page names both iOS 15 and iOS 17 as the minimum; this document uses 17
5. [Unreal Engine 5.8 release notes](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-8-release-notes), Epic Games
6. Release dates: [5.8 announcement](https://forums.unrealengine.com/t/unreal-engine-5-8-released/2729274) and [Wikipedia](https://en.wikipedia.org/wiki/Unreal_Engine_5) for 5.9

Checked on 18 December 2026. Pages 2 and 3 were already showing their 5.9 edition.
