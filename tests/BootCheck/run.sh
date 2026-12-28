#!/bin/bash
# usage: run.sh <BootCheck exe> <boot folder> <test...>
G="$HOME/Library/Application Support/Steam/steamapps/common/Stardew Valley/Contents/MacOS"; X=$1 B=$2; shift 2; rc=0
for t in "$@"; do echo "-- $t"; "$X" "$B" "$G" $t 2>&1 | grep -vE '^ +at ' | tail -8; [ ${PIPESTATUS[0]} = 0 ] || rc=1; done; exit $rc
