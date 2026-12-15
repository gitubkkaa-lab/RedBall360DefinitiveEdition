#!/bin/sh
# Red Ball 4 Volume 2's data from the Flash game (Tournament Edition), as build_rb4f.sh makes Volume 1's: data/rb4f2 (the
# board, the sounds), data/rb4f2_lNN (a level each), data/rb4f2_intro and data/rb4f2_end (the animations).
# Containers: the waters (19 frames of a few morphing parts), the boxes (their helmet), the boss, the achievement's banner.
set -e
cd "$(dirname "$0")/../.."
SWF=source/rb4/Red_Ball_4_Vol.2_-_Tournament_Edition.swf
C=770,455,520,586,811,396,622,662,347,702,763,312,441,889,888,1029
mkdir -p data/rb4f2/_work
[ -f data/rb4f2/_work/swf.xml ] || java -jar ${JPEXS_DIR:-/tmp/claude-0/jpexs/dist}/ffdec-cli.jar -swf2xml $SWF data/rb4f2/_work/swf.xml
python3 tools/assets/build_assets.py $SWF data/rb4f2 --zoom 1.5 --placed-scale --no-levels --containers $C \
	--classes Game --stream InGame4,Boss,MainMenu,PreGameAnimation,FinalAnimation
rm -f data/rb4f2/sounds/PreloaderReady.wav data/rb4f2/sounds/MouseOver.wav
n=0
for i in 01 02 03 04 05 06 07 08 09 10 11 12 13 14 15; do
	d=data/rb4f2_l$i
	mkdir -p $d/_work
	[ -f $d/_work/swf.xml ] || cp data/rb4f2/_work/swf.xml $d/_work/
	python3 tools/assets/build_assets.py $SWF $d --zoom 1.5 --placed-scale --zoom-min @tools/assets/rb4f2_zoom_min.txt --no-levels --no-sounds \
		--roots Levels.Level_$i --containers $C --classes CheckFlag,Bubbles &
	n=$((n + 1))
	[ $((n % 4)) -ne 0 ] || wait
done
wait
for d in rb4f2_intro rb4f2_end; do mkdir -p data/$d/_work; [ -f data/$d/_work/swf.xml ] || cp data/rb4f2/_work/swf.xml data/$d/_work/; done
python3 tools/assets/build_assets.py $SWF data/rb4f2_intro --zoom 1.5 --placed-scale --upscale 4 --morph-max 24 --no-levels --no-sounds \
	--classes - --roots '#1220' &
python3 tools/assets/build_assets.py $SWF data/rb4f2_end --zoom 1.5 --placed-scale --upscale 4 --morph-max 24 --no-levels --no-sounds \
	--classes - --roots '#1294' &
wait
