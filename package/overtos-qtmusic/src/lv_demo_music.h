/* SPDX-License-Identifier: MIT
 *
 * Stands in for LVGL's demos/music/lv_demo_music.h so that the demo's image
 * files (assets/img_lv_demo_music_*.c, which include "../lv_demo_music.h")
 * compile without LVGL: they need only the image descriptor and the demo's
 * size switches.
 */
#ifndef QTMUSIC_LV_DEMO_MUSIC_H
#define QTMUSIC_LV_DEMO_MUSIC_H

#include <stdint.h>

#define LV_USE_DEMO_MUSIC 1
#define LV_DEMO_MUSIC_LARGE 0
#define LV_COLOR_FORMAT_ARGB8888 0x10

typedef struct {
	struct {
		uint32_t cf, w, h, stride;
	} header;
	uint32_t data_size;
	const uint8_t *data;
} lv_image_dsc_t;

#endif
