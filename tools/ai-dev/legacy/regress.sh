out=$1; rm -rf $out; mkdir -p $out
export HOME=/tmp/zzhome_new QT_QPA_PLATFORM=offscreen QT_HASH_SEED=0; Z=/home/claude/os-build/bin/zzinspect
cd /tmp/gdn
for f in /home/claude/openshores-experimental/docs/ai/examples/*.json; do timeout 200 $Z aiimport $f > $out/ex_$(basename $f) 2>/dev/null; echo "$? $(basename $f)" >> $out/ex_status; done
bash /tmp/edit/run.sh > $out/run 2>&1
cd /tmp/gdn; timeout 400 $Z edit /tmp/edit/base.json /tmp/edit/c_*.json 2>/dev/null > $out/c
cp /tmp/edit/c_*.after $out/ 
timeout 400 $Z edit /tmp/s2b/after.SoH /tmp/s2b/[rmp]_*.json /tmp/s2b/stage2b-changes.json 2>/dev/null > $out/s2b
cp /tmp/s2b/*.after $out/
cd /tmp/s2b; for s in all all2 lt wk; do timeout 500 python3 $s.py > $out/py_$s 2>&1; echo "$? $s" >> $out/py_status; done
cp /tmp/s2b/l*.after $out/ 2>/dev/null
exit 0
