# Satellite TLE parser regression

Build and run this focused, offline test from the source directory:

```sh
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cc -std=gnu99 -Isrc/libsgp4sdp4 tests/tle_catalog.c \
  src/libsgp4sdp4/sgp_*.c src/libsgp4sdp4/sgp4sdp4.c \
  -lm -o "$tmp/tle-catalog"
"$tmp/tle-catalog"
```

The fixture covers numeric catalog IDs, Alpha-5 IDs, malformed fields and
line-to-line mismatches, and names at the fixed-width boundary. After a
full build, `src/xplanet -version` advertises `TLE catalog IDs: Alpha-5`.

## Bounded renderer inputs

After building headlessly with JPEG and PNG support:

```sh
sh tests/bounded-inputs.sh "$PWD/src/xplanet" "$PWD/xplanet"
```

This verifies numeric option errors and compares dynamic-origin renders:
placeholder and calendar tokens give the same position, while an empty
file leaves the current position alone. Dynamic origins do not use the
first token; timed origin files still require a valid timestamp.
