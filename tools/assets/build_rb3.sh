#!/bin/sh
# Red Ball 3's data (JPEXS at $JPEXS_DIR, default /tmp/claude-0/jpexs/dist), in three libraries so that the Xbox holds
# one at a time: data/rb3 (the levels, the background, what the code creates), data/rb3_intro and data/rb3_end (the
# comics at the start and at the end: their own pages, loaded while they play).
# The stage (630x420) is drawn 720/420 = 1.71 times bigger: zoom 1.72 is a pixel per pixel. The big level art (the
# ground, past 400 px) is baked at 1.3, the comics' at 1.25 and their shape tweens at 10 of their steps each;
# the end's spotlights (the dark around a circle of light, 1700 px) at 0.35: soft, they lose nothing.
# Containers: the long animations that only move their parts (the sun, the volcano, the fight, the water pipe, the
# splash, the 3-2-1-go, the magnet, the cage, the killer saw...) rather than a picture per frame.
set -e
cd "$(dirname "$0")/../.."
SWF=source/rb3/Red_Ball_3_-_Tournament_Edition.swf
# the teeth of the red and pink balls' mouths (player, pink ball, comics, title) are dark red in the SWF: drawn white
T=990000:ffffff
export RENDER_RECOLOR=303:$T,1034:$T,1376:$T,1399:$T,1995:$T,2032:$T,2153:$T
# and the red ball's face in the health bar is a small picture (bitmap 1026): replaced by one with white teeth
export RENDER_BITMAP="1026=$PWD/source/rb3/hud_face_red.png"
for d in rb3_intro rb3_end; do mkdir -p data/$d/_work; [ -f data/$d/_work/swf.xml ] || cp data/rb3/_work/swf.xml data/$d/_work/ 2>/dev/null || true; done
[ -n "$COMICS_ONLY" ] || python3 tools/assets/build_assets.py $SWF data/rb3 --zoom 1.72 --placed-scale --big 400=1.3 --fit-page --morph-max 12 \
	--classes Background_1,Background_2,Background_3,Net,Spring,Splash,redball3_fla.Motion_6 \
	--containers 6,20,1120,735,54,1254,1110,1093,1237,930,981,1028 \
	--stream LoopGame,LoopIntro,LoopComicsStart,LoopComicsEnd,LoopHelp,LoopBattle &
python3 tools/assets/build_assets.py $SWF data/rb3_intro --zoom 1.25 --upscale 6 --placed-scale --fit-page --morph-max 10 --no-levels --no-sounds \
	--classes - --roots redball3_fla.animationstart_343 &
python3 tools/assets/build_assets.py $SWF data/rb3_end --zoom 1.25 --upscale 6 --placed-scale --fit-page --morph-max 10 --no-levels --no-sounds \
	--classes - --roots redball3_fla.animationfinish_456 \
	--zoom-of 2107=0.35,2111=0.35,2112=0.35,2114=0.35,2115=0.35,2116=0.35,2142=0.35 &
wait
python3 tools/launcher/make_rb3_select.py $SWF data/rb3/_work data/launcher
python3 tools/launcher/make_rb3_card.py $SWF data/rb3/_work data/launcher
python3 tools/launcher/make_splash.py $SWF data/rb3/_work data/launcher
