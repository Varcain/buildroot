#!/bin/sh
# Qt rootfs post-build. $1 = target dir.
#
# Keep the Qt example programs (and their plugins) but not their sources,
# project files and images: the programs carry what they need as compiled-in
# resources. Drop what nothing on the target loads: the VNC, offscreen and
# minimal platform plugins (linuxfb draws on the framebuffer), the generic
# input plugins (linuxfb reads evdev itself), Qt's build-time metatype
# descriptions and PCRE2's command-line tools.
set -e
TARGET="$1"
EXAMPLES="$TARGET/usr/lib/qt/examples"
if [ -d "$EXAMPLES" ]; then
	find "$EXAMPLES" -type f ! -perm -u+x -delete
	find "$EXAMPLES" -depth -type d -empty -delete
fi
rm -f "$TARGET"/usr/lib/qt/plugins/platforms/libqvnc.so \
	"$TARGET"/usr/lib/qt/plugins/platforms/libqoffscreen.so \
	"$TARGET"/usr/lib/qt/plugins/platforms/libqminimal.so \
	"$TARGET"/usr/bin/pcre2grep "$TARGET"/usr/bin/pcre2test
rm -rf "$TARGET"/usr/lib/qt/plugins/generic "$TARGET"/usr/lib/metatypes
