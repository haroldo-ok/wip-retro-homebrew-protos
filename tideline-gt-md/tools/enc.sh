# two passes: the first finds the colour sets, the second keeps the best 256 of each course.  D=1 also writes the decoded pictures
gen/stream $* >/dev/null; cp gen/combos.txt gen/combos1.txt
if [ -n "$D" ]; then export DUMP=1; fi
FIXC=1 gen/stream $*
