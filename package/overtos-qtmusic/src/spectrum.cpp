// SPDX-License-Identifier: MIT
//
// Ported from LVGL's demos/music/lv_demo_music_main.c (spectrum_draw_event_cb
// and spectrum_anim_cb), with its integer arithmetic, so the bars move as in
// the demo.
#include "spectrum.h"

#include <QPainter>
#include <cstdint>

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
constexpr QRgb color1 = 0xffe9dbfc, color2 = 0xff6f8af6, color3 = 0xffffffff;

// Quarter-wave sine table: round(sin(deg) * 32767) for 0..90 degrees.
static constexpr int16_t sinTable[91] = {
	0,     572,   1144,  1715,  2286,  2856,  3425,  3993,  4560,  5126,  5690,  6252,  6813,
	7371,  7927,  8481,  9032,  9580,  10126, 10668, 11207, 11743, 12275, 12803, 13328, 13848,
	14364, 14876, 15383, 15886, 16384, 16876, 17364, 17846, 18323, 18794, 19260, 19720, 20173,
	20621, 21062, 21497, 21925, 22347, 22762, 23170, 23571, 23964, 24351, 24730, 25101, 25465,
	25821, 26169, 26509, 26841, 27165, 27481, 27788, 28087, 28377, 28659, 28932, 29196, 29451,
	29697, 29934, 30162, 30381, 30591, 30791, 30982, 31163, 31335, 31498, 31650, 31794, 31927,
	32051, 32165, 32269, 32364, 32448, 32523, 32587, 32642, 32687, 32722, 32747, 32762, 32767,
};

// LVGL's sine table holds round(sin * 32767); cosine is sine + 90 degrees.
int lvSin(int deg)
{
	deg %= 360;
	if (deg < 0)
		deg += 360;
	if (deg <= 90)
		return sinTable[deg];
	if (deg <= 180)
		return sinTable[180 - deg];
	if (deg <= 270)
		return -sinTable[deg - 180];
	return -sinTable[360 - deg];
}
int getCos(int deg, int a) { return (lvSin(deg + 90) * a + 16384) >> 15; }
int getSin(int deg, int a) { return (lvSin(deg) * a + 16384) >> 15; }

// lv_color_mix(): c1 weighted by mix / 255.
QRgb mix(QRgb c1, QRgb c2, unsigned m)
{
	auto ch = [m](int a, int b) { return int(((a * m + b * (255 - m)) * 0x8081u) >> 23); };
	return qRgb(ch(qRed(c1), qRed(c2)), ch(qGreen(c1), qGreen(c2)), ch(qBlue(c1), qBlue(c2)));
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
	frame = 0;
	updateRadii();
}

void Spectrum::setFrame(int f)
{
	frame = f;
	if (f != 0 && data) {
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
	updateRadii();
}

int Spectrum::bass() const { return data ? data[frame][0] : 0; }

void Spectrum::updateRadii()
{
	unsigned r[barCount];
	for (unsigned &x : r)
		x = restRadius;
	// Each band adds bars of cosine shape around its main bar.
	static const int bandWidth[4] = {20, 8, 4, 2};
	for (int s = 0; s < 4 && data; s++) {
		unsigned ampl = data[frame][s];
		for (int f = 0; f < bandWidth[s]; f++) {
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
	unsigned maxR = 0;
	for (int i = 0; i < barCount; i++) {
		unsigned j = (i + barRot + rnd[barOfs % 10]) % barCount;
		unsigned k = (i + barRot + rnd[(barOfs + 1) % 10]) % barCount;
		unsigned v = (r[k] * animv + r[j] * (amax - animv)) / amax;
		cachedRadii[i] = v;
		if (v > maxR)
			maxR = v;
	}
	cachedMaxR = int(maxR);
}

void Spectrum::paint(QPainter &p, QPoint c, int innerRadius) const
{
	p.save();
	p.setPen(Qt::NoPen);
	QRgb curRgb = 0;
	bool hasBrush = false;
	bool curAa = p.testRenderHint(QPainter::Antialiasing);
	for (int i = 0; i < barCount; i++) {
		unsigned vi = intro ? unsigned(restRadius + intro[i]) : cachedRadii[i];
		int r = int(vi);
		if (innerRadius > 0 && r <= innerRadius)
			continue;
		QRgb rgb;
		if (vi < color1Stop)
			rgb = color1;
		else if (vi > color3Stop)
			rgb = color3;
		else if (vi > color2Stop)
			rgb = mix(color3, color2, (vi - color2Stop) * 255 / (color3Stop - color2Stop));
		else
			rgb = mix(color2, color1, (vi - color1Stop) * 255 / (color2Stop - color1Stop));
		if (!hasBrush || rgb != curRgb) {
			p.setBrush(QColor(rgb));
			curRgb = rgb;
			hasBrush = true;
		}
		// Smooth edges, except for near-white bars: on the white panel Qt's
		// RGB565 blending would outline them.
		bool aa = qMin(qRed(rgb), qMin(qGreen(rgb), qBlue(rgb))) < 0xe0;
		if (aa != curAa) {
			p.setRenderHint(QPainter::Antialiasing, aa);
			curAa = aa;
		}
		// A thin wedge from the center (or innerRadius), one degree inside each edge.
		int a = i * degStep + 90 + 1, b = a + degStep - 2;
		int ax = getCos(a, r), ay = getSin(a, r);
		int bx = getCos(b, r), by = getSin(b, r);
		if (innerRadius > 0) {
			int iax = getCos(a, innerRadius), iay = getSin(a, innerRadius);
			int ibx = getCos(b, innerRadius), iby = getSin(b, innerRadius);
			QPoint left[4] = {c + QPoint(ax, ay), c + QPoint(bx, by),
					  c + QPoint(ibx, iby), c + QPoint(iax, iay)};
			QPoint right[4] = {c + QPoint(-ax, ay), c + QPoint(-bx, by),
					   c + QPoint(-ibx, iby), c + QPoint(-iax, iay)};
			p.drawConvexPolygon(left, 4);
			p.drawConvexPolygon(right, 4);
		} else {
			QPoint left[3] = {c + QPoint(ax, ay), c + QPoint(bx, by), c};
			QPoint right[3] = {c + QPoint(-ax, ay), c + QPoint(-bx, by), c};
			p.drawConvexPolygon(left, 3);
			p.drawConvexPolygon(right, 3);
		}
	}
	p.restore();
}

QRect Spectrum::bounds(QPoint c) const
{
	int maxR = cachedMaxR;
	if (intro) {
		maxR = 0;
		for (int i = 0; i < barCount; i++) {
			int v = restRadius + intro[i];
			if (v > maxR)
				maxR = v;
		}
	}
	int r = maxR + 2;
	return QRect(c - QPoint(r, r), QSize(2 * r + 1, 2 * r + 1));
}
