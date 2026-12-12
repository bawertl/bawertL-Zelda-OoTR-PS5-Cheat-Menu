#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
for compiler in "${CC_GCC:-gcc}" "${CC_CLANG:-clang}"; do
  # The production C translation unit has no independent entry point or
  # blocking sleep/thread/fork dependency. Only the three worker entry points.
  "$compiler" -std=c11 -D_POSIX_C_SOURCE=200809L -DBGH_EMBEDDED_PROBE=1 -Wall -Wextra -Werror -Itests/mock -c main.c -o "$T/worker.o"
  nm --defined-only "$T/worker.o" | grep -Eq ' T bgh_probe_claim$'
  nm --defined-only "$T/worker.o" | grep -Eq ' T bgh_probe_start$'
  nm --defined-only "$T/worker.o" | grep -Eq ' T bgh_probe_tick$'
  if nm "$T/worker.o" | grep -Eq ' [TU] (main|nanosleep|pthread_create|fork)$'; then
    echo 'Unexpected independent entry point or blocking/thread/process dependency'; exit 1
  fi
  nm -u "$T/worker.o" | grep -Eq " U mdbg_copyout$"
  nm --defined-only "$T/worker.o" | grep -Eq ' [tT] ps5dbg_write_mem$'
  if nm -u "$T/worker.o" | grep -Eq " U (mdbg_setchar|mdbg_setshort|mdbg_setint|mdbg_setlong|ptrace)$"; then
    echo "Unexpected game write/remote-control primitive"; exit 1
  fi
  echo "$compiler: integrated worker symbols and bounded copyout/copyin imports checked"
  for name in core bridge menu game_read game_write; do
    "$compiler" -std=c11 -Wall -Wextra -Werror "tests/test_${name}.c" -o "$T/test_$name"
    "$T/test_$name"
  done
  for mode in standalone embedded; do
    opts=(); if [[ $mode == embedded ]]; then opts+=(-DTEST_EMBEDDED=1); fi
    "$compiler" -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Werror -Itests/mock "${opts[@]}" tests/test_observe.c -o "$T/test_observe"
    "$T/test_observe" > "$T/test_observe.log"
    printf '%s %s: ' "$compiler" "$mode"; tail -1 "$T/test_observe.log"
    if [[ $mode == embedded ]]; then
      grep -Fq 'REFILL WRITE_CALL id=2 guard_reason=none sdk_called=1 sdk_rc=-1 saved_errno=' "$T/test_observe.log"
      grep -Fq 'REFILL POST_ERROR id=2 post_read=ok post_val=100 post_copy=100 target_same=1' "$T/test_observe.log"
      grep -Fq 'REFILL READBACK OK id=2 before=100 after=240' "$T/test_observe.log"
      grep -Fq 'REFILL STOP id=3 reason=readback_unconfirmed' "$T/test_observe.log"
      grep -Fq 'REFILL REQUEST refused backend disabled id=1' "$T/test_observe.log"
      grep -F 'Embedded write path:' "$T/test_observe.log"
    fi
  done
done
for compiler in "${CXX_GCC:-g++}" "${CXX_CLANG:-clang++}"; do
  "$compiler" -std=c++17 -Wall -Wextra -Werror tests/test_menu_renderer.cpp -o "$T/test_menu_renderer"
  "$T/test_menu_renderer"
done
python3 tests/test_patch.py
