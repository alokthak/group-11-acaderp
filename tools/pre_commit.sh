#!/bin/sh
# group-11
set -eu
project_dir=$(git rev-parse --show-toplevel)
cd "$project_dir"
exec python3 tools/check_repository.py --staged
