# Satellite TLE parser regression

Run `make check` after configuring the renderer. The focused offline test
uses no desktop, optional image codecs, or external data. To run it
without configuring, use this command from the source directory:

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
