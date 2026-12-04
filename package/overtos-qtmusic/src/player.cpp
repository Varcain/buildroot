// SPDX-License-Identifier: MIT
#include "player.h"

#include "assets.h"
#include "tracks.h"

#include <QPainter>

// Positions as LVGL lays out the demo's landscape grid on the 480x312 panel:
// the default theme's 12 px gaps make both columns 234 px wide and leave no
// room for the spacer rows, so the boxes are spread 6 px apart.
namespace {
constexpr int panelWidth = 480, panelHeight = 312, columnWidth = 234;
constexpr int titleY = 32, iconsY = 101, ctrlY = 137, handleY = 249;
constexpr QPoint albumPos(275, 66);
// Montserrat 12 and 16 as LVGL draws them: line height 15 and 18, baseline
// 3 px above the bottom of the line.
constexpr int smallAscent = 12, largeAscent = 15, largeLine = 18;

const QColor textDark(0x50, 0x4d, 0x6d);
const QColor textLight(0x8a, 0x86, 0xb8);

// A cover premultiplied for fast drawing: only the shown ones are in RAM.
QImage coverImage(int track)
{
	static const lv_image_dsc_t *const covers[] = {
		&img_lv_demo_music_cover_1, &img_lv_demo_music_cover_2, &img_lv_demo_music_cover_3};
	return lvImage(*covers[track]).convertToFormat(QImage::Format_ARGB32_Premultiplied);
}
} // namespace

Player::Player(const QString &family, QWidget *parent) : QWidget(parent)
{
	small.setFamily(family);
	small.setPixelSize(12);
	large.setFamily(family);
	large.setPixelSize(16);
	setGeometry(0, -20, panelWidth, panelHeight);
	cover = coverImage(track);
}

void Player::drawText(QPainter &p, const QFont &font, QColor color, int x, int baseline,
		      const QString &text)
{
	p.setFont(font);
	p.setPen(color);
	p.drawText(x, baseline, text);
}

void Player::drawCentered(QPainter &p, const QFont &font, QColor color, int left, int span,
			  int baseline, const QString &text)
{
	int w = QFontMetrics(font).horizontalAdvance(text);
	drawText(p, font, color, left + (span - w) / 2, baseline, text);
}

void Player::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.fillRect(rect(), Qt::white);

	// Waves, tiled from the left edge, and the panel's rounded bottom corners.
	static const QImage waveTop = LV_IMAGE(wave_top, true);
	static const QImage waveBottom = LV_IMAGE(wave_bottom, true);
	for (int x = 0; x < panelWidth; x += waveTop.width()) {
		p.drawImage(x, 0, waveTop);
		p.drawImage(x, panelHeight - waveBottom.height(), waveBottom);
	}
	p.drawImage(0, panelHeight - 18, LV_IMAGE(corner_left));
	p.drawImage(panelWidth - 18, panelHeight - 18, LV_IMAGE(corner_right));

	// Title box: title, artist and genre, centered in the left column.
	const Track &t = tracks[track];
	drawCentered(p, large, textDark, 0, columnWidth, titleY + largeAscent, t.title);
	drawCentered(p, small, textDark, 0, columnWidth, titleY + largeLine * 3 / 2 + smallAscent,
		     t.artist);
	drawCentered(p, small, textLight, 0, columnWidth,
		     titleY + largeLine * 3 / 2 + 15 + smallAscent, t.genre);

	// Icon box: four icons spaced evenly.
	static const QImage icons[] = {LV_IMAGE(icon_1, true), LV_IMAGE(icon_2, true),
				       LV_IMAGE(icon_3, true), LV_IMAGE(icon_4, true)};
	for (int i = 0; i < 4; i++)
		p.drawImage(27 + i * 51, iconsY, icons[i]);

	// Control box: a 7-column grid of 19, 28, 47, 47, 47, 28 and 18 px.
	p.drawImage(19, ctrlY + 26, LV_IMAGE(btn_rnd));
	p.drawImage(192, ctrlY + 26, LV_IMAGE(btn_loop));
	p.drawImage(40, ctrlY + 7, LV_IMAGE(btn_prev));
	p.drawImage(78, ctrlY, playing ? LV_IMAGE(btn_pause) : LV_IMAGE(btn_play));
	p.drawImage(134, ctrlY + 7, LV_IMAGE(btn_next));

	// Slider: a 3 px track with a blue-to-violet indicator and a knob image.
	QRect slider(19, ctrlY + 83, 169, 3);
	p.setRenderHint(QPainter::Antialiasing);
	p.setPen(Qt::NoPen);
	p.setBrush(QColor(0xcc, 0xea, 0xf5));
	p.drawRoundedRect(slider, 1.5, 1.5);
	int knobX = slider.left() + slider.width() * seconds / t.seconds;
	QLinearGradient grad(slider.left(), 0, knobX, 0);
	grad.setColorAt(0, QColor(0x56, 0x9a, 0xf8));
	grad.setColorAt(1, QColor(0xa6, 0x66, 0xf1));
	p.setBrush(grad);
	p.drawRoundedRect(QRect(slider.left(), slider.top(), knobX - slider.left(), 3), 1.5, 1.5);
	p.setRenderHint(QPainter::Antialiasing, false);
	static const QImage knob = LV_IMAGE(slider_knob);
	p.drawImage(knobX - knob.width() / 2 - 1, slider.center().y() - knob.height() / 2, knob);
	QString time = trackTime(seconds);
	drawText(p, small, textLight, 216 - QFontMetrics(small).horizontalAdvance(time),
		 ctrlY + 77 + smallAscent, time);

	// The album cover, centered in the right column.
	p.drawImage(albumPos, cover);

	// Handle to the track list.
	drawCentered(p, small, textLight, 0, panelWidth, handleY + smallAscent, "ALL TRACKS");
	p.setRenderHint(QPainter::Antialiasing);
	p.setBrush(textLight);
	p.drawRoundedRect(QRectF(230, handleY + 23, 20, 2), 1, 1);
}
