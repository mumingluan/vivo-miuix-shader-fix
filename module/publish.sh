#!/system/bin/sh

# Sourceable helper. The installer supplies the fixed private runtime directory.
publish_payload() {
  payload_source="$1/lib/arm64-v8a/payload.so"
  runtime_dir="$2"
  [ -f "$payload_source" ] || return 1
  expected=$(cut -d ' ' -f 1 "$1/lib/arm64-v8a/payload.sha256") || return 1
  [ "${#expected}" -eq 64 ] || return 1
  case "$expected" in *[!0-9a-f]*) return 1 ;; esac
  [ ! -L "$runtime_dir" ] || return 1
  mkdir -p "$runtime_dir" || return 1
  chown 0:0 "$runtime_dir" && chmod 0700 "$runtime_dir" || return 1
  payload_temp="$runtime_dir/payload.so.next.$$"
  cp -f "$payload_source" "$payload_temp" || { rm -f "$payload_temp"; return 1; }
  chown 0:0 "$payload_temp" && chmod 0600 "$payload_temp" || { rm -f "$payload_temp"; return 1; }
  actual=$(sha256sum "$payload_temp") || { rm -f "$payload_temp"; return 1; }
  actual=${actual%% *}
  [ "$actual" = "$expected" ] || { rm -f "$payload_temp"; return 1; }
  # The Zygisk loader opens this verified runtime inode directly in zygote.
  chcon u:object_r:system_file:s0 "$payload_temp" || { rm -f "$payload_temp"; return 1; }
  # Rename replaces the directory entry, leaving existing mapped inodes intact.
  mv -f "$payload_temp" "$runtime_dir/payload.so" || { rm -f "$payload_temp"; return 1; }
}
