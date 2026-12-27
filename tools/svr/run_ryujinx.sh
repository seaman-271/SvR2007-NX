#!/usr/bin/env bash
# The Switch NRO in Ryujinx with its own data folder (out/ryu): tools/svr/run_ryujinx.sh SECONDS NAME NRO [TOML]
set -u; root="$(cd "$(dirname "$0")/../.." && pwd)"; d="$root/out/ryu"; sd="$d/sdcard/switch/svr2007-nx"; o="$root/out/emu/$2"
pgrep -x Ryujinx >/dev/null && { echo "a Ryujinx is running: not starting"; exit 2; }
mkdir -p "$o"; cp --remove-destination "$3" "$sd/svr2007-nx.nro"; cp --remove-destination "${4:-$root/app/svr2007_switch.toml}" "$sd/svr2007.toml"
rm -rf "$sd/logs"; touch "$o/.start"
/usr/bin/ryujinx -r "$d" "$sd/svr2007-nx.nro" > "$o/ryujinx.txt" 2>&1 & p=$!
for ((i = 0; i < $1; i++)); do kill -0 $p 2>/dev/null || { echo "Ryujinx ended after $i s"; break; }; sleep 1; done
kill $p 2>/dev/null; sleep 2; kill -9 $p 2>/dev/null
find "$d/sdcard" \( -name '*.png' -o -name '*.log' -o -name '*.csv' \) -newer "$o/.start" -not -path '*/game_root/*' -exec cp -t "$o" {} +
ls -la "$o"
