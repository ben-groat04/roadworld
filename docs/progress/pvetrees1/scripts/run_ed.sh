#!/bin/bash
# usage: run_ed.sh script.py logname [timeout_s]  (caller holds the Unreal lane lock)
WS="C:/Users/bgbg0/Documents/Programming/roadworld-scratch/pvetrees1"

cd /c/UE_5.8/Engine/Binaries/Win64
timeout ${3:-900} env "UE-LocalDataCachePath=C:/UEDDC" ./UnrealEditor-Cmd.exe "$WS/PVE1/PVE1.uproject" -ExecutePythonScript="$WS/py/$1" -unattended -nosplash -nopause -NoSound -nosourcecontrol -NoLoadingScreen -windowed -ForceRes -ResX=1920 -ResY=1080 -RenderOffscreen -graphicsadapter=0 -stdout -FullStdOutLogOutput -abslog="$WS/out/$2.log" >/dev/null 2>&1
echo "exit $?"
