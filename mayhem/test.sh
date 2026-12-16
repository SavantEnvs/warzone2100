#!/usr/bin/env bash
# mayhem/test.sh: run upstream's standalone unit tests (vp9 bitstream helpers, terrain surface
# math) and a wzmaplib known-answer check over upstream's bundled skirmish maps (built by build.sh).
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
cd "$SRC"

emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

T="$SRC/build_tests"
for b in vp9_bitstream_test terrain_surface_test maploadcheck; do
  [ -x "$T/$b" ] || { echo "missing $T/$b — build.sh did not build it" >&2; emit_ctrf wz-tests 0 1; exit 1; }
done
passed=0; failed=0

out=$("$T/vp9_bitstream_test" 2>&1); rc=$?; echo "$out"
if [ $rc -eq 0 ] && grep -q '^vp9_bitstream_test: passed$' <<<"$out"; then passed=$((passed+1)); else echo "FAIL vp9_bitstream_test"; failed=$((failed+1)); fi

out=$("$T/terrain_surface_test" 2>&1); rc=$?; echo "$out"
if [ $rc -eq 0 ] && grep -Eq '^PASS: [1-9][0-9]* checks, 0 failures$' <<<"$out"; then passed=$((passed+1)); else echo "FAIL terrain_surface_test"; failed=$((failed+1)); fi

# One test per bundled map: its load result must match the golden line.
maps=()
while read -r name _; do maps+=("$name"); done < "$SRC/mayhem/maploadcheck.golden"
actual=$(cd "$SRC/data/mp/multiplay/maps" && "$T/maploadcheck" "${maps[@]}" 2>/dev/null)
while IFS= read -r want; do
  name=${want%% *}
  got=$(grep -m1 "^$name " <<<"$actual")
  if [ "$got" = "$want" ]; then passed=$((passed+1)); else echo "FAIL map $name: want '$want' got '$got'"; failed=$((failed+1)); fi
done < "$SRC/mayhem/maploadcheck.golden"

emit_ctrf wz-tests "$passed" "$failed"
