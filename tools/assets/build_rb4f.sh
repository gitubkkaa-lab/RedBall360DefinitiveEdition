#!/bin/sh
# Red Ball 4 Volume 1's data from the Flash game (Tournament Edition; JPEXS at $JPEXS_DIR, default
# /tmp/claude-0/jpexs/dist), in libraries the Xbox holds two at a time: data/rb4f (the board, the pause, the sounds)
# and data/rb4f_lNN, one a level (its art, the player, the boxes, the stars and the flags placed in it).
# The stage (640x480) is drawn 720/480 = 1.5 times bigger: zoom 1.5 is a pixel per pixel; the big ground pieces
# (past 1000 px) too, on pages of their own; the sprites the game scales up in code at the zoom rb4f_zoom_min.txt gives. Containers: the waters (a long animation of a few moving parts), the boxes (their helmet), the boss and its fall.
set -e
cd "$(dirname "$0")/../.."
SWF=source/rb4/Red_Ball_4_Vol.1_-_Tournament_Edition.swf
C=128,837,602,836,59,663,970,403,718,636,757,551,447,242,370,324
mkdir -p data/rb4f/_work
[ -f data/rb4f/_work/swf.xml ] || java -jar ${JPEXS_DIR:-/tmp/claude-0/jpexs/dist}/ffdec-cli.jar -swf2xml $SWF data/rb4f/_work/swf.xml
python3 tools/assets/build_assets.py $SWF data/rb4f --zoom 1.5 --placed-scale --no-levels --containers $C \
	--classes Game --stream InGame1,InGame2,InGame3,Boss,MainMenu,PreGameAnimation,FinalAnimation
rm -f "data/rb4f/sounds/§_-1z§.wav" data/rb4f/sounds/PreloaderReady.wav data/rb4f/sounds/MouseOver.wav
n=0
for i in 01 02 03 04 05 06 07 08 09 10 11 12 13 14 15; do
	d=data/rb4f_l$i
	mkdir -p $d/_work
	[ -f $d/_work/swf.xml ] || cp data/rb4f/_work/swf.xml $d/_work/
	python3 tools/assets/build_assets.py $SWF $d --zoom 1.5 --placed-scale --zoom-min @tools/assets/rb4f_zoom_min.txt --no-levels --no-sounds \
		--roots Levels.Level_$i --containers $C --classes _-Ap,_-FM &
	n=$((n + 1))
	[ $((n % 4)) -ne 0 ] || wait
done
wait
# the animations before the first level and after the last, a library each
for d in rb4f_intro rb4f_end; do mkdir -p data/$d/_work; [ -f data/$d/_work/swf.xml ] || cp data/rb4f/_work/swf.xml data/$d/_work/; done
python3 tools/assets/build_assets.py $SWF data/rb4f_intro --zoom 1.5 --placed-scale --upscale 4 --morph-max 24 --no-levels --no-sounds \
	--classes - --roots _-Ju._-AZ &
python3 tools/assets/build_assets.py $SWF data/rb4f_end --zoom 1.5 --placed-scale --upscale 4 --morph-max 24 --no-levels --no-sounds \
	--classes - --roots _-Ju._-Ce &
wait
# the launcher's card and the level select, from the main menu and the SelectLevel frame
python3 tools/launcher/make_rb4_card.py $SWF data/rb4f/_work data/launcher
python3 tools/launcher/make_rb4_select.py $SWF data/rb4f/_work data/launcher
