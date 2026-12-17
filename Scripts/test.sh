#!/bin/sh
# Play the whole game headless and check the rules. Exit code 0 means every check passed.
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
UE="${UE_ROOT:-$HOME/Games/UE_5.9}"
LOG="$ROOT/Saved/Logs/AutoTest.log"
"$UE/Engine/Binaries/Mac/UnrealEditor-Cmd" "$ROOT/SlowBoom.uproject" -game -SBAutoTest -nullrhi -nosound -unattended -nosplash -benchmark -fps=60 -abslog="$LOG" "$@" >/dev/null 2>&1
CODE=$?
grep -E "  ok   |  FAIL |AUTOTEST|Fatal error|Assertion failed" "$LOG" | sed 's/.*LogSlowBoom: Display: //'
grep -q "AUTOTEST .* 0 failed" "$LOG" || exit 1
exit $CODE
