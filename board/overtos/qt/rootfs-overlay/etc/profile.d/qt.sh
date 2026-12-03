# Qt 5 on the Linux personality: draw on /dev/fb0 (no VT to switch), read
# the touch panel on /dev/input/event0, and use the Bitstream Vera fonts.
export QT_QPA_PLATFORM=linuxfb:fb=/dev/fb0:nographicsmodeswitch
export QT_QPA_EVDEV_TOUCHSCREEN_PARAMETERS=/dev/input/event0
export QT_QPA_FONTDIR=/usr/share/fonts/ttf-bitstream-vera
