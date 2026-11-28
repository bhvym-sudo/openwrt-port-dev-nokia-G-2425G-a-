#!/usr/bin/env bash
set -euo pipefail

if (( $# != 1 )); then
  printf 'Usage: %s ONTUSER@ROUTER_IP\n' "$0" >&2
  exit 2
fi

router=$1
backup_dir=stock-backup
umask 077
mkdir -p "$backup_dir"
chmod 700 "$backup_dir"

# Reuse one authenticated SSH connection. Unix sockets have a short path limit.
socket_dir=$(mktemp -d /tmp/nokia-ssh.XXXXXX)
ssh_opts=(-n -o ControlMaster=auto -o ControlPersist=15m -o "ControlPath=$socket_dir/ctl")
cleanup() {
  ssh -o "ControlPath=$socket_dir/ctl" -O exit "$router" >/dev/null 2>&1 || true
  rmdir "$socket_dir" 2>/dev/null || true
}
trap cleanup EXIT

ssh "${ssh_opts[@]}" "$router" 'cat /proc/mtd' > "$backup_dir/proc-mtd.txt"
chmod 600 "$backup_dir/proc-mtd.txt"
expected_count=$(awk '$1 ~ /^mtd[0-9]+:$/ && $1 != "mtd4:" { count++ } END { print count+0 }' "$backup_dir/proc-mtd.txt")
processed_count=0

while read -r part size erase name; do
  [[ $part == mtd[0-9]*: ]] || continue
  idx=${part#mtd}
  idx=${idx%:}

  # mtd4 (rootfs) is nested within mtd3 (linux), not a separate flash region.
  [[ $idx == 4 ]] && continue
  processed_count=$((processed_count + 1))

  name=${name//\"/}
  [[ $name =~ ^[a-zA-Z0-9_-]+$ ]] || {
    printf 'Unexpected partition name: %s\n' "$name" >&2
    exit 1
  }
  expected=$((16#$size))
  out="$backup_dir/mtd${idx}-${name}.bin"

  if [[ -f $out && $(stat -c %s "$out") -eq $expected ]]; then
    chmod 600 "$out"
    printf 'Already backed up: %s (%s bytes)\n' "$out" "$expected"
    continue
  fi

  temp="$out.partial"
  printf 'Reading mtd%s (%s, %s bytes)...\n' "$idx" "$name" "$expected"
  if ! ssh "${ssh_opts[@]}" "$router" "cat /dev/mtd$idx" > "$temp"; then
    printf 'Read failed for mtd%s; partial file: %s\n' "$idx" "$temp" >&2
    exit 1
  fi

  actual=$(stat -c %s "$temp")
  if (( actual != expected )); then
    printf 'Size mismatch for mtd%s: expected %s, got %s; partial file: %s\n' \
      "$idx" "$expected" "$actual" "$temp" >&2
    exit 1
  fi
  mv -- "$temp" "$out"
  chmod 600 "$out"
  printf 'Saved %s\n' "$out"
done < "$backup_dir/proc-mtd.txt"

if (( processed_count != expected_count )); then
  printf 'Incomplete partition list: processed %s of %s partitions\n' \
    "$processed_count" "$expected_count" >&2
  exit 1
fi

sha256sum "$backup_dir"/mtd*.bin > "$backup_dir/SHA256SUMS"
chmod 600 "$backup_dir/SHA256SUMS"
printf 'Backup complete. Checksums: %s/SHA256SUMS\n' "$backup_dir"
