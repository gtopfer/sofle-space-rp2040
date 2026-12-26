#!/usr/bin/env bash
set -euo pipefail

project_dir=$(cd -- "$(dirname -- "$0")/.." && pwd)
label=local.sofle.clock
support_dir="$HOME/Library/Application Support/Sofle"
agent_dir="$HOME/Library/LaunchAgents"
plist="$agent_dir/$label.plist"
domain="gui/$(id -u)"
stage=$(mktemp -d "${TMPDIR:-/tmp}/sofle-clock.XXXXXX")
trap 'rm -rf -- "$stage"' EXIT

clang -std=c11 -O2 -Wall -Wextra -Werror \
    -framework IOKit -framework CoreFoundation \
    -I "$project_dir/firmware/space_rgb" \
    "$project_dir/macos/sync-clock.c" -o "$stage/sync-clock"

plutil -create xml1 "$stage/clock.plist"
plutil -insert Label -string "$label" "$stage/clock.plist"
plutil -insert ProgramArguments -xml '<array/>' "$stage/clock.plist"
plutil -insert ProgramArguments.0 -string "$support_dir/sync-clock" "$stage/clock.plist"
plutil -insert ProgramArguments.1 -string --once "$stage/clock.plist"
plutil -insert RunAtLoad -bool YES "$stage/clock.plist"
plutil -insert StartInterval -integer 5 "$stage/clock.plist"
plutil -insert ProcessType -string Background "$stage/clock.plist"
plutil -lint "$stage/clock.plist"

mkdir -p "$support_dir" "$agent_dir"
if launchctl print "$domain/$label" >/dev/null 2>&1; then
    launchctl bootout "$domain/$label"
fi
install -m 755 "$stage/sync-clock" "$support_dir/sync-clock"
install -m 644 "$stage/clock.plist" "$plist"
launchctl bootstrap "$domain" "$plist"
printf '%s\n' "Sincronizador do Sofle instalado."
