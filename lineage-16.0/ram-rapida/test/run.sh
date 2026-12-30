#!/bin/bash
# Runs the ARM binary with a fake backlight and prints what it writes to the DDR node, with times.
D=$(mktemp -d); H=$(dirname "$0"); sh "$H/../build.sh" $D/ram || exit 1
mkdir -p $D/sys/class/backlight/panel $D/dev; B=$D/sys/class/backlight/panel/brightness; N=$D/dev/sprd_scenario_dfs
echo 0 > $B; T0=$(date +%s%N)
qemu-arm-static -strace $D/ram $D 2> >(while read -r l; do case $l in *write*) echo "$(( ($(date +%s%N)-T0)/100000000 )) $(echo "$l" | grep -oE '640|192|0x[0-9a-f]+,3.*')";; esac; done > $D/log) & 
P=$!; export T0
sleep 12; echo 200 > $B; sleep 2; touch $N; sleep 15; echo 0 > $B; sleep 12; cat $N; echo; echo 90 > $B; sleep 1; cat $N; echo; kill $P; wc -l < $D/log
