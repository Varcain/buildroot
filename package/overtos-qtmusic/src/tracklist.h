// SPDX-License-Identifier: MIT
//
// The track list behind the player: one 60 px row per track on the dark
// background, the playing track highlighted. It scrolls with QScroller.
#pragma once

#include <QFont>
#include <QWidget>

class TrackList : public QWidget {
	Q_OBJECT

public:
	TrackList(const QString &family, QWidget *parent);
	void setCurrent(int track);

signals:
	void clicked(int track);

protected:
	bool event(QEvent *event) override;
	void paintEvent(QPaintEvent *event) override;
	void mousePressEvent(QMouseEvent *event) override;
	void mouseReleaseEvent(QMouseEvent *event) override;

private:
	int rowAt(QPoint pos) const;

	QFont small, large;
	int current = 0;
	int pressed = -1;
	int offset = 0;
};
