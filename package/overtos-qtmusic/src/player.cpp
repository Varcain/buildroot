// SPDX-License-Identifier: MIT
#include "player.h"

#include "assets.h"
#include "lvanim.h"
#include "tracks.h"

#include <QFontMetrics>
#include <QFontMetricsF>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QRegion>
#include <cmath>
#include <cstring>
#include <utility>

// Positions as LVGL lays out the demo's landscape grid on the 480x312 panel:
// the default theme's 12 px gaps make both columns 234 px wide and leave no
// room for the spacer rows, so the boxes are spread 6 px apart.
namespace {
constexpr int panelWidth = 480, panelHeight = 312, columnWidth = 234;
constexpr int titleY = 32, iconsY = 101, ctrlY = 137, handleY = 249;
// The cover is centered in the 234x250 spectrum box of the right column.
// Each 176x175 cover has a 16 px empty margin around its 144x144 art and is
// opaque past radius 70 px around spectrumCenter.
constexpr QPoint albumPos(275, 66), albumPivot(363, 153), spectrumCenter(363, 154);
constexpr QRect coverCrop(16, 16, 144, 144);
constexpr QPoint albumDrawPos = albumPos + coverCrop.topLeft();
constexpr int spectrumInnerRadius = 66;
const QRect prevRect(40, ctrlY + 7, 62, 62), playRect(78, ctrlY, 79, 77),
	nextRect(134, ctrlY + 7, 62, 62), ctrlRect(19, ctrlY, 197, 77),
	albumRect(275, 66, 176, 175), timeArea(0, ctrlY + 60, 220, 43),
	handlePill(229, handleY + 22, 23, 5);
// Montserrat 12 and 16 as LVGL draws them: line height 15 and 18, baseline
// 3 px above the bottom of the line.
constexpr int smallAscent = 12, largeAscent = 15, largeLine = 18;
// The demo's spectrum runs at 30 frames per second; LVGL redraws every 33 ms.
constexpr int framesPerSecond = 30, refreshMs = 33;
// LVGL's gesture and scroll thresholds.
constexpr int swipeDistance = 50, dragDistance = 10;
// Scrolled up by this much, the panel shows only its bottom 20 px above the
// track list. LVGL animates scrolls at half the screen height per second,
// in 200 to 400 ms.
constexpr int listScroll = 272, scrollSpeed = 136;

const QColor textDark(0x50, 0x4d, 0x6d);
const QColor textLight(0x8a, 0x86, 0xb8);

const lv_image_dsc_t &coverDsc(int track)
{
	static const lv_image_dsc_t *const covers[] = {
		&img_lv_demo_music_cover_1, &img_lv_demo_music_cover_2, &img_lv_demo_music_cover_3};
	return *covers[track];
}
} // namespace

Player::Player(const QString &family, QWidget *parent) : QWidget(parent)
{
	small.setFamily(family);
	small.setPixelSize(12);
	large.setFamily(family);
	large.setPixelSize(16);
	setGeometry(0, -20, panelWidth, panelHeight);
	setAttribute(Qt::WA_OpaquePaintEvent);
	updateTrackLabels();
	updateTimeLabel();
	prepareCentered(handleLabel, small, 0, panelWidth, handleY + smallAscent, "ALL TRACKS");
	loadActiveCover(track);
	spectrum.setTrack(track);
	frameTimer.setInterval(refreshMs);
	connect(&frameTimer, &QTimer::timeout, this, &Player::tick);
	startIntro();
}

// The demo's lv_demo_music_play(): load a track and play it.
void Player::play(int id)
{
	load(id);
	resume();
}

void Player::next(bool forward)
{
	int id = (track + (forward ? 1 : activeTrackCount - 1)) % activeTrackCount;
	if (playing)
		play(id);
	else
		load(id);
}

void Player::resume()
{
	playing = true;
	clock.start();
	frameTimer.start();
	update(playRect);
}

void Player::pause()
{
	if (playing)
		pausedElapsedMs += clock.elapsed();
	playing = false;
	spectrum.setFrame(0);
	frameTimer.stop();
	update();
}

// The spectrum animation: one frame every 33 ms, the track's next at the end.
void Player::tick()
{
	qint64 elapsedMs = pausedElapsedMs + clock.elapsed();
	int frame = int(elapsedMs * framesPerSecond / 1000);
	if (frame >= spectrum.length() - 1) {
		next(true);
		return;
	}
	QRect before = spectrum.bounds(spectrumCenter);
	QRect prevAlbum = albumBounds(album);
	spectrum.setFrame(frame);
	QRect dirty = before | spectrum.bounds(spectrumCenter) | prevAlbum | albumBounds(album);
	int newSeconds = int(elapsedMs / 1000);
	if (newSeconds != seconds) {
		seconds = newSeconds;
		updateTimeLabel();
		update(QRegion(dirty) + timeArea);
		return;
	}
	update(dirty);
}

