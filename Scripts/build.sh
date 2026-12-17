#!/bin/sh
# Compile the editor target. Set UE_ROOT if the engine lives elsewhere.
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
UE="${UE_ROOT:-$HOME/Games/UE_5.9}"
exec "$UE/Engine/Build/BatchFiles/Mac/Build.sh" SlowBoomEditor Mac Development -project="$ROOT/SlowBoom.uproject" -waitmutex "$@"
