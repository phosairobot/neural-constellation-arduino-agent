#!/usr/bin/env bash
set -euo pipefail
invocation_cwd=$PWD
source_path=${BASH_SOURCE[0]}
while [[ -L "$source_path" ]]; do
  source_dir=$(cd -P -- "$(dirname -- "$source_path")" && pwd)
  link_target=$(readlink -- "$source_path")
  if [[ "$link_target" = /* ]]; then source_path=$link_target; else source_path=$source_dir/$link_target; fi
done
repo_dir=$(cd -P -- "$(dirname -- "$source_path")" && pwd)
if [[ -n "${NC_PYTHON:-}" ]]; then
  python_path=$NC_PYTHON
elif [[ -x "$repo_dir/.venv/bin/python" ]]; then
  python_path=$repo_dir/.venv/bin/python
else
  python_path=$(command -v python3 || true)
fi
if [[ "$python_path" != /* ]]; then python_path=$(command -v "$python_path" || true); fi
if [[ ! -x "$python_path" ]]; then
  echo "Python 3.11+ non trovato. Imposta NC_PYTHON con un percorso eseguibile." >&2
  exit 1
fi
python_path="$(cd -P -- "$(dirname -- "$python_path")" && pwd)/$(basename -- "$python_path")"
"$python_path" -c 'import sys; sys.exit(0 if sys.version_info >= (3,11) else 1)' || {
  echo "È richiesto Python 3.11+." >&2; exit 1;
}
cd -- "$repo_dir"
exec "$python_path" -m integrations.claude_code.setup --invocation-cwd "$invocation_cwd" "$@"
