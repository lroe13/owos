#!/usr/bin/env bash
# Host-only, loopback browser viewer for the Pi emulator's VNC display.
set -euo pipefail
project_root=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
novnc_dir="$project_root/.cache/novnc"
proxy_dir="$novnc_dir/utils/websockify"
url='http://127.0.0.1:6080/vnc.html?autoconnect=true&resize=scale'
check_only=false
if [[ $# -eq 1 && $1 == --check ]]; then
    check_only=true
elif [[ $# -ne 0 ]]; then
    echo "Usage: $0 [--check]" >&2
    exit 2
fi
fail() { echo "Error: $*" >&2; exit 1; }
command -v git >/dev/null || fail 'Git is required'
command -v python3 >/dev/null || fail 'Python 3 is required'
verify_checkout() {
    local directory=$1 repository=$2 commit=$3 excluded=${4:-}
    [[ ! -L "$directory" ]] || fail "Refusing symlink checkout: $directory"
    if [[ ! -e "$directory" ]]; then
        mkdir -p "$(dirname "$directory")"
        git init "$directory"
        git -C "$directory" remote add origin "$repository"
        git -C "$directory" fetch --depth 1 origin "$commit"
        git -C "$directory" checkout --detach "$commit"
    fi
    [[ -d "$directory/.git" ]] || fail "Existing path is not a standalone checkout: $directory"
    [[ $(git -C "$directory" remote get-url origin) == "$repository" ]] || fail "Unexpected repository: $directory"
    [[ $(git -C "$directory" rev-parse HEAD) == "$commit" ]] || fail "Unexpected commit: $directory"
    local changes
    if [[ -n "$excluded" ]]; then
        changes=$(git -C "$directory" status --porcelain --untracked-files=all -- . ":(exclude)$excluded")
    else
        changes=$(git -C "$directory" status --porcelain --untracked-files=all)
    fi
    [[ -z "$changes" ]] || fail "Checkout has local changes; leaving them untouched: $directory"
}
verify_checkout "$novnc_dir" https://github.com/novnc/noVNC.git \
    e8b5024d4603587b29ffede4fbd28b1fa2939829 utils/websockify
verify_checkout "$proxy_dir" https://github.com/novnc/websockify.git \
    1e284ea2c825377ec09b40164b64f6e0778e31fc
# The pinned local runner uses Python directly; no global package install or floating auto-download.
(cd "$proxy_dir" && python3 -m websockify --help >/dev/null)
if "$check_only"; then
    echo 'Pinned viewer checkouts and Python entry point verified; no server started.'
    exit 0
fi
python3 - <<'PY'
import socket
import sys
with socket.socket() as listener:
    try:
        listener.bind(('127.0.0.1', 6080))
    except OSError as error:
        sys.exit(f'Cannot start viewer on 127.0.0.1:6080: {error}. Existing processes are untouched.')
PY
printf 'Open %s\nKeep this terminal open; Ctrl+C stops only the viewer.\n' "$url"
exec "$proxy_dir/run" --file-only --web "$novnc_dir" 127.0.0.1:6080 127.0.0.1:5909
