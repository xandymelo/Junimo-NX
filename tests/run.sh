#!/bin/bash
# Runs the package checks on a throw-away APFS clone of out/sdcard.
set -euo pipefail
cd "$(dirname "$0")/.."
export DOTNET_ROOT=/opt/homebrew/opt/dotnet/libexec DOTNET_CLI_TELEMETRY_OPTOUT=1
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
cp -Rc out/sdcard "$T/sd"
[ -f vendor/SvpcAutoPatcher.cs ] || { echo "vendor/SvpcAutoPatcher.cs missing"; exit 2; }
sed -e "s#\"/mono/#\"$T/sd/mono/#g" -e "s#string coreLoc = typeof(object).Assembly.Location;#string coreLoc = null;#" vendor/SvpcAutoPatcher.cs > "$T/Patcher.cs"
dotnet run --project tests/PackageCheck -c Release -p:PatcherSource="$T/Patcher.cs" -- "$T/sd"
