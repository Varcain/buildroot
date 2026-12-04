// SPDX-License-Identifier: MIT
//
// The player: LVGL music demo's white panel, 40 px taller than the screen
// so that its waves overhang 20 px at the top and the bottom.
#pragma once

#include <QFont>
#include <QImage>
#include <QWidget>

class Player : public QWidget {
	Q_OBJECT

public:
	Player(const QString &family, QWidget *parent);

protected:
	void paintEvent(QPaintEvent *event) override;

private:
	void drawText(QPainter &p, const QFont &font, QColor color, int x, int baseline,
		      const QString &text);
	void drawCentered(QPainter &p, const QFont &font, QColor color, int left, int span,
			  int baseline, const QString &text);

	QFont small, large;
	int track = 0;
	int seconds = 0;
	bool playing = false;
	QImage cover;
};
