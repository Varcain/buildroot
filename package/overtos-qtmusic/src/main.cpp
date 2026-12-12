// SPDX-License-Identifier: MIT
//
// qtmusic: a music player in the style of LVGL's music demo (lvmusic on the
// oveRTOS Linux personality), written with Qt Widgets for a 480x272 screen.
// It uses the demo's images, spectrum data and Montserrat font.
#include "player.h"
#include "tracklist.h"

#include <QApplication>
#include <QFontDatabase>
#include <cstdio>

int main(int argc, char **argv)
{
	// With LinuxThreads each thread is its own process in the terminal's
	// group, so main and Qt's touch thread both ran Qt's console signal
	// handler and one Ctrl-Z stopped the player twice. Leave the signals
	// to their default actions and the console cursor to the terminal.
	qputenv("QT_QPA_NO_SIGNAL_HANDLER", "1");
	qputenv("QT_QPA_PRESERVE_CONSOLE_STATE", "1");
	QApplication app(argc, argv);
	int id = QFontDatabase::addApplicationFont(QTMUSIC_DATADIR "/Montserrat-Medium.ttf");
	if (id < 0) {
		std::fprintf(stderr, "qtmusic: cannot load " QTMUSIC_DATADIR "/Montserrat-Medium.ttf\n");
		return 1;
	}
	QString family = QFontDatabase::applicationFontFamilies(id).value(0);

	QWidget window;
	window.setFixedSize(480, 272);
	window.setAutoFillBackground(true);
	QPalette palette = window.palette();
	palette.setColor(QPalette::Window, QColor(0x34, 0x32, 0x47));
	window.setPalette(palette);
	auto *list = new TrackList(family, &window);
	auto *player = new Player(family, &window);
	QObject::connect(player, &Player::trackChanged, list, &TrackList::setCurrent);
	QObject::connect(list, &TrackList::clicked, player, &Player::play);
	window.showFullScreen();
	return app.exec();
}
