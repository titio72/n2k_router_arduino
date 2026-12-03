#!/usr/bin/env bash
# Builds the site strictly and checks the content rules from the design.
set -euo pipefail
export NO_MKDOCS_2_WARNING=1
cd "$(dirname "$0")/.."
fail() { echo "CHECK FAILED: $*" >&2; exit 1; }
need() { grep -qF -- "$2" "site/docs/$1" || fail "$1: missing '$2'"; }
never() { ! grep -qF -- "$2" "site/docs/$1" || fail "$1: must not mention '$2'"; }

[ -f site/mkdocs.yml ] || fail "no site/mkdocs.yml"
[ -d site/.venv ] || python3 -m venv site/.venv
site/.venv/bin/pip install -q -r site/requirements.txt
# no -q: quiet mode stops mkdocs counting warnings, so --strict would never fail
site/.venv/bin/mkdocs build --strict -f site/mkdocs.yml 2>&1 | { grep -vE '^INFO' || true; }
! find site/site -path '*superpowers*' | grep -q . || fail "internal docs/superpowers published"
! grep -rqi 'coming soon' site/docs || [ "${ALLOW_STUBS:-0}" = 1 ] || fail "a page is still a stub"
echo "ALL CHECKS PASSED"
