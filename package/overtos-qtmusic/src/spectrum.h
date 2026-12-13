// SPDX-License-Identifier: MIT
//
// The demo's spectrum visualizer: 20 bars around the album, mirrored left
// and right, driven by four bands (bass, bass-mid, mid, mid-treble) of a
// precomputed spectrum of each track at 30 frames per second.
#pragma once

#include <QPoint>
#include <QRect>

class QPainter;

class Spectrum {
public:
	static constexpr int barCount = 20;
	static constexpr int restRadius = 82;

	void setTrack(int track);
	int length() const { return frames; }
	// Advance to a frame of the playing track (frame 0 when paused).
	void setFrame(int frame);
	int bass() const;
	// During the intro each bar has its own radius above the rest radius.
	void setIntro(const int *offsets) { intro = offsets; }
	// The demo's table of pseudo-random numbers.
	static unsigned random(int i);

	void paint(QPainter &p, QPoint center, int innerRadius = 0) const;
	// The area the bars of the current frame cover.
	QRect bounds(QPoint center) const;

private:
	void updateRadii();

	const unsigned short (*data)[4] = nullptr;
	int frames = 0;
	int frame = 0;
	unsigned barOfs = 0, barRot = 0;
	int bassCount = 0, lastBass = -1000;
	const int *intro = nullptr;
	unsigned cachedRadii[barCount] = {};
	int cachedMaxR = restRadius;
};
