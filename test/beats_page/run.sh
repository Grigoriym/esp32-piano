#!/usr/bin/env bash
# Clicks through docs/beats.html in headless Firefox against a fake toy (the real one, its list and the
# running service aren't touched; sound muted) and leaves a screenshot. By hand, not in CI:
#   test/beats_page/run.sh [width,height]
set -u
cd "$(dirname "$0")/../.."
S=$(mktemp -d)
mkdir -p "$S/x/docs" "$S/x/build-host" "$S/ff"
cp -r tools main "$S/x/"
tools/build_synth.sh && cp build-host/chicco_synth "$S/x/build-host/"
python3 tools/gen_edm_kit_sf2.py "$S/x/build-host/edm_kit.sf2"
python3 - "$S" <<'P'
import sys
page, test = open('docs/beats.html').read(), open('test/beats_page/page_test.js').read()
open(sys.argv[1] + '/x/docs/beats.html', 'w').write(page.replace(
    '</body>', '<img src="http://127.0.0.1:21998/slow" hidden><script>' + test + '</script></body>'))
P
python3 test/beats_page/fake_toy.py "$S" >"$S/server.log" 2>&1 &
F=$!
timeout 10 bash -c 'until curl -sf http://127.0.0.1:21999/api/beats >/dev/null; do sleep 0.1; done'
printf 'user_pref("media.autoplay.default",0);\nuser_pref("media.autoplay.blocking_policy",0);\nuser_pref("media.volume_scale","0.0");\n' >"$S/ff/user.js"
timeout 60 firefox --headless --profile "$S/ff" --no-remote --window-size "${1:-1280,1700}" --screenshot "$S/page.png" http://127.0.0.1:21999/beats >/dev/null 2>&1
pkill -P $F; kill $F 2>/dev/null
cat "$S/result.txt" || { cat "$S/server.log"; exit 1; }
echo; echo "screenshot: $S/page.png"
! grep -q '^FAIL' "$S/result.txt"
