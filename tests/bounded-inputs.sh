#!/bin/sh
# Usage: bounded-inputs.sh /absolute/path/to/xplanet /absolute/path/to/assets
set -eu
binary=$1
assets=$2
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' 0
mkdir "$scratch/home"
export HOME="$scratch/home" LC_ALL=C
cd "$scratch"
render()
{
    "$binary" -searchdir "$assets" -target earth -projection rectangular \
        -geometry 320x160 -num_times 1 "$@"
}
assert_error()
{
    expected=$1
    shift
    if render "$@" >rejected.log 2>&1; then
        echo "Expected render options to be rejected: $*" >&2
        exit 1
    fi
    grep -F "$expected" rejected.log
}
assert_error 'Invalid -date' -date 20260320.1200 -output rejected.png
assert_error 'Invalid -glare' -date 20260320.120000 -glare 10abc -output rejected.png
test ! -e rejected.png
printf '0.0 100 20 40\n' >placeholder
printf '20260320.120000 100 20 40\n' >dated
: >empty
printf "0.0 1000 0 0\n" >baseline
render -date 20260320.120000 -dynamic_origin "$PWD/placeholder" -output placeholder.png
render -date 20260320.120000 -dynamic_origin "$PWD/dated" -output dated.png
cmp placeholder.png dated.png
render -date 20260320.120000 -dynamic_origin "$PWD/empty" -output empty.png
render -date 20260320.120000 -dynamic_origin "$PWD/baseline" -output default.png
cmp empty.png default.png
if cmp -s placeholder.png default.png; then
    echo "The dynamic origin did not affect the render." >&2
    exit 1
fi
printf '%s\n' 'Bounded numeric options and legacy dynamic origin passed'
