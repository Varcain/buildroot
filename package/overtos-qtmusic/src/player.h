// SPDX-License-Identifier: MIT
//
// The player: LVGL music demo's white panel, 40 px taller than the screen
// so that its waves overhang 20 px at the top and the bottom.
#pragma once

#include "spectrum.h"

#include <QElapsedTimer>
#include <QFont>
#include <QImage>
#include <QTimer>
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

	void drawText(QPainter &p, const QFont &font, QColor color, int x, int baseline,
		      const QString &text);
	void drawCentered(QPainter &p, const QFont &font, QColor color, int left, int span,
			  int baseline, const QString &text);
	void drawAlbum(QPainter &p, const Album &album) const;
	void load(int track);
	void next(bool forward);
	void resume();
	void pause();
	void tick();
	void animate(qreal *value, qreal from, qreal to, int ms, int delay,
		     const QEasingCurve &curve);

	QFont small, large;
	int track = 0;
	int seconds = 0;
	bool playing = false;
	Spectrum spectrum;
	int startFrame = 0, pausedFrame = 0;
	QElapsedTimer clock;
	QTimer frameTimer, secondTimer;
	Album album, leaving;
	bool hasLeaving = false, albumAnimating = false;
	int generation = 0;
	QPoint pressPos;
	bool swiped = false;
};
