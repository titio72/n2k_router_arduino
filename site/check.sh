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
# board and wiring pages
for s in '!!! danger' USB J_PWR1 J_PWR2 J_CAN1 TSR1-2433E; do need build-board.md "$s"; done
for s in reverse-polarity J_LED1 resistor esp32-s3-3-0 esp32-s3-gps-uart-3-0 'engine off' 'TODO (owner)' 'reads too high'; do need wiring.md "$s"; done
# firmware pages
for s in 'pio run -e esp32-s3-3-0 -t upload' '!!! danger' USB; do need flash.md "$s"; done
never flash.md esp32-s3-1-0
for s in 'off by default' '5 points' 'h:mm' 'engine must be running' 'reads too high' 'Keep DHT off'; do need setup.md "$s"; done
for s in 126992 127258 127488 127489 127506 127508 128259 129025 129026 129029 129539 129540 130310 130311 130312 130313 130314 666666 GPL-3.0 Apache; do need reference.md "$s"; done
# app page
for n in data settings stw-table devices; do
  [ -s "site/docs/img/app/$n.png" ] || fail "missing screenshot $n.png"
  need app.md "img/app/$n.png"
done
[ "$(grep -c '<figcaption>.*(sample data)</figcaption>' site/docs/app.md)" = 4 ] || fail "app.md: every screenshot must say (sample data)"
for s in 'TODO (owner): publish the app' 666666 N2KRouter; do need app.md "$s"; done
echo "ALL CHECKS PASSED"
