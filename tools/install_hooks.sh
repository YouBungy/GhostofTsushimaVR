#!/bin/sh
set -eu
ROOT=$(git rev-parse --show-toplevel)
cd "$ROOT"
HOOK=$(git rev-parse --git-path hooks/pre-push)
if [ -e "$HOOK" ] && ! grep -q 'GoTVR publication guard' "$HOOK"; then
  echo 'Existing pre-push hook preserved. Integrate tools/check_publish.sh before replacing it.' >&2
  exit 1
fi
mkdir -p "$(dirname "$HOOK")"
cat > "$HOOK" <<'HOOK'
#!/bin/sh
# GoTVR publication guard
set -eu
sh tools/check_publish.sh --all
while read -r local_ref local_sha remote_ref remote_sha; do
  case "$local_sha" in 0000000000000000000000000000000000000000) continue ;; esac
  sh tools/check_publish.sh --revision "$local_sha"
done
HOOK
chmod +x "$HOOK"
echo 'Installed GoTVR publication guard.'
