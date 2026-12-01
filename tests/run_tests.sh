#!/usr/bin/env bash
# Integration tests: drive the CVFS shell with scripted input and check what it prints.
# Usage: tests/run_tests.sh ./cvfs
set -u

BIN="${1:-./cvfs}"
pass=0
fail=0

run() {
    printf '%s' "$1" | timeout 10 "$BIN" 2>&1
}

report() {
    if [ "$1" -eq 0 ]; then
        echo "ok    $2"
        pass=$((pass + 1))
    else
        echo "FAIL  $2: $3"
        echo "$4" | tail -n 12 | sed 's/^/      | /'
        fail=$((fail + 1))
    fi
}

# expect NAME INPUT TEXT : the session exits cleanly and prints TEXT
expect() {
    local out status
    out=$(run "$2"); status=$?
    if [ "$status" -ne 0 ]; then report 1 "$1" "exit status $status" "$out"; return; fi
    if grep -qF -- "$3" <<<"$out"; then report 0 "$1"; else report 1 "$1" "missing '$3'" "$out"; fi
}

# expect_line NAME INPUT LINE : some output line is exactly LINE
expect_line() {
    local out status
    out=$(run "$2"); status=$?
    if [ "$status" -ne 0 ]; then report 1 "$1" "exit status $status" "$out"; return; fi
    if grep -qxF -- "$3" <<<"$out"; then report 0 "$1"; else report 1 "$1" "no line equal to '$3'" "$out"; fi
}

# expect_count NAME INPUT TEXT N : TEXT appears exactly N times
expect_count() {
    local out status n
    out=$(run "$2"); status=$?
    if [ "$status" -ne 0 ]; then report 1 "$1" "exit status $status" "$out"; return; fi
    n=$(grep -oF -- "$3" <<<"$out" | wc -l)
    if [ "$n" -eq "$4" ]; then report 0 "$1"; else report 1 "$1" "'$3' seen $n times, expected $4" "$out"; fi
}

P='Marvellous VFS : >'
LONG=$(printf 'x%.0s' $(seq 1 150))
LONGNAME=$(printf 'n%.0s' $(seq 1 60))

expect_line  "create, write, read"           $'create notes.txt 3\nwrite notes.txt\nHello CVFS\nread notes.txt 5\nexit\n' "${P}Hello"
expect       "write reports bytes written"   $'create notes.txt 3\nwrite notes.txt\nHello CVFS\nexit\n' "10 byte(s) written"
expect_line  "lseek from start, then read"   $'create notes.txt 3\nwrite notes.txt\nHello CVFS\nlseek notes.txt 6 0\nread notes.txt 4\nexit\n' "${P}CVFS"
expect_line  "read never returns garbage"    $'create a.txt 3\nwrite a.txt\nabc\nread a.txt 50\nexit\n' "${P}abc"
expect       "duplicate create is refused"   $'create a.txt 3\ncreate a.txt 3\nexit\n' "File already exists"
expect_count "rm frees the name for reuse"   $'create a.txt 3\nrm a.txt\ncreate a.txt 3\nexit\n' "successfully created" 2
expect       "unknown file does not hang"    $'create a.txt 3\nwrite b.txt\nexit\n' "is the file open?"
expect       "oversized write is clamped"    "create big.txt 3"$'\n'"write big.txt"$'\n'"${LONG}"$'\n'"exit"$'\n' "50 byte(s) were not written"
expect       "truncate empties the file"     $'create a.txt 3\nwrite a.txt\nabc\ntruncate a.txt\nread a.txt 3\nexit\n' "Reached at the end of the file"
expect_count "closeall closes every file"    $'create a.txt 3\ncreate b.txt 3\ncloseall\nread a.txt 1\nread b.txt 1\nexit\n' "is the file open?" 2
expect       "write-only file is not readable" $'create w.txt 2\nopen w.txt 1\nexit\n' "Permission denied"
expect       "only five inodes exist"        $'create a 3\ncreate b 3\ncreate c 3\ncreate d 3\ncreate e 3\ncreate f 3\nexit\n' "There is no inodes"
expect       "ls lists created files"        $'create report.txt 3\nls\nexit\n' "report.txt"
expect       "end of input ends the session" $'create a.txt 3\n' "File is successfully created"
expect       "long names are rejected"       "create ${LONGNAME} 3"$'\n'"exit"$'\n' "incorrect parameter"
expect       "lseek past the end fails"      $'create a.txt 3\nwrite a.txt\nabc\nlseek a.txt 500 0\nexit\n' "Unable to perform lseek"
expect       "stat shows file details"       $'create a.txt 3\nwrite a.txt\nabc\nstat a.txt\nexit\n' "Actual File Size : 3"

echo
echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
