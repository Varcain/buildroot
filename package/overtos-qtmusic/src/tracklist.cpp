// SPDX-License-Identifier: MIT
#include "tracklist.h"

#include "assets.h"
#include "tracks.h"

#include <QMouseEvent>
#include <QPainter>
#include <QScroller>

namespace {
constexpr int rowHeight = 60, contentHeight = trackCount * rowHeight;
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
	QScroller::grabGesture(this, QScroller::LeftMouseButtonGesture);
}

// The demo scrolls the playing track into view.
void TrackList::setCurrent(int track)
{
	current = track;
	QScroller::scroller(this)->ensureVisible(QRectF(0, track * rowHeight, width(), rowHeight), 0, 0);
	update();
}

bool TrackList::event(QEvent *e)
{
	if (e->type() == QEvent::ScrollPrepare) {
		auto *prepare = static_cast<QScrollPrepareEvent *>(e);
		prepare->setViewportSize(size());
		prepare->setContentPosRange(QRectF(0, 0, 0, contentHeight - height()));
		prepare->setContentPos(QPointF(0, offset));
		prepare->accept();
		return true;
	}
	if (e->type() == QEvent::Scroll) {
		auto *scroll = static_cast<QScrollEvent *>(e);
		offset = qRound(scroll->contentPos().y() + scroll->overshootDistance().y());
		update();
		return true;
	}
	return QWidget::event(e);
}

int TrackList::rowAt(QPoint pos) const
{
	int row = (pos.y() + offset) / rowHeight;
	return row < activeTrackCount ? row : -1;
}

void TrackList::mousePressEvent(QMouseEvent *event)
{
	pressed = rowAt(event->pos());
	update();
}

// A tap on one of the first three tracks plays it; the rest are disabled.
void TrackList::mouseReleaseEvent(QMouseEvent *event)
{
	if (pressed >= 0 && pressed == rowAt(event->pos()))
		emit clicked(pressed);
	pressed = -1;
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
		if (i == current || i == pressed)
			p.fillRect(0, y, width(), rowHeight, rowChecked);
		p.drawImage(0, y, i == current ? pause : play);
		// Disabled rows dim their text; the demo's icon stays opaque.
		p.setOpacity(i < activeTrackCount ? 1.0 : 0.4);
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
	// The scrollbar: 4 px wide, 4 px from the right edge, as long as the view
	// is a share of the list.
	int length = height() * height() / contentHeight;
	int top = offset * (height() - length) / (contentHeight - height());
	p.setRenderHint(QPainter::Antialiasing);
	p.setPen(Qt::NoPen);
	p.setBrush(QColor(0xee, 0xee, 0xee));
	p.drawRoundedRect(QRectF(472, top, 4, length), 2, 2);
}
