#!/bin/sh
# Play the game with real rendering and save screenshots to Saved/Shots.
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
UE="${UE_ROOT:-$HOME/Games/UE_5.9}"
mkdir -p "$ROOT/Saved/Shots"
"$UE/Engine/Binaries/Mac/UnrealEditor-Cmd" "$ROOT/SlowBoom.uproject" -game -SBAutoTest "-SBShots=$ROOT/Saved/Shots" -RenderOffscreen -windowed -ResX=1600 -ResY=900 -ForceRes -nosound -unattended -nosplash -benchmark -fps=30 -abslog="$ROOT/Saved/Logs/Shots.log" >/dev/null 2>&1
grep -E "  FAIL |AUTOTEST" "$ROOT/Saved/Logs/Shots.log" | sed 's/.*LogSlowBoom: Display: //'
