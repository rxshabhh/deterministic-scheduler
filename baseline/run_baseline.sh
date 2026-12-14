#!/usr/bin/env bash
# Measures how often plain OS scheduling exposes the lost update, for the
# README's "normal execution finds this X% of the time" number.
#
# Usage: bash baseline/run_baseline.sh <il_baseline binary> [runs=1000] [increments=2] [--stress]
#   --stress  keep every core busy with spin loops while measuring, to see
#             whether a loaded machine (more preemption) changes the rate.
#
# Core count strongly affects the result, so the machine is printed with it.
set -euo pipefail

if [[ $# -lt 1 ]]; then
    echo "usage: $0 <il_baseline binary> [runs=1000] [increments=2] [--stress]" >&2
    exit 2
fi
bin=$1
runs=${2:-1000}
increments=${3:-2}
mode=${4:-idle}

if [[ $mode == --stress ]]; then
    spinners=()
    for ((i = 0; i < $(nproc); i++)); do
        (while :; do :; done) &
        spinners+=($!)
    done
    trap 'kill "${spinners[@]}" 2>/dev/null' EXIT
    mode="stress ($(nproc) spin loops)"
fi

lost=0
start=$(date +%s.%N)
for ((i = 0; i < runs; i++)); do
    "$bin" "$increments" > /dev/null || lost=$((lost + 1))
done
end=$(date +%s.%N)

cpu=$(grep -m1 'model name' /proc/cpuinfo | cut -d: -f2 | sed 's/^ *//')
echo "machine:    $cpu, $(nproc) logical cores, $(uname -sr)"
echo "load:       $mode"
echo "program:    2 threads x $increments increments, unlocked"
echo "lost update: $lost / $runs runs ($(awk "BEGIN { printf \"%.2f\", 100 * $lost / $runs }")%)"
echo "wall time:  $(awk "BEGIN { printf \"%.2f\", $end - $start }") s"
