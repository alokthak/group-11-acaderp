#!/bin/sh
# group-11
set -eu

project_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$project_dir"
make all framework-check

test_tmp=$(mktemp -d "${TMPDIR:-/tmp}/group-11-tests.XXXXXX")
trap 'rm -rf "$test_tmp"' EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
passed=0
total=0
fixtures=0

for input in tests/smoke/*.in tests/T[0-9]*.in; do
    [ -f "$input" ] || continue
    total=$((total + 1))
    expected=${input%.in}.out
    label=${input#tests/}
    case "$input" in tests/T*) fixtures=$((fixtures + 1)) ;; esac
    if [ ! -f "$expected" ]; then
        printf 'FAIL %s: expected-output file missing\n' "$label"
        continue
    fi
    fixture_dir="$test_tmp/run-$total"
    mkdir -p "$fixture_dir/build"
    ln -s "$project_dir/tests" "$fixture_dir/tests"
    if (cd "$fixture_dir" && "$project_dir/acaderp") \
        < "$input" > "$test_tmp/actual.out" 2> "$test_tmp/diagnostics.txt"; then
        if diff -u "$expected" "$test_tmp/actual.out"; then
            # Smoke input has no errors, so diagnostics must also be empty.
            case "$input" in
                tests/smoke/*)
                    if [ -s "$test_tmp/diagnostics.txt" ]; then
                        printf 'FAIL %s: unexpected diagnostics\n' "$label"
                        cat "$test_tmp/diagnostics.txt"
                        continue
                    fi
                    ;;
            esac
            passed=$((passed + 1))
            printf 'PASS %s\n' "$label"
        else
            printf 'FAIL %s: stdout mismatch\n' "$label"
        fi
    else
        printf 'FAIL %s: program returned nonzero\n' "$label"
        cat "$test_tmp/diagnostics.txt"
    fi
done

printf 'Passed %s/%s input/output checks; active assignment fixtures: %s\n' \
    "$passed" "$total" "$fixtures"
if [ "$total" -eq 0 ] || [ "$passed" -ne "$total" ]; then
    exit 1
fi
if [ "$fixtures" -lt 10 ]; then
    printf 'Framework stage: the required ten assignment fixtures are not complete yet.\n'
fi
