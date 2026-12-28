#!/bin/bash
# usage: llvm-choice.sh <build_turbo.sh>   Runs the script's own rule: which assemblies get LLVM code.
rule=$(grep -m1 '^  jitllvm=1;' "$1"); bad=0
is() { TURBO_JIT=$1; n=$2; eval "$rule"; [ "$jitllvm" = "$3" ] && echo "PASS $4" || { echo "FAIL $4"; bad=1; }; }
is 1 MonoGame.Framework 0 "given a JIT build, when compiling MonoGame, then LLVM is not used"
is 1 xTile 1 "given a JIT build, when compiling xTile, then LLVM is used"
is 1 System.Private.CoreLib 1 "given a JIT build, when compiling the framework, then LLVM is used"
is 1 "Stardew_Valley" 0 "given a JIT build, when compiling the game, then LLVM is not used"
is 0 MonoGame.Framework 1 "given a build without JIT, when compiling MonoGame, then LLVM is used"
exit $bad
