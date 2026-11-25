#!/usr/bin/env bash
set -euo pipefail
repo="$(cd "$(dirname "$0")/.." && pwd)"
module="${1:-$repo/build-local/obs-urlsource.so}"
root=$(mktemp -d /tmp/urlsource-snapshot-native.XXXXXX)
cfg="$root/home/.config/obs-studio"
mkdir -p "$cfg/plugins/obs-urlsource/bin/64bit" "$cfg/plugins/snapshot-probe/bin/64bit" "$cfg/plugins/obs-urlsource/data"
cp "$module" "$cfg/plugins/obs-urlsource/bin/64bit/"
cp -a "$repo/data/." "$cfg/plugins/obs-urlsource/data/"
printf '[General]\nFirstRun=true\n' >"$cfg/user.ini"
g++ -std=c++17 -fPIC -shared "$repo/tests/snapshot-native-probe.cpp" -o "$cfg/plugins/snapshot-probe/bin/64bit/snapshot-probe.so" $(pkg-config --cflags --libs Qt6Widgets) -I"$repo/src" -I/usr/include/obs -lobs -lobs-frontend-api
python3 "$repo/tests/http-native-server.py" "$root" >"$root/server.log" 2>&1 &
http=$!
trap 'kill "$http" 2>/dev/null || true' EXIT
for i in $(seq 1 50); do [[ -s "$root/port" ]] && break; sleep .1; done
[[ -s "$root/port" ]]
echo "Evidence: $root"
set +e
timeout 26s xvfb-run -a -s '-screen 0 1600x1000x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" URLSOURCE_TEST_ROOT="$root" LIBGL_ALWAYS_SOFTWARE=1 NO_PROXY=127.0.0.1 obs --multi --disable-shutdown-check --no-updater >"$root/obs.log" 2>&1
rc=$?
set -e
echo "OBS_EXIT=$rc"
grep SNAPPROBE "$root/obs.log" || true
[[ "$rc" == 0 ]]
[[ $(grep -c 'SNAPPROBE .*=[1]$' "$root/obs.log") == 20 ]]
! grep -q 'SNAPPROBE .*=[0]$' "$root/obs.log"