void Player::animate(qreal *value, qreal from, qreal to, int ms, int delay,
		     const QEasingCurve &curve, const Album *target)
{
	*value = from;
	auto *anim = new QVariantAnimation(this);
	if (target)
		anim->setObjectName("album");
	anim->setStartValue(from);
	anim->setEndValue(to);
	anim->setDuration(ms);
	anim->setEasingCurve(curve);
	connect(anim, &QVariantAnimation::valueChanged, this, [this, value, target](const QVariant &v) {
		if (!target) {
			*value = v.toReal();
			update();
			return;
		}
		QRect prev = albumBounds(*target);
		*value = v.toReal();
		update(prev | albumBounds(*target));
	});
	if (delay)
		QTimer::singleShot(delay, anim, [anim] { anim->start(QAbstractAnimation::DeleteWhenStopped); });
	else
		anim->start(QAbstractAnimation::DeleteWhenStopped);
}

// The demo's intro: a title for two seconds, then the bars burst out and
// bounce in around the cover, which grows in while the boxes fade in. LVGL
// shows its logo beside the title; this one shows the title alone.
void Player::startIntro()
{
	constexpr int introMs = 2000;
	contentOpacity = 0;
	spectrumShown = false;
	for (int &offset : introOffsets)
		offset = 240;
	spectrum.setIntro(introOffsets);
	QTimer::singleShot(introMs, this, [this] {
		spectrumShown = true;
		update();
	});
	animate(&titleOpacity, 1, 0, 500, introMs, QEasingCurve::Linear);
	for (int i = 0; i < Spectrum::barCount; i++) {
		auto *bar = new QVariantAnimation(this);
		bar->setStartValue(240);
		bar->setEndValue(0);
		bar->setDuration(2500 + int(Spectrum::random(i) % 500));
		bar->setEasingCurve(lvanim::bounce());
		connect(bar, &QVariantAnimation::valueChanged, this, [this, i](const QVariant &v) {
			introOffsets[i] = v.toInt();
			update();
		});
		QTimer::singleShot(introMs - 200 + int(Spectrum::random(i) % 200), bar,
				   [bar] { bar->start(QAbstractAnimation::DeleteWhenStopped); });
	}
	animate(&contentOpacity, 0, 1, 1000, introMs + 1000, QEasingCurve::Linear);
	albumAnimating = true;
	animate(&album.opacity, 0, 1, 800, introMs + 1000, QEasingCurve::Linear, &album);
	animate(&album.scale, 1 / 256.0, 1, 1000, introMs + 1000, lvanim::easeOut(), &album);
	QTimer::singleShot(introMs + 2000, this, [this] { albumAnimating = false; });
	QTimer::singleShot(introMs + 3000, this, [this] {
		spectrum.setIntro(nullptr);
		update();
	});
}

// The demo's track_load(): the cover slides out, shrinks and fades; the new
// one grows in with an overshoot.
void Player::load(int id)
{
	seconds = 0;
	pausedElapsedMs = 0;
	updateTimeLabel();
	clock.start();
	update(timeArea);
	if (id == track)
		return;
	bool forward = (track + 1) % activeTrackCount == id;
	track = id;
	updateTrackLabels();
	emit trackChanged(track);
	for (QVariantAnimation *a : findChildren<QVariantAnimation *>("album"))
		delete a;
	QRect oldCovers = albumBounds(album);
	if (hasLeaving)
		oldCovers |= albumBounds(leaving);
	// Drop the previous leaving.image ref before swapping so activeCover
	// has refcount 1 in loadActiveCover() and never detaches.
	leaving = album;
	std::swap(activeCover, leavingCover);
	hasLeaving = true;
	animate(&leaving.opacity, leaving.opacity, 0, 500, 0, QEasingCurve::Linear, &leaving);
	animate(&leaving.dx, 0, forward ? -panelWidth / 7 : panelWidth / 7, 500, 0, lvanim::easeOut(),
		&leaving);
	animate(&leaving.scale, 1, 0.5, 500, 0, QEasingCurve::Linear, &leaving);
	int gen = ++generation;
	QTimer::singleShot(500, this, [this, gen] {
		if (hasLeaving && gen == generation) {
			hasLeaving = false;
			update(albumBounds(leaving));
		}
	});

	album = Album();
	loadActiveCover(track);
	QRect oldSpectrum = spectrum.bounds(spectrumCenter);
	spectrum.setTrack(track);
	update(oldSpectrum | spectrum.bounds(spectrumCenter) | oldCovers);
	albumAnimating = true;
	animate(&album.scale, 0.25, 1, 500, 100, lvanim::overshoot(), &album);
	animate(&album.opacity, 0, 1, 500, 100, QEasingCurve::Linear, &album);
	QTimer::singleShot(600, this, [this, gen] { albumAnimating = albumAnimating && gen != generation; });
	update(QRect(0, 0, columnWidth, ctrlY));
}

