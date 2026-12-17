# Asset catalogue

Generated from `data/mesh_catalog.json` and `data/characters.json`. Sizes are Unreal centimetres: X (forward) × Y (right) × Z (up). "Tint" lists the parts coloured by the material ([document, section 10.3](SLOW_BOOM_UE5_DOCUMENT.md#103-tint-slots)).

## assets/characters

![Characters and clips](images/sheet_characters.jpg)

| File | Type | Name | Height cm | Triangles | Component scale | Weapon (bone) |
|---|---|---|---|---|---|---|
| `SK_Meera.glb` | hero | मीरा | 188.7 | 4016 | 1 / 1 / 1 | SM_Launcher (Chest) |
| `SK_Veer.glb` | hero | वीर | 191.6 | 5437 | 1 / 1 / 1 | SM_Launcher (Chest) |
| `SK_Tara.glb` | hero | तारा | 204.4 | 3318 | 1 / 1 / 1 | SM_Launcher (Chest) |
| `SK_Golu.glb` | hero | गोलू | 195.9 | 3038 | 1.18 / 1.18 / 1 | SM_Launcher (Chest) |
| `SK_Robo.glb` | hero | रोबो-7 | 195.9 | 5278 | 1 / 1 / 1 | SM_Launcher (Chest) |
| `SK_GoonA.glb` | goon | गुंडा | 206 | 3090 | 1 / 1 / 1 | SM_Rifle (Wrist_R) |
| `SK_GoonB.glb` | goon | पहलवान | 192.5 | 3680 | 1.22 / 1.22 / 1 | SM_Rifle (Wrist_R) |
| `SK_GoonC.glb` | goon | चश्मा | 190.7 | 3876 | 1 / 1 / 1 | SM_Rifle (Wrist_R) |
| `SK_GuestA.glb` | hostage | यात्री | 188.6 | 3396 | 1 / 1 / 1 | none |
| `SK_GuestB.glb` | hostage | पायलट | 191.5 | 3806 | 1 / 1 / 1 | none |
| `SK_GuestC.glb` | hostage | चाचा | 191.2 | 3282 | 1.1 / 1.1 / 1 | none |

## assets/meshes/vehicles

![assets/meshes/vehicles](images/sheet_street.jpg)

| Mesh | Size cm | Triangles | Tint | Note |
|---|---|---|---|---|
| `SM_Car` | 420.8 × 204 × 127.5 | 1176 | paint |  |
| `SM_Cart` | 212 × 134 × 129 | 612 | none |  |
| `SM_Gas` | 107.3 × 112.6 × 105.5 | 912 | none |  |
| `SM_Rickshaw` | 261 × 144 × 176.7 | 848 | none |  |
| `SM_Tanker` | 699 × 224 × 286 | 1300 | paint |  |
| `SM_Tempo` | 484.5 × 212 × 245 | 860 | paint |  |
| `SM_Wheel` | 66.3 × 24 × 68 | 132 | none | Flies off when a vehicle explodes |

## assets/meshes/props

| Mesh | Size cm | Triangles | Tint | Note |
|---|---|---|---|---|
| `SM_ChaiStall` | 149.6 × 220 × 242.8 | 648 | none |  |
| `SM_FruitCart` | 149.6 × 220 × 237.8 | 1420 | none |  |
| `SM_Kerb` | 25 × 400 × 16 | 24 | none |  |
| `SM_Pots` | 70.9 × 129 × 121 | 230 | none |  |
| `SM_RoadDash` | 260 × 18 × 3 | 12 | none |  |
| `SM_Scooter` | 66 × 176.8 × 110 | 592 | none |  |
| `SM_StreetLamp` | 174 × 26 × 564 | 88 | none |  |
| `SM_Tree` | 378.9 × 386.2 × 555.3 | 968 | none |  |

## assets/meshes/landmarks

![assets/meshes/landmarks](images/sheet_landmarks.jpg)

| Mesh | Size cm | Triangles | Tint | Note |
|---|---|---|---|---|
| `SM_AgaKhanPalace` | 886.4 × 2660 × 1754 | 3102 | none |  |
| `SM_Airliner` | 2640 × 2352.9 × 910.6 | 1932 | none |  |
| `SM_Gate_Doors` | 64 × 632 × 540 | 1296 | none | Slides up 520 cm when opened |
| `SM_Gate_Stonework` | 542.8 × 2700 × 1410 | 2120 | none | Shaniwar Wada gate |
| `SM_HillTemple` | 1400 × 3000 × 2420 | 4015 | none |  |
| `SM_PataleshwarMandapa` | 1141 × 1141 × 505 | 3320 | none |  |
| `SM_ShindeChhatri` | 1060 × 1800 × 1991 | 12411 | none |  |

## assets/meshes/weapons

![assets/meshes/weapons](images/sheet_weapons_fx.jpg)

| Mesh | Size cm | Triangles | Tint | Note |
|---|---|---|---|---|
| `SM_Bomb` | 140 × 180 × 210 | 740 | none |  |
| `SM_Bullet` | 20 × 20 × 20 | 80 | none |  |
| `SM_Launcher` | 119.9 × 22 × 35.8 | 348 | none | Attach to bone Chest |
| `SM_Missile` | 133.2 × 67.4 × 67.4 | 496 | none |  |
| `SM_MissileFlame` | 71.6 × 22 × 22 | 164 | none | Attach 75 cm behind the missile centre |
| `SM_Rifle` | 83 × 6 × 28.1 | 76 | none | Attach to bone Wrist_R |

## assets/meshes/fx

| Mesh | Size cm | Triangles | Tint | Note |
|---|---|---|---|---|
| `SM_ColourCheck` | 45 × 345 × 45 | 84 | none | Import test: see the document, section 4.3 |
| `SM_DebrisChunk` | 192 × 142.5 × 142.5 | 24 | wall | Quarter of a shattered building cell |
| `SM_DebrisPanel` | 100 × 100 × 100 | 12 | paint | 1 m cube; scale it per piece |
| `SM_Puff` | 97.5 × 97.5 × 100 | 168 | none | Niagara mesh particle for fire and smoke |
| `SM_Ring_Bomb` | 518.9 × 518.9 × 1.7 | 640 | none | White; colour comes from the material |
| `SM_Ring_Hostage` | 138.9 × 138.9 × 1.7 | 200 | none | White; colour comes from the material |
| `SM_Ring_Shockwave` | 200 × 200 × 7 | 288 | none | White; colour comes from the material |

## assets/meshes/building_cells

![assets/meshes/building_cells](images/sheet_building_cells.jpg)

| Mesh | Size cm | Triangles | Tint | Note |
|---|---|---|---|---|
| `SM_CellDetail_Shop_01` | 0 × 230 × 105 | 36 | none | Hide beyond 3200 cm |
| `SM_CellDetail_Shop_02` | 0 × 230 × 105 | 36 | none | Hide beyond 3200 cm |
| `SM_CellDetail_Shop_03` | 0 × 236 × 220 | 18 | none | Hide beyond 3200 cm |
| `SM_CellDetail_Shop_04` | 0 × 230 × 105 | 36 | none | Hide beyond 3200 cm |
| `SM_CellDetail_Shop_05` | 0 × 230 × 105 | 36 | none | Hide beyond 3200 cm |
| `SM_CellDetail_Shop_06` | 0 × 230 × 105 | 36 | none | Hide beyond 3200 cm |
| `SM_CellDetail_Shop_07` | 0 × 230 × 105 | 36 | none | Hide beyond 3200 cm |
| `SM_CellDetail_Terminal_01` | 0 × 272 × 240 | 8 | none | Hide beyond 3200 cm |
| `SM_CellDetail_Window_01` | 0 × 100 × 160 | 4 | none | Hide beyond 3200 cm |
| `SM_CellDetail_Window_02` | 83.8 × 253 × 234.5 | 82 | none | Hide beyond 3200 cm |
| `SM_CellDetail_Window_03` | 29 × 164 × 160 | 40 | none | Hide beyond 3200 cm |
| `SM_Cell_Back_01` | 310 × 310 × 300 | 24 | ground-floor wall, trim |  |
| `SM_Cell_Back_02` | 310 × 310 × 300 | 48 | wall, trim |  |
| `SM_Cell_Back_03` | 370 × 310 × 395 | 56 | wall, trim |  |
| `SM_Cell_Back_04` | 310 × 310 × 300 | 24 | wall, trim |  |
| `SM_Cell_Back_05` | 370 × 310 × 395 | 32 | wall, trim |  |
| `SM_Cell_Back_06` | 310 × 310 × 300 | 48 | wall, trim |  |
| `SM_Cell_Back_07` | 370 × 310 × 395 | 56 | wall, trim |  |
| `SM_Cell_Back_08` | 370 × 310 × 395 | 56 | wall, trim |  |
| `SM_Cell_Back_09` | 370 × 310 × 395 | 32 | wall, trim |  |
| `SM_Cell_Back_10` | 370 × 310 × 395 | 56 | wall, trim |  |
| `SM_Cell_Back_11` | 310 × 310 × 485 | 160 | wall, trim |  |
| `SM_Cell_Back_12` | 310 × 310 × 360 | 60 | wall, trim |  |
| `SM_Cell_Back_13` | 370 × 310 × 395 | 56 | wall, trim |  |
| `SM_Cell_Back_14` | 370 × 310 × 395 | 56 | wall, trim |  |
| `SM_Cell_Back_15` | 310 × 310 × 360 | 60 | wall, trim |  |
| `SM_Cell_Back_16` | 310 × 310 × 360 | 36 | wall, trim |  |
| `SM_Cell_Back_17` | 310 × 310 × 485 | 160 | wall, trim |  |
| `SM_Cell_Back_18` | 310 × 310 × 485 | 136 | wall, trim |  |
| `SM_Cell_Back_19` | 370 × 310 × 395 | 32 | wall, trim |  |
| `SM_Cell_Shop_01` | 408.1 × 310 × 300 | 64 | ground-floor wall, trim, awning |  |
| `SM_Cell_Shop_02` | 408.1 × 310 × 300 | 52 | ground-floor wall, trim, awning |  |
| `SM_Cell_Shop_03` | 408.1 × 310 × 300 | 64 | ground-floor wall, trim, awning |  |
| `SM_Cell_Shop_04` | 408.1 × 310 × 300 | 64 | ground-floor wall, trim, awning |  |
| `SM_Cell_Terminal_01` | 312 × 310 × 300 | 26 | wall, trim |  |
| `SM_Cell_Terminal_02` | 312 × 310 × 300 | 50 | wall, trim |  |
| `SM_Cell_Terminal_03` | 312 × 310 × 360 | 62 | wall, trim |  |
| `SM_Cell_Terminal_04` | 312 × 310 × 360 | 38 | wall, trim |  |
| `SM_Cell_Terminal_05` | 312 × 310 × 300 | 26 | wall, trim |  |
| `SM_Cell_Terminal_06` | 312 × 310 × 300 | 50 | wall, trim |  |
| `SM_Cell_Terminal_07` | 312 × 310 × 360 | 62 | wall, trim |  |
| `SM_Cell_Terminal_08` | 312 × 310 × 360 | 62 | wall, trim |  |
| `SM_Cell_Terminal_09` | 312 × 310 × 300 | 26 | wall, trim |  |
| `SM_Cell_Terminal_10` | 312 × 310 × 360 | 38 | wall, trim |  |
| `SM_Cell_Terminal_11` | 312 × 310 × 300 | 50 | wall, trim |  |
| `SM_Cell_Terminal_12` | 312 × 310 × 360 | 62 | wall, trim |  |
| `SM_Cell_Terminal_13` | 312 × 310 × 300 | 74 | wall, trim |  |
| `SM_Cell_Terminal_14` | 312 × 310 × 300 | 74 | wall, trim |  |
| `SM_Cell_Terminal_15` | 312 × 310 × 360 | 86 | wall, trim |  |
| `SM_Cell_Window_01` | 331 × 310 × 300 | 74 | wall, trim |  |
| `SM_Cell_Window_02` | 389.5 × 310 × 300 | 98 | wall, trim |  |
| `SM_Cell_Window_03` | 370 × 310 × 395 | 82 | wall, trim |  |
| `SM_Cell_Window_04` | 389.5 × 310 × 300 | 74 | wall, trim |  |
| `SM_Cell_Window_05` | 331 × 310 × 300 | 50 | wall, trim |  |
| `SM_Cell_Window_06` | 419.5 × 310 × 395 | 82 | wall, trim |  |
| `SM_Cell_Window_07` | 331 × 310 × 300 | 74 | wall, trim |  |
| `SM_Cell_Window_08` | 389.5 × 310 × 300 | 98 | wall, trim |  |
| `SM_Cell_Window_09` | 370 × 310 × 395 | 82 | wall, trim |  |
| `SM_Cell_Window_10` | 370 × 310 × 395 | 82 | wall, trim |  |
| `SM_Cell_Window_11` | 419.5 × 310 × 395 | 82 | wall, trim |  |
| `SM_Cell_Window_12` | 375 × 310 × 395 | 94 | wall, trim |  |
| `SM_Cell_Window_13` | 389.5 × 310 × 300 | 98 | wall, trim |  |
| `SM_Cell_Window_14` | 331 × 310 × 485 | 186 | wall, trim |  |
| `SM_Cell_Window_15` | 389.5 × 310 × 360 | 110 | wall, trim |  |
| `SM_Cell_Window_16` | 331 × 310 × 300 | 74 | wall, trim |  |
| `SM_Cell_Window_17` | 419.5 × 310 × 395 | 106 | wall, trim |  |
| `SM_Cell_Window_18` | 389.5 × 310 × 300 | 74 | wall, trim |  |
| `SM_Cell_Window_19` | 370 × 310 × 395 | 58 | wall, trim |  |
| `SM_Cell_Window_20` | 331 × 310 × 300 | 74 | wall, trim |  |
| `SM_Cell_Window_21` | 419.5 × 310 × 395 | 106 | wall, trim |  |
| `SM_Cell_Window_22` | 389.5 × 310 × 360 | 110 | wall, trim |  |
| `SM_Cell_Window_23` | 331 × 310 × 360 | 62 | wall, trim |  |
| `SM_Cell_Window_24` | 345 × 310 × 300 | 86 | wall, trim |  |
| `SM_Cell_Window_25` | 389.5 × 310 × 485 | 210 | wall, trim |  |
| `SM_Cell_Window_26` | 375 × 310 × 395 | 94 | wall, trim |  |
| `SM_Cell_Window_27` | 370 × 310 × 395 | 82 | wall, trim |  |
| `SM_Cell_Window_28` | 331 × 310 × 360 | 86 | wall, trim |  |
| `SM_Cell_Window_29` | 389.5 × 310 × 485 | 186 | wall, trim |  |
| `SM_Cell_Window_30` | 345 × 310 × 360 | 98 | wall, trim |  |
| `SM_Cell_Window_31` | 345 × 310 × 485 | 198 | wall, trim |  |
| `SM_Cell_Window_32` | 389.5 × 310 × 360 | 110 | wall, trim |  |
| `SM_Cell_Window_33` | 389.5 × 310 × 300 | 98 | wall, trim |  |
| `SM_Cell_Window_34` | 389.5 × 310 × 360 | 86 | wall, trim |  |
| `SM_Cell_Window_35` | 331 × 310 × 360 | 86 | wall, trim |  |
| `SM_Cell_Window_36` | 345 × 310 × 300 | 86 | wall, trim |  |
| `SM_Cell_Window_37` | 389.5 × 310 × 300 | 74 | wall, trim |  |
| `SM_Cell_Window_38` | 345 × 310 × 300 | 62 | wall, trim |  |
| `SM_Cell_Window_39` | 389.5 × 310 × 300 | 98 | wall, trim |  |
| `SM_Cell_Window_40` | 389.5 × 310 × 300 | 98 | wall, trim |  |
| `SM_Cell_Window_41` | 389.5 × 310 × 485 | 210 | wall, trim |  |
| `SM_Cell_Window_42` | 375 × 310 × 395 | 70 | wall, trim |  |
| `SM_Cell_Window_43` | 419.5 × 310 × 395 | 106 | wall, trim |  |
| `SM_Cell_Window_44` | 331 × 310 × 485 | 186 | wall, trim |  |
| `SM_Cell_Window_45` | 389.5 × 310 × 360 | 86 | wall, trim |  |
| `SM_Cell_Window_46` | 389.5 × 310 × 360 | 110 | wall, trim |  |
| `SM_Cell_Window_47` | 345 × 310 × 360 | 74 | wall, trim |  |
| `SM_Cell_Window_48` | 389.5 × 310 × 485 | 210 | wall, trim |  |
| `SM_Cell_Window_49` | 345 × 310 × 360 | 98 | wall, trim |  |
| `SM_Cell_Window_50` | 389.5 × 310 × 360 | 110 | wall, trim |  |
| `SM_Cell_Window_51` | 389.5 × 310 × 485 | 210 | wall, trim |  |
| `SM_Cell_Window_52` | 345 × 310 × 485 | 198 | wall, trim |  |
| `SM_Cell_Window_53` | 345 × 310 × 485 | 174 | wall, trim |  |
| `SM_Cell_Window_54` | 419.5 × 310 × 395 | 82 | wall, trim |  |
| `SM_Cell_Window_55` | 389.5 × 310 × 360 | 110 | wall, trim |  |
| `SM_Cell_Window_56` | 331 × 310 × 485 | 186 | wall, trim |  |
| `SM_Cell_Window_57` | 419.5 × 310 × 395 | 106 | wall, trim |  |
| `SM_Cell_Window_58` | 370 × 310 × 395 | 58 | wall, trim |  |
| `SM_Cell_Window_59` | 419.5 × 310 × 395 | 106 | wall, trim |  |
| `SM_Cell_Window_60` | 419.5 × 310 × 395 | 106 | wall, trim |  |
| `SM_Cell_Window_61` | 331 × 310 × 360 | 86 | wall, trim |  |
| `SM_Cell_Window_62` | 389.5 × 310 × 485 | 186 | wall, trim |  |
| `SM_Cell_Window_63` | 331 × 310 × 360 | 86 | wall, trim |  |
| `SM_Cell_Window_64` | 389.5 × 310 × 485 | 186 | wall, trim |  |
| `SM_Cell_Window_65` | 331 × 310 × 300 | 50 | wall, trim |  |
| `SM_SignBoard_W2` | 16 × 492 × 66.5 | 24 | awning, sign light | Shop name board, 2 cells wide |
| `SM_SignBoard_W3` | 16 × 738 × 66.5 | 24 | awning, sign light | Shop name board, 3 cells wide |

## assets/meshes/levels

| Mesh | Size cm | Triangles | Tint | Note |
|---|---|---|---|---|
| `SM_L1_Road1` | 19000 × 7000 × 10 | 12 | none | Use M_Road |
| `SM_L1_Road2` | 16000 × 1000 × 6 | 12 | none | Use M_Road |
| `SM_L1_Road3` | 16000 × 300 × 12 | 12 | none | Use M_Road |
| `SM_L1_Road4` | 16000 × 300 × 12 | 12 | none | Use M_Road |
| `SM_L1_Skyline1` | 42500 × 42500 × 5087.1 | 708 | none | Use M_Skyline |
| `SM_L1_Static1` | 10002 × 1720 × 821 | 2160 | none |  |
| `SM_L2_Road1` | 14000 × 17000 × 10 | 12 | none | Use M_Road |
| `SM_L2_Road2` | 9000 × 9600 × 6 | 24 | none | Use M_Road |
| `SM_L2_Skyline1` | 44200 × 44200 × 4786.8 | 708 | none | Use M_Skyline |
| `SM_L2_Static1` | 5402 × 1400.5 × 761 | 2148 | none |  |
| `SM_L3_Road1` | 15000 × 15000 × 10 | 12 | none | Use M_Road |
| `SM_L3_Road2` | 8800 × 11200 × 4 | 12 | none | Use M_Road |
| `SM_L3_Skyline1` | 40800 × 40800 × 4862.9 | 708 | none | Use M_Skyline |
| `SM_L3_Static1` | 10180 × 11200 × 1300 | 4536 | none |  |
| `SM_L3_Static2` | 80 × 400 × 120 | 72 | none |  |
| `SM_L3_Static3` | 80 × 400 × 120 | 72 | none |  |
| `SM_L3_Static4` | 80 × 400 × 120 | 72 | none |  |
| `SM_Menu_Road1` | 11000 × 1100 × 6 | 12 | none | Use M_Road |
| `SM_Menu_Skyline1` | 37400 × 37400 × 5098.6 | 708 | none | Use M_Skyline |
| `SM_Menu_Static1` | 11000 × 1800 × 743 | 1608 | none |  |

## assets/audio

16-bit mono, 22,050 Hz, made by the game's own synthesiser.

| File | Seconds | Use |
|---|---|---|
| `S_Boom.wav` | 1.50 | Every explosion. +2 dB, pitch 0.85 to 1.15 |
| `S_Launch.wav` | 0.70 | Missile fired. +2 dB |
| `S_Whoosh.wav` | 1.00 | Loops while the missile flies |
| `S_Shot.wav` | 0.14 | Goon fires. -10 dB, pitch 0.9 to 1.2 |
| `S_Pop.wav` | 0.22 | Beaten goon dissolves. -10 dB, pitch 0.45 to 0.6 |
| `S_Star.wav` | 0.50 | Each star after a shot. -8 dB, pitch 1.0 / 1.2 / 1.4 |
| `S_Beep.wav` | 0.09 | Last 10 seconds (-4 dB), defusing (-6 dB), menu (-14 dB) |
| `S_Hurt.wav` | 0.20 | Hero is hit |
| `S_Win.wav` | 1.00 | Mission won |

## assets/textures, ui and fonts

| File | Use |
|---|---|
| `textures/T_Grain.png` | Tiling noise for the road and sky. Import as linear (sRGB off) |
| `textures/T_SoftDot.png` | Blob shadows and sparks; use the alpha channel |
| `textures/T_SunShade_L1..L3.png` | Starting ground shade per level; the game bakes it again after each chain |
| `ui/T_UI_*.png` | Stars, missile, goal marker, crosshair, touch buttons and stick |
| `ui/icon.svg` | App icon source |
| `fonts/Baloo2-SemiBold / Bold / ExtraBold.ttf` | Weights 600, 700, 800 of Baloo 2, with Devanagari |
