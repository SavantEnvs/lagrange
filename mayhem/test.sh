#!/usr/bin/env bash
# mayhem/test.sh — known-answer test of lagrange's lib/core (built by mayhem/build.sh with normal
# flags): build-test/lagrange_oracle runs URL resolution/punycode/canonicalisation, Gopher menu and
# text conversion, Atom feed translation and paragraph unwrapping on fixed inputs; every output line
# is compared with the golden mayhem/oracle.expected (one test per line).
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

ORACLE=build-test/lagrange_oracle
EXPECTED=mayhem/oracle.expected
if [ ! -x "$ORACLE" ]; then
  echo "missing $ORACLE — mayhem/build.sh did not build it" >&2
  emit_ctrf lagrange-oracle 0 1
  exit 1
fi
actual=$(mktemp)
"$ORACLE" > "$actual" 2>/dev/null
rc=$?
passed=0; failed=0
mapfile -t exp < "$EXPECTED"
mapfile -t got < "$actual"
for i in "${!exp[@]}"; do
  if [ "${got[$i]-<missing>}" == "${exp[$i]}" ]; then passed=$((passed+1))
  else failed=$((failed+1)); echo "FAIL line $((i+1)): expected '${exp[$i]}', got '${got[$i]-<missing>}'"; fi
done
[ "$rc" -eq 0 ] || { echo "oracle exited $rc"; failed=$((failed+1)); }
[ "${#got[@]}" -eq "${#exp[@]}" ] || { echo "line count ${#got[@]} != ${#exp[@]}"; failed=$((failed+1)); }
rm -f "$actual"
emit_ctrf lagrange-oracle "$passed" "$failed"
