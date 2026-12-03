#!/bin/sh
# Qt rootfs post-build. $1 = target dir.
#
# Keep the Qt example programs (and their plugins) but not their sources,
# project files and images: the programs carry what they need as compiled-in
# resources. Drop the VNC and offscreen platform plugins, which have no use
# on the personality's framebuffer.
set -e
TARGET="$1"
EXAMPLES="$TARGET/usr/lib/qt/examples"
if [ -d "$EXAMPLES" ]; then
	find "$EXAMPLES" -type f ! -perm -u+x -delete
	find "$EXAMPLES" -depth -type d -empty -delete
fi
rm -f "$TARGET"/usr/lib/qt/plugins/platforms/libqvnc.so \
	"$TARGET"/usr/lib/qt/plugins/platforms/libqoffscreen.so
