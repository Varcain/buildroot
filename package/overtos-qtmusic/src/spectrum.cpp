// SPDX-License-Identifier: MIT
//
// Ported from LVGL's demos/music/lv_demo_music_main.c (spectrum_draw_event_cb
// and spectrum_anim_cb), with its integer arithmetic, so the bars move as in
// the demo.
#include "spectrum.h"

#include <QPainter>
#include <algorithm>
#include <cmath>

#include "spectrum_1.h"
#include "spectrum_2.h"
#include "spectrum_3.h"

namespace {
const unsigned short rnd[30] = {994, 285, 553, 11,  792, 707, 966, 641, 852, 827,
				44,  352, 146, 581, 490, 80,  729, 58,  695, 940,
				724, 561, 124, 653, 27,  292, 557, 506, 382, 199};
constexpr int degStep = 180 / Spectrum::barCount;
constexpr int barsPerBand = Spectrum::barCount / 4;
constexpr unsigned color1Stop = 80, color2Stop = 100, color3Stop = 480 / 3;
constexpr QRgb color1 = 0xe9dbfc, color2 = 0x6f8af6, color3 = 0xffffff;

// LVGL's sine table holds round(sin * 32767); cosine is sine + 90 degrees.
int lvSin(int deg)
{
	deg %= 360;
	if (deg < 0)
		deg += 360;
	return int(std::lround(std::sin(deg * M_PI / 180) * 32767));
}
int getCos(int deg, int a) { return (lvSin(deg + 90) * a + 16384) >> 15; }
int getSin(int deg, int a) { return (lvSin(deg) * a + 16384) >> 15; }

// lv_color_mix(): c1 weighted by mix / 255.
QColor mix(QRgb c1, QRgb c2, unsigned m)
{
	auto ch = [m](int a, int b) { return int(((a * m + b * (255 - m)) * 0x8081u) >> 23); };
	return QColor(ch(qRed(c1), qRed(c2)), ch(qGreen(c1), qGreen(c2)), ch(qBlue(c1), qBlue(c2)));
}
} // namespace

unsigned Spectrum::random(int i) { return rnd[i % 30]; }

void Spectrum::setTrack(int track)
{
	switch (track) {
	case 0:
		data = spectrum_1, frames = int(sizeof(spectrum_1) / sizeof(spectrum_1[0]));
		break;
	case 1:
		data = spectrum_2, frames = int(sizeof(spectrum_2) / sizeof(spectrum_2[0]));
		break;
	default:
		data = spectrum_3, frames = int(sizeof(spectrum_3) / sizeof(spectrum_3[0]));
		break;
	}
}

void Spectrum::setFrame(int f)
{
	frame = f;
	if (f == 0)
		return;
	// A strong bass every other time shifts the bars; quiet moments walk them.
	// The demo's unsigned subtraction is kept.
	if (data[frame][0] > 12 && unsigned(frame) - unsigned(lastBass) > 5u) {
		lastBass = frame;
		if (++bassCount >= 2) {
			bassCount = 0;
			barOfs++;
		}
	}
	if (data[frame][0] < 4)
		barRot++;
}

int Spectrum::bass() const { return data ? data[frame][0] : 0; }

void Spectrum::radii(unsigned *v) const
{
	unsigned r[barCount];
	for (unsigned &x : r)
		x = restRadius;
	// Each band adds bars of cosine shape around its main bar.
	static const int bandWidth[4] = {20, 8, 4, 2};
	for (int s = 0; s < 4 && data; s++) {
		for (int f = 0; f < bandWidth[s]; f++) {
			unsigned ampl = data[frame][s];
			int mod = getCos(f * 360 / bandWidth[s] + 180, 180) + 180;
			int t = barsPerBand * s - bandWidth[s] / 2 + f;
			if (t < 0)
				t += barCount;
			if (t >= barCount)
				t -= barCount;
			r[t] += (ampl * unsigned(mod)) >> 9;
		}
	}
	// The first 20 frames blend from one bar offset to the next.
	const unsigned amax = 20, animv = qMin(unsigned(frame), amax);
	for (int i = 0; i < barCount; i++) {
		unsigned j = (i + barRot + rnd[barOfs % 10]) % barCount;
		unsigned k = (i + barRot + rnd[(barOfs + 1) % 10]) % barCount;
		v[i] = intro ? restRadius + intro[i] : (r[k] * animv + r[j] * (amax - animv)) / amax;
	}
}

void Spectrum::paint(QPainter &p, QPoint c) const
{
	unsigned v[barCount];
	radii(v);
	p.save();
	p.setPen(Qt::NoPen);
	for (int i = 0; i < barCount; i++) {
		QColor color;
		if (v[i] < color1Stop)
			color = QColor(color1);
		else if (v[i] > color3Stop)
			color = QColor(color3);
		else if (v[i] > color2Stop)
			color = mix(color3, color2, (v[i] - color2Stop) * 255 / (color3Stop - color2Stop));
		else
			color = mix(color2, color1, (v[i] - color1Stop) * 255 / (color2Stop - color1Stop));
		p.setBrush(color);
		// Smooth edges, except for near-white bars: on the white panel Qt's
		// RGB565 blending would outline them.
		p.setRenderHint(QPainter::Antialiasing,
				qMin(color.red(), qMin(color.green(), color.blue())) < 0xe0);
		// A thin triangle from the center, one degree inside each edge.
		int a = i * degStep + 90 + 1, b = a + degStep - 2;
		int r = int(v[i]);
		QPoint left[3] = {c + QPoint(getCos(a, r), getSin(a, r)),
				  c + QPoint(getCos(b, r), getSin(b, r)), c};
		QPoint right[3] = {c + QPoint(-getCos(a, r), getSin(a, r)),
				   c + QPoint(-getCos(b, r), getSin(b, r)), c};
		p.drawConvexPolygon(left, 3);
		p.drawConvexPolygon(right, 3);
	}
	p.restore();
}

QRect Spectrum::bounds(QPoint c) const
{
	unsigned v[barCount];
	radii(v);
	int r = int(*std::max_element(v, v + barCount)) + 2;
	return QRect(c - QPoint(r, r), QSize(2 * r + 1, 2 * r + 1));
}
