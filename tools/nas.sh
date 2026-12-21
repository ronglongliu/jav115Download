#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
case "${1:-}" in test|ios) action=$1;; *) echo 'nas.sh test|ios' >&2; exit 1;; esac
# SSH to the configured LAN build host; never create a task, service or persistent worker.
job="jdcopy139-$(date +%Y%m%d-%H%M%S)-$(python3 -c 'import secrets;print(secrets.token_hex(4))')"
rel="codex-hub/workspace/$job"
mkdir -p local
printf '%s\n' "$job" >"local/$action-job.txt"
remote(){ ssh -o LogLevel=ERROR -o ConnectTimeout=7 -o BatchMode=yes nas "$@"; }
if [ "$action" = test ]; then
  items='src/CopyGate.h src/MagnetFilter.h tests/bridge.c'
  cmd='clang --target=aarch64-linux-musl -Werror -Wall -Wextra -ffreestanding -fno-stack-protector -nostdlib -fuse-ld=lld -shared -fPIC -O2 -Isrc tests/bridge.c -Wl,--no-undefined -o out/libroute.so'
else
  items='src tools/build.py'
  cmd='PYTHONDONTWRITEBYTECODE=1 python3 tools/build.py'
fi
# Use a new compiler work directory per invocation, not the existing build queue.
tar -cf - $items | remote "set -eu; umask 077; mkdir '$rel'; cd '$rel'; tar -xf -; mkdir out"
remote "docker exec -w '/workspace/$job' ios-builder sh -ec '$cmd'" >"local/$action-build.log" 2>&1 || { tail -65 "local/$action-build.log";exit 1; }
cat "local/$action-build.log"
mkdir "local/$job"
remote "cd '$rel/out' && tar -cf - ." | tar -C "local/$job" -xf -
ls -lh "local/$job"
