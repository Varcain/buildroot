# qtmusic, built by Buildroot's overtos-qtmusic package, which copies the
# LVGL music demo's image and spectrum files into assets/ first.
QT += widgets
TARGET = qtmusic
CONFIG -= debug_and_release
DEFINES += QTMUSIC_DATADIR=\\\"/usr/share/qtmusic\\\"
INCLUDEPATH += assets

HEADERS += assets.h lv_demo_music.h lvanim.h player.h spectrum.h tracklist.h tracks.h
SOURCES += main.cpp player.cpp spectrum.cpp tracklist.cpp

IMAGES = btn_list_pause btn_list_play btn_loop btn_next btn_pause btn_play btn_prev btn_rnd \
	corner_left corner_right cover_1 cover_2 cover_3 icon_1 icon_2 icon_3 icon_4 \
	list_border slider_knob wave_bottom wave_top
for(image, IMAGES): SOURCES += assets/img_lv_demo_music_$${image}.c
