#!/bin/sh
# Import assets/ into Content/SlowBoom. Close the project in the editor first.
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
UE="${UE_ROOT:-$HOME/Games/UE_5.9}"
"$UE/Engine/Binaries/Mac/UnrealEditor-Cmd" "$ROOT/SlowBoom.uproject" -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -run=pythonscript "-script=$ROOT/Scripts/${1:-import_assets.py}" -unattended -nosplash -AllowCommandletRendering -RenderOffscreen "-abslog=$ROOT/Saved/Logs/Import.log" >/dev/null 2>&1
echo "exit $?"
grep -E "SBIMPORT|Error:|Traceback|Success -" "$ROOT/Saved/Logs/Import.log" | sed 's/^\[[^]]*\]\[[^]]*\]//' | sort -u
