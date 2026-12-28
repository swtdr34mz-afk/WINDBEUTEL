#!/bin/sh
# job.sh OUTDIR KIND NUMBER: f = one place of the bellows (0..20), r = the room without it, its shadow at five places (0..4), 5 also candle and glass, k = eight places of the knobs (0..7), b = the board dark (0) or alight (1)
D=$(dirname "$0"); mkdir -p "$1"
case $2 in
f) PARTS=1 KEYS='[]' python3 "$D/scene.py" "$1/f$(printf %02d $3)" ${PCT:-125} ${SPP:-88} $(python3 -c "print(.08+.92*$3/20)") 1 ;;
r) PARTS=room KEYS='[]' python3 "$D/scene.py" "$1/r$3" ${PCT:-125} ${SPP:-88} $(python3 -c "print((.08+.92*$3/4,.724)[$3==5])") $([ $3 = 5 ] && echo 1 || echo 0) ;;
k) for i in 0 1 2 3 4 5 6 7; do n=$(($3*8+i)); MODE=$n python3 "$D/front.py" "$1/k$(printf %02d $n).png" ${PCT:-125} 48; done ;;
b) MODE=$([ $3 = 1 ] && echo lit || echo off) python3 "$D/front.py" "$1/b$3.png" ${PCT:-125} 72 ;;
esac > "$1/log-$2$3.txt" 2>&1
