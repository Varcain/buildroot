// SPDX-License-Identifier: MIT
//
// The track list of LVGL's music demo (demos/music/lv_demo_music.c). Only
// the first three tracks have a cover and spectrum data; the rest are
// listed but disabled.
#pragma once

#include <QString>

struct Track {
	const char *title;
	const char *artist;
	const char *genre;
	int seconds;
};

static const Track tracks[] = {
	{"Waiting for true love", "The John Smith Band", "Rock - 1997", 1 * 60 + 14},
	{"Need a Better Future", "My True Name", "Drum'n bass - 2016", 2 * 60 + 26},
	{"Vibrations", "Robotics", "Psy trance - 2020", 1 * 60 + 54},
	{"Why now?", "John Smith", "Metal - 2015", 2 * 60 + 24},
	{"Never Look Back", "My True Name", "Metal - 2015", 2 * 60 + 37},
	{"It happened Yesterday", "Robotics", "Metal - 2015", 3 * 60 + 33},
	{"Feeling so High", "Robotics", "Metal - 2015", 1 * 60 + 56},
	{"Go Deeper", "Unknown artist", "Metal - 2015", 3 * 60 + 31},
	{"Find You There", "Unknown artist", "Metal - 2015", 2 * 60 + 20},
	{"Until the End", "Unknown artist", "Metal - 2015", 2 * 60 + 19},
	{"Unknown", "Unknown artist", "Metal - 2015", 2 * 60 + 20},
	{"Unknown", "Unknown artist", "Metal - 2015", 2 * 60 + 19},
	{"Unknown", "Unknown artist", "Metal - 2015", 2 * 60 + 20},
	{"Unknown", "Unknown artist", "Metal - 2015", 2 * 60 + 19},
};

constexpr int trackCount = int(sizeof(tracks) / sizeof(tracks[0]));
constexpr int activeTrackCount = 3;

inline QString trackTime(int seconds)
{
	return QString("%1:%2").arg(seconds / 60).arg(seconds % 60, 2, 10, QLatin1Char('0'));
}
