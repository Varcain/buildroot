// SPDX-License-Identifier: MIT
//
// LVGL's animation paths (src/misc/lv_anim.c) as Qt easing curves.
#pragma once

#include <QEasingCurve>

namespace lvanim {

// LVGL's ease-in, ease-out and overshoot are CSS-style cubic Beziers.
inline QEasingCurve bezier(qreal x1, qreal y1, qreal x2, qreal y2)
{
	QEasingCurve c(QEasingCurve::BezierSpline);
	c.addCubicBezierSegment(QPointF(x1, y1), QPointF(x2, y2), QPointF(1, 1));
	return c;
}
inline QEasingCurve easeIn() { return bezier(0.42, 0, 1, 1); }
inline QEasingCurve easeOut() { return bezier(0, 0, 0.58, 1); }
inline QEasingCurve overshoot() { return bezier(341 / 1024.0, 0, 683 / 1024.0, 1300 / 1024.0); }

// lv_anim_path_bounce(): fall to the end, then two smaller bounces.
inline qreal bounceProgress(qreal progress)
{
	int t = int(progress * 1024);
	qreal scale = 1;
	if (t < 408) {
		t = 1024 - ((t * 2500) >> 10);
	} else if (t < 614) {
		t = (t - 408) * 5;
		scale = 1 / 20.0;
	} else if (t < 819) {
		t = 1024 - (t - 614) * 5;
		scale = 1 / 20.0;
	} else if (t < 921) {
		t = (t - 819) * 10;
		scale = 1 / 40.0;
	} else {
		t = 1024 - (t - 921) * 10;
		scale = 1 / 40.0;
	}
	qreal u = qBound(0, t, 1024) / 1024.0;
	// lv_bezier3(t, 0, 500, 800, 1024)
	qreal step = 3 * (1 - u) * (1 - u) * u * 500 + 3 * (1 - u) * u * u * 800 + u * u * u * 1024;
	return 1 - scale * step / 1024;
}
inline QEasingCurve bounce()
{
	QEasingCurve c;
	c.setCustomType(bounceProgress);
	return c;
}

} // namespace lvanim