void Player::prepareLabel(Label &label, const QFont &font, int x, int w, int baseline,
			  const QString &text) const
{
	label.text.setTextFormat(Qt::PlainText);
	label.text.setText(text);
	label.pos = QPointF(x, baseline - QFontMetricsF(font).ascent());
	label.bounds = QRect(x - 2, int(std::floor(label.pos.y())) - 1, w + 4,
			     QFontMetrics(font).height() + 2);
}

void Player::prepareCentered(Label &label, const QFont &font, int left, int span, int baseline,
			     const QString &text) const
{
	int w = QFontMetrics(font).horizontalAdvance(text);
	prepareLabel(label, font, left + (span - w) / 2, w, baseline, text);
}

void Player::drawLabel(QPainter &p, const QFont &font, QColor color, const Label &label) const
{
	p.setFont(font);
	p.setPen(color);
	p.drawStaticText(label.pos, label.text);
}

void Player::updateTrackLabels()
{
	const Track &t = tracks[track];
	prepareCentered(titleLabel, large, 0, columnWidth, titleY + largeAscent, t.title);
	prepareCentered(artistLabel, small, 0, columnWidth, titleY + largeLine * 3 / 2 + smallAscent,
			t.artist);
	prepareCentered(genreLabel, small, 0, columnWidth,
			titleY + largeLine * 3 / 2 + 15 + smallAscent, t.genre);
}

