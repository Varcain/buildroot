// SPDX-License-Identifier: MIT
//
// The player: LVGL music demo's white panel, 40 px taller than the screen
// so that its waves overhang 20 px at the top and the bottom.
#pragma once

#include "spectrum.h"

#include <QElapsedTimer>
#include <QFont>
#include <QImage>
#include <QPointer>
#include <QStaticText>
#include <QTimer>
#include <QVariantAnimation>
#include <QWidget>

class Player : public QWidget {
	Q_OBJECT

public:
	Player(const QString &family, QWidget *parent);
	void play(int track);

signals:
	void trackChanged(int track);

protected:
	void paintEvent(QPaintEvent *event) override;
	void mousePressEvent(QMouseEvent *event) override;
	void mouseMoveEvent(QMouseEvent *event) override;
	void mouseReleaseEvent(QMouseEvent *event) override;

private:
	// A cover on screen; during a track change the old one leaves.
	struct Album {
		QImage image;
		qreal dx = 0, scale = 1, opacity = 1;
	};
	// Pre-shaped text with its top-left position and dirty-check bounds.
	struct Label {
		QStaticText text;
		QPointF pos;
		QRect bounds;
	};

	void prepareLabel(Label &label, const QFont &font, int x, int w, int baseline,
			  const QString &text) const;
	void prepareCentered(Label &label, const QFont &font, int left, int span, int baseline,
			     const QString &text) const;
	void drawLabel(QPainter &p, const QFont &font, QColor color, const Label &label) const;
	void updateTrackLabels();
	void updateTimeLabel();
	void drawText(QPainter &p, const QFont &font, QColor color, int x, int baseline,
		      const QString &text);
	void drawCentered(QPainter &p, const QFont &font, QColor color, int left, int span,
			  int baseline, const QString &text);
	void loadActiveCover(int track);
	qreal albumScale(const Album &album) const;
	QRect albumBounds(const Album &album) const;
	void drawAlbum(QPainter &p, const Album &album) const;
	void load(int track);
	void next(bool forward);
	void resume();
	void pause();
	void tick();
	void animate(qreal *value, qreal from, qreal to, int ms, int delay,
		     const QEasingCurve &curve, const Album *target = nullptr);
	void startIntro();
	void setScroll(int scroll);
	void snapTo(int scroll);

	QFont small, large;
	Label titleLabel, artistLabel, genreLabel, handleLabel, timeLabel;
	int track = 0;
	int seconds = 0;
	bool playing = false;
	Spectrum spectrum;
	qint64 pausedElapsedMs = 0;
	QElapsedTimer clock;
	QTimer frameTimer;
	QImage activeCover, leavingCover;
	Album album, leaving;
	bool hasLeaving = false, albumAnimating = false;
	// The intro: everything but the waves fades in; the bars bounce in.
	qreal contentOpacity = 1, titleOpacity = 0;
	bool spectrumShown = true;
	int introOffsets[Spectrum::barCount] = {};
	int generation = 0;
	// Touches, in screen coordinates since the panel moves while dragged.
	QPoint pressPos, lastPos;
	bool swiped = false, dragging = false;
	int scroll = 0, dragFrom = 0;
	qreal velocity = 0;
	QElapsedTimer moveClock;
	QPointer<QVariantAnimation> snap;
};
