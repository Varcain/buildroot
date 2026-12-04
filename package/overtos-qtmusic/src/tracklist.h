// SPDX-License-Identifier: MIT
//
// The track list behind the player: one 60 px row per track on the dark
// background, the playing track highlighted.
#pragma once

#include <QFont>
#include <QWidget>

class TrackList : public QWidget {
	Q_OBJECT

public:
	TrackList(const QString &family, QWidget *parent);
	void setCurrent(int track);

protected:
	void paintEvent(QPaintEvent *event) override;

private:
	QFont small, large;
	int current = 0;
	int offset = 0;
};