void Player::updateTimeLabel()
{
	QString time = trackTime(seconds);
	int w = QFontMetrics(small).horizontalAdvance(time);
	prepareLabel(timeLabel, small, 216 - w, w, ctrlY + 77 + smallAscent, time);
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

void Player::loadActiveCover(int id)
{
	// Drop our shared reference before writing so activeCover never detaches.
	album.image = QImage();
	if (activeCover.isNull())
		activeCover = QImage(coverCrop.size(), QImage::Format_ARGB32_Premultiplied);
	const lv_image_dsc_t &dsc = coverDsc(id);
	int stride = int(dsc.header.stride);
	uchar *dstBits = activeCover.bits();
	int dstStride = activeCover.bytesPerLine();
	for (int y = 0; y < coverCrop.height(); y++) {
		const uchar *src = dsc.data + (coverCrop.y() + y) * stride + coverCrop.x() * 4;
		auto *dst = reinterpret_cast<QRgb *>(dstBits + y * dstStride);
		for (int x = 0; x < coverCrop.width(); x++) {
			QRgb px;
			std::memcpy(&px, src + x * 4, sizeof(px));
			dst[x] = qPremultiply(px);
		}
	}
	album.image = activeCover;
}

qreal Player::albumScale(const Album &a) const
{
	// While playing, the cover pulses with the bass (LVGL scale 256 + bass).
	if (&a == &album && !albumAnimating && playing)
		return (256 + spectrum.bass()) / 256.0;
	return a.scale;
}

QRect Player::albumBounds(const Album &a) const
{
	qreal scale = albumScale(a);
	QPointF topLeft = albumPivot + QPointF(a.dx, 0) + QPointF(albumDrawPos - albumPivot) * scale;
	QSizeF size = QSizeF(a.image.size()) * scale;
	return QRectF(topLeft, size).toAlignedRect().adjusted(-1, -1, 1, 1);
}

void Player::drawAlbum(QPainter &p, const Album &a) const
{
	if (a.opacity <= 0)
		return;
	qreal scale = albumScale(a);
	if (scale == 1.0 && a.dx == 0 && a.opacity == 1.0) {
		p.drawImage(albumDrawPos, a.image);
		return;
	}
	p.save();
	p.setOpacity(a.opacity);
	p.translate(albumPivot + QPointF(a.dx, 0));
	p.scale(scale, scale);
	p.drawImage(albumDrawPos - albumPivot, a.image);
	p.restore();
}

void Player::paintEvent(QPaintEvent *event)
{
	const QRegion dirty = event->region();
	QPainter p(this);
	p.fillRect(rect(), Qt::white);

	// Waves, tiled from the left edge, and the panel's rounded bottom corners.
	static const QImage waveTop = LV_IMAGE(wave_top, true);
	static const QImage waveBottom = LV_IMAGE(wave_bottom, true);
	if (dirty.intersects(QRect(0, 0, panelWidth, waveTop.height()))) {
		for (int x = 0; x < panelWidth; x += waveTop.width())
			p.drawImage(x, 0, waveTop);
	}
	int waveBottomY = panelHeight - waveBottom.height();
	if (dirty.intersects(QRect(0, waveBottomY, panelWidth, waveBottom.height()))) {
		for (int x = 0; x < panelWidth; x += waveBottom.width())
			p.drawImage(x, waveBottomY, waveBottom);
	}
	if (dirty.intersects(QRect(0, panelHeight - 18, 18, 18)))
		p.drawImage(0, panelHeight - 18, LV_IMAGE(corner_left));
	if (dirty.intersects(QRect(panelWidth - 18, panelHeight - 18, 18, 18)))
		p.drawImage(panelWidth - 18, panelHeight - 18, LV_IMAGE(corner_right));

	if (contentOpacity > 0) {
		p.setOpacity(contentOpacity);

		// Title box: title, artist and genre, centered in the left column.
		if (dirty.intersects(titleLabel.bounds))
			drawLabel(p, large, textDark, titleLabel);
		if (dirty.intersects(artistLabel.bounds))
			drawLabel(p, small, textDark, artistLabel);
		if (dirty.intersects(genreLabel.bounds))
			drawLabel(p, small, textLight, genreLabel);

		// Icon box: four icons spaced evenly.
		static const QImage icons[] = {LV_IMAGE(icon_1, true), LV_IMAGE(icon_2, true),
					       LV_IMAGE(icon_3, true), LV_IMAGE(icon_4, true)};
		const QRect iconsRect(27, iconsY, 3 * 51 + icons[0].width(), icons[0].height());
		if (dirty.intersects(iconsRect)) {
			for (int i = 0; i < 4; i++)
				p.drawImage(27 + i * 51, iconsY, icons[i]);
		}

		// Control box: a 7-column grid of 19, 28, 47, 47, 47, 28 and 18 px.
		if (dirty.intersects(ctrlRect)) {
			p.drawImage(19, ctrlY + 26, LV_IMAGE(btn_rnd));
			p.drawImage(192, ctrlY + 26, LV_IMAGE(btn_loop));
			p.drawImage(prevRect.topLeft(), LV_IMAGE(btn_prev));
			p.drawImage(playRect.topLeft(),
				    playing ? LV_IMAGE(btn_pause) : LV_IMAGE(btn_play));
			p.drawImage(nextRect.topLeft(), LV_IMAGE(btn_next));
		}

		// Slider: a 3 px track with a blue-to-violet indicator and a knob image.
		if (dirty.intersects(timeArea)) {
			const Track &t = tracks[track];
			QRect slider(19, ctrlY + 83, 169, 3);
			p.setRenderHint(QPainter::Antialiasing);
			p.setPen(Qt::NoPen);
			p.setBrush(QColor(0xcc, 0xea, 0xf5));
			p.drawRoundedRect(slider, 1.5, 1.5);
			int knobX = slider.left() +
				    slider.width() * qMin(seconds, t.seconds) / t.seconds;
			// Qt caches a colour table per gradient and painter opacity, so the bar
			// waits for the intro fade to end (its animation ends on exactly 1).
			if (knobX > slider.left() && contentOpacity == 1) {
				QLinearGradient grad(slider.left(), 0, knobX, 0);
				grad.setColorAt(0, QColor(0x56, 0x9a, 0xf8));
				grad.setColorAt(1, QColor(0xa6, 0x66, 0xf1));
				p.setBrush(grad);
				p.drawRoundedRect(
					QRect(slider.left(), slider.top(), knobX - slider.left(), 3),
					1.5, 1.5);
			}
			p.setRenderHint(QPainter::Antialiasing, false);
			static const QImage knob = LV_IMAGE(slider_knob);
			p.drawImage(knobX - knob.width() / 2 - 1,
				    slider.center().y() - knob.height() / 2, knob);
			drawLabel(p, small, textLight, timeLabel);
		}
	}

	// The spectrum over the left column's boxes, the covers over the bars.
	p.setOpacity(1);
	if (spectrumShown && dirty.intersects(spectrum.bounds(spectrumCenter))) {
		int innerRadius = (!albumAnimating && !hasLeaving && album.opacity == 1.0 &&
				   albumScale(album) >= 1.0)
					  ? spectrumInnerRadius
					  : 0;
		spectrum.paint(p, spectrumCenter, innerRadius);
	}
	if (hasLeaving && dirty.intersects(albumBounds(leaving)))
		drawAlbum(p, leaving);
	if (dirty.intersects(albumBounds(album)))
		drawAlbum(p, album);

	// Handle to the track list.
	if (contentOpacity > 0) {
		p.setOpacity(contentOpacity);
		if (dirty.intersects(handleLabel.bounds))
			drawLabel(p, small, textLight, handleLabel);
		if (dirty.intersects(handlePill)) {
			p.setRenderHint(QPainter::Antialiasing);
			p.setPen(textLight);
			p.setBrush(textLight);
			p.drawRoundedRect(QRectF(230, handleY + 23, 20, 2), 1, 1);
			p.setRenderHint(QPainter::Antialiasing, false);
		}
	}

	// The intro title: two centered lines 8 px apart, at the spectrum center.
	if (titleOpacity > 0) {
		int top = spectrumCenter.y() - (2 * largeLine + 8) / 2;
		const QRect introRect(spectrumCenter.x() - 120, top - 4, 240, 2 * largeLine + 16);
		if (dirty.intersects(introRect)) {
			p.setOpacity(titleOpacity);
			const QColor introText(0x21, 0x21, 0x21);
			drawCentered(p, large, introText, spectrumCenter.x() - 120, 240,
				     top + largeAscent, "Qt Demo");
			drawCentered(p, large, introText, spectrumCenter.x() - 120, 240,
				     top + largeLine + 8 + largeAscent, "Music player");
		}
	}
}

void Player::setScroll(int s)
{
	scroll = qBound(0, s, listScroll);
	move(0, -20 - scroll);
}

// The demo's scroll snap: the panel settles at the top or over the list.
void Player::snapTo(int target)
{
	int distance = qAbs(target - scroll);
	if (!distance)
		return;
	snap = new QVariantAnimation(this);
	snap->setStartValue(scroll);
	snap->setEndValue(target);
	snap->setDuration(qBound(200, distance * 1000 / scrollSpeed, 400));
	snap->setEasingCurve(lvanim::easeOut());
	connect(snap, &QVariantAnimation::valueChanged, this,
		[this](const QVariant &v) { setScroll(v.toInt()); });
	snap->start(QAbstractAnimation::DeleteWhenStopped);
}

void Player::mousePressEvent(QMouseEvent *event)
{
	pressPos = lastPos = event->globalPos();
	moveClock.start();
	velocity = 0;
	swiped = dragging = false;
	if (snap)
		snap->stop();
}

// A vertical drag moves the panel; a horizontal swipe on the cover changes
// the track (the demo's gesture).
void Player::mouseMoveEvent(QMouseEvent *event)
{
	QPoint d = event->globalPos() - pressPos;
	if (!dragging && !swiped && qAbs(d.y()) > dragDistance && qAbs(d.y()) > qAbs(d.x())) {
		dragging = true;
		dragFrom = scroll;
	}
	if (dragging) {
		if (qint64 ms = moveClock.restart())
			velocity = qreal(event->globalPos().y() - lastPos.y()) / ms;
		lastPos = event->globalPos();
		setScroll(dragFrom - d.y());
	} else if (!swiped && albumRect.contains(mapFromGlobal(pressPos)) &&
		   qAbs(d.x()) > swipeDistance && qAbs(d.x()) > qAbs(d.y())) {
		swiped = true;
		next(d.x() < 0);
	}
}

void Player::mouseReleaseEvent(QMouseEvent *event)
{
	if (dragging) {
		// A flick goes its way; otherwise the nearer end wins.
		dragging = false;
		if (qAbs(velocity) > 0.3)
			snapTo(velocity < 0 ? listScroll : 0);
		else
			snapTo(scroll > listScroll / 2 ? listScroll : 0);
		return;
	}
	if (swiped || (event->globalPos() - pressPos).manhattanLength() > dragDistance)
		return;
	// Hit-test in the demo's stacking order: next, play, prev.
	QPoint pos = mapFromGlobal(event->globalPos());
	if (nextRect.contains(pos))
		next(true);
	else if (playRect.contains(pos))
		playing ? pause() : resume();
	else if (prevRect.contains(pos))
		next(false);
}
