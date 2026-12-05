#!/bin/sh
# Red Ball 2's data: data/rb2 from source/rb2's SWF (JPEXS at $JPEXS_DIR, default /tmp/claude-0/jpexs/dist).
# 385 and 592 (the rising water of levels 8 and 14) are placed piece by piece: their mask is drawn by the code
# 213, 231, 459, 548, 556 (the flags) too: their cloth (210, 229) waves on its own timeline while the flag is stopped
set -e
cd "$(dirname "$0")/../.."
python3 tools/assets/build_assets.py source/rb2/Red_Ball_2_-_Tournament_Edition.swf data/rb2 --zoom 2 --placed-scale \
	--classes Player,PlayerCrown,PlayerLight,Bullet,DieAnimation,WaterSpray,ToxicSpray,Background,HelpText,Dark,StarCollect,Star,WaterWave,PreGameComics,AfterGameComics,AfterBonusLevelsComics,BlueBall,Flag,FlagDis,FlagShip,Pin,Pin10,EmbedClip \
	--containers 213,231,385,459,483,548,556,592,863,883,895 --zoom-of 830=1.4,835=1.4,840=1.4,848=1.4,853=1.4,857=1.4,872=1.4,877=1.4,881=1.4,894=1.4 \
	--split-text 830,835,840,848,853,857,872,877,881,894 --stream Loop1,Loop2,Loop3,Loop4
# the launcher's copy of its level select
python3 tools/launcher/make_rb2_select.py source/rb2/Red_Ball_2_-_Tournament_Edition.swf data/rb2/_work data/launcher
# the comics' texts (the pages are baked without them: --split-text), translated in their balloons, and the comics' font (GROBOLD, its accents composed)
python3 tools/rb2/comic_texts.py data/rb2/_work/swf.xml data/rb2
python3 tools/assets/make_comic_font.py source/fonts/GROBOLD_rb2.ttf 48 data/rb2/textfont
# the launcher's Red Ball 2 card, its balloon translated
python3 tools/launcher/make_rb2_card.py data
