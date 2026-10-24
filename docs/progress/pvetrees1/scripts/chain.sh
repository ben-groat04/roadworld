#!/bin/bash
LOCK="/c/Users/bgbg0/Documents/Programming/roadworld/.claude/state/unreal_lane.lock"
while true; do
  if mkdir "$LOCK" 2>/dev/null; then
    if tasklist | grep -i -E "UnrealEditor|UnrealBuildTool" >/dev/null; then rmdir "$LOCK"; sleep 60; continue; fi
    break
  fi
  sleep 60
done
echo "agent/pvetrees1 $(date)" > "$LOCK/owner.txt" 2>/dev/null
trap 'rm -f "$LOCK/owner.txt" 2>/dev/null; rmdir "$LOCK" 2>/dev/null' EXIT
echo "lane taken $(date)"
R=/c/Users/bgbg0/Documents/Programming/roadworld-scratch/pvetrees1/run_ed.sh
for job in "$@"; do
  case $job in
    facts) $R facts.py facts 600;;
    *) PVE_JOB=$job $R full.py full_$job 900;;
  esac
  echo "job $job done $(date)"
done
echo "lane released $(date)"
