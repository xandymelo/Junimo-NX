#!/bin/bash
# Native compile step of SAMPI-NX on macOS: runs the release's build_turbo.sh in an offline x86-64 container (Colima profile "sampi", Rosetta).
# usage: build-sampi-turbo.sh <work: has sd/, kit/, icon.jpg>   RESUME=1 keeps objects of an interrupted run, WORKNAME=<name> uses another work folder
set -euo pipefail
W=$(cd "$1" && pwd)
exec caffeinate -i docker --context colima-sampi run --rm --name sampi-turbo --network none --platform linux/amd64 -v "$W:/w" -v sampi-work:/work \
  -e TURBO_LLVM=1 -e TURBO_JIT=1 -e TURBO_JOBS=3 -e TURBO_ICON=/w/icon.jpg -e TURBO_WORK="/work/${WORKNAME:-t}" -e TURBO_LLVM_EXCLUDE="${LLVM_EXCLUDE:-MonoGame.Framework}" -e TURBO_RESUME="${RESUME:-0}" \
  sampi-turbo bash -c 'bash /w/kit/build_turbo.sh /w/sd/switch/smapi-nx; rc=$?; mkdir -p /w/logs; cp $TURBO_WORK/log/*.log /w/logs/ 2>/dev/null; exit $rc'
