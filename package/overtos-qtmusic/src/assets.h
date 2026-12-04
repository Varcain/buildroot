// SPDX-License-Identifier: MIT
//
// The LVGL music demo's images, used in place: the pixel arrays stay in the
// program's read-only data (on the target, in execute-in-place flash).
#pragma once

#include <QImage>

extern "C" {
#include "lv_demo_music.h"

#define QTMUSIC_IMAGE(name) extern const lv_image_dsc_t img_lv_demo_music_##name;
QTMUSIC_IMAGE(btn_list_pause)
QTMUSIC_IMAGE(btn_list_play)
QTMUSIC_IMAGE(btn_loop)
QTMUSIC_IMAGE(btn_next)
QTMUSIC_IMAGE(btn_pause)
QTMUSIC_IMAGE(btn_play)
QTMUSIC_IMAGE(btn_prev)
QTMUSIC_IMAGE(btn_rnd)
QTMUSIC_IMAGE(corner_left)
QTMUSIC_IMAGE(corner_right)
QTMUSIC_IMAGE(cover_1)
QTMUSIC_IMAGE(cover_2)
QTMUSIC_IMAGE(cover_3)
QTMUSIC_IMAGE(icon_1)
QTMUSIC_IMAGE(icon_2)
QTMUSIC_IMAGE(icon_3)
QTMUSIC_IMAGE(icon_4)
QTMUSIC_IMAGE(list_border)
QTMUSIC_IMAGE(slider_knob)
QTMUSIC_IMAGE(wave_bottom)
QTMUSIC_IMAGE(wave_top)
#undef QTMUSIC_IMAGE
}

// LVGL's ARGB8888 is B, G, R, A in memory: QImage's ARGB32 on little endian.
// Opaque images are viewed as RGB32, which Qt draws without blending.
inline QImage lvImage(const lv_image_dsc_t &dsc, bool opaque = false)
{
	return QImage(dsc.data, int(dsc.header.w), int(dsc.header.h), int(dsc.header.stride),
		      opaque ? QImage::Format_RGB32 : QImage::Format_ARGB32);
}

#define LV_IMAGE(name, ...) lvImage(img_lv_demo_music_##name, ##__VA_ARGS__)
