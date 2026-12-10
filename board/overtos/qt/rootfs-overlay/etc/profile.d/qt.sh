# Qt 5 on the Linux personality: draw on /dev/fb0 (no VT to switch), read
# the touch panel on /dev/input/event0, and take the fonts from Bitstream
# Vera when the image has it, otherwise from qtmusic.
export QT_QPA_PLATFORM=linuxfb:fb=/dev/fb0:nographicsmodeswitch
export QT_QPA_EVDEV_TOUCHSCREEN_PARAMETERS=/dev/input/event0
QT_QPA_FONTDIR=/usr/share/fonts/ttf-bitstream-vera
[ -d $QT_QPA_FONTDIR ] || QT_QPA_FONTDIR=/usr/share/qtmusic
export QT_QPA_FONTDIR
# Qt Quick draws with its software renderer (there is no OpenGL). Its
# JavaScript JIT would run code from data memory, which the MPU makes
# non-executable: interpret instead.
export QT_QUICK_BACKEND=software
export QV4_FORCE_INTERPRETER=1
# Qt Quick's JavaScript engine reserves its stacks up front, which without an
# MMU is committed memory: keep them small, and stop recursion before it
# outgrows the main thread's stack.
export QV4_JS_MAX_STACK_SIZE=524288
export QV4_GC_MAX_STACK_SIZE=262144
export QV4_MAX_CALL_DEPTH=200
