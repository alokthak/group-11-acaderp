#!/bin/sh
# group-11
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$project_dir"
hook_path=$(git rev-parse --git-path hooks/pre-commit)
if [ -e "$hook_path" ] && ! cmp -s tools/pre_commit.sh "$hook_path"; then
    printf 'An existing pre-commit hook is present; review it before integrating this guard.\n' >&2
    exit 1
fi
mkdir -p "$(dirname -- "$hook_path")"
cp tools/pre_commit.sh "$hook_path"
chmod +x "$hook_path"
printf 'Installed the local Group 11 staged-source check.\n'
