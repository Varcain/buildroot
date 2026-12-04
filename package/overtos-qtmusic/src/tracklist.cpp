// SPDX-License-Identifier: MIT
#include "tracklist.h"

#include "assets.h"
#include "tracks.h"

#include <QPainter>

namespace {
constexpr int rowHeight = 60;
const QColor rowChecked(0x4c, 0x49, 0x65);
const QColor artistColor(0xb1, 0xb0, 0xbe);
} // namespace

TrackList::TrackList(const QString &family, QWidget *parent) : QWidget(parent)
{
	small.setFamily(family);
	small.setPixelSize(12);
	large.setFamily(family);
	large.setPixelSize(16);
	setGeometry(0, 20, 480, 252);
}

void TrackList::setCurrent(int track)
{
	current = track;
	update();
}

void TrackList::paintEvent(QPaintEvent *)
{
	static const QImage play = LV_IMAGE(btn_list_play), pause = LV_IMAGE(btn_list_pause);
	static const QImage border = LV_IMAGE(list_border);
	QPainter p(this);
	// Each row is a grid: icon | title over artist | time, with 20 px of
	// right padding; its 22 + 17 px of text rows are centered.
	for (int i = 0; i < trackCount; i++) {
		int y = i * rowHeight - offset;
		if (y + rowHeight <= 0 || y >= height())
			continue;
		const Track &t = tracks[i];
		if (i == current)
			p.fillRect(0, y, width(), rowHeight, rowChecked);
		p.setOpacity(i < activeTrackCount ? 1.0 : 0.4);
		p.drawImage(0, y, i == current ? pause : play);
		p.setFont(large);
		p.setPen(Qt::white);
		p.drawText(58, y + 12 + 15, t.title);
		QString time = trackTime(t.seconds);
		p.drawText(460 - QFontMetrics(large).horizontalAdvance(time), y + 20 + 15, time);
		p.setFont(small);
		p.setPen(artistColor);
		p.drawText(58, y + 33 + 12, t.artist);
		p.setOpacity(1.0);
		// The border image, tiled 120 % as wide as the row and centered.
		for (int x = -46; x < width(); x += border.width())
			p.drawImage(x, y + rowHeight - border.height(), border);
	}
}
