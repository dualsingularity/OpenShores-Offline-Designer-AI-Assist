cd /tmp/gdn; export HOME=/tmp/zzhome_new QT_QPA_PLATFORM=offscreen QT_HASH_SEED=0
Z=/home/claude/os-build/bin/zzinspect
rm -f /tmp/edit/base.export; timeout 300 $Z edit /tmp/edit/base.json >/dev/null 2>&1
cd /tmp/edit; python3 mk2.py || exit; cd /tmp/gdn
timeout 300 $Z edit /tmp/edit/base.json /tmp/edit/{ok,deldoor,movedoor}.json /tmp/edit/bad_*.json 2>/dev/null | grep -E "^==|^  "
