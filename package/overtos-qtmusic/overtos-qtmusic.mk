################################################################################
#
# overtos-qtmusic
#
################################################################################

OVERTOS_QTMUSIC_VERSION = 1.0
OVERTOS_QTMUSIC_SITE = $(OVERTOS_QTMUSIC_PKGDIR)/src
OVERTOS_QTMUSIC_SITE_METHOD = local
OVERTOS_QTMUSIC_LICENSE = MIT, OFL-1.1 (Montserrat font)
OVERTOS_QTMUSIC_DEPENDENCIES = qt5base
# The LVGL music demo's images, spectrum data and font come from the LVGL
# tree that ove passes for overtos-lvbench.
OVERTOS_QTMUSIC_LVGL = $(OVERTOS_LVBENCH_SITE)

define OVERTOS_QTMUSIC_CONFIGURE_CMDS
	mkdir -p $(@D)/assets
	cp $(OVERTOS_QTMUSIC_LVGL)/demos/music/assets/img_lv_demo_music_*.c \
		$(OVERTOS_QTMUSIC_LVGL)/demos/music/assets/spectrum_*.h $(@D)/assets/
	cd $(@D) && $(TARGET_MAKE_ENV) $(QT5_QMAKE)
endef

define OVERTOS_QTMUSIC_BUILD_CMDS
	$(TARGET_MAKE_ENV) $(MAKE) -C $(@D)
endef

define OVERTOS_QTMUSIC_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/qtmusic $(TARGET_DIR)/usr/bin/qtmusic
	$(INSTALL) -D -m 0644 \
		$(OVERTOS_QTMUSIC_LVGL)/scripts/built_in_font/Montserrat-Medium.ttf \
		$(TARGET_DIR)/usr/share/qtmusic/Montserrat-Medium.ttf
endef

$(eval $(generic-package))
