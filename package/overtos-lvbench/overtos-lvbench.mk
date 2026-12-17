################################################################################
#
# overtos-lvbench — LVGL fbdev benchmark for the oveRTOS Linux personality
#
# Reuses the LVGL v9.5 tree the oveRTOS checkout already vendors (a sibling of
# this buildroot clone: ../oveRTOS/dl/lvgl) via the "local" site method, so no
# network fetch or hash is needed. main.c + lv_conf.h + the build Makefile are
# copied into the extracted tree, then compiled into one static -mfdpic binary.
#
################################################################################

OVERTOS_LVBENCH_VERSION = 9.5.0
# The sibling oveRTOS checkout (../oveRTOS) vendors LVGL v9.5 at dl/lvgl.
OVERTOS_LVBENCH_SITE = $(realpath $(TOPDIR)/../oveRTOS/dl/lvgl)
OVERTOS_LVBENCH_SITE_METHOD = local
# The guest-extension ABI (/dev/dma2d, the framebuffer blit) comes from LXP's exported
# uapi headers in the same checkout, so the guest and the personality cannot drift.
OVERTOS_LVBENCH_LXP_UAPI = $(realpath $(TOPDIR)/../oveRTOS/modules/lxp/include/uapi)
OVERTOS_LVBENCH_LICENSE = MIT
OVERTOS_LVBENCH_LICENSE_FILES = LICENCE.txt

# Copy our app sources into the synced LVGL tree, then build. (The local site
# method rsyncs the tree on every build, so the copy must run here, not in an
# extract hook, or a re-sync would wipe it.)
define OVERTOS_LVBENCH_BUILD_CMDS
	cp $(OVERTOS_LVBENCH_PKGDIR)/src/main.c $(@D)/main.c
	cp $(OVERTOS_LVBENCH_PKGDIR)/src/main_music.c $(@D)/main_music.c
	cp $(OVERTOS_LVBENCH_PKGDIR)/src/lv_conf.h $(@D)/lv_conf.h
	cp $(OVERTOS_LVBENCH_PKGDIR)/src/Makefile.lvbench $(@D)/Makefile.lvbench
	# P3: overlay our patched fbdev driver (runtime mmap-or-pwrite fallback) onto the rsynced
	# LVGL tree. LV_LINUX_FBDEV_MMAP=1 makes the guest mmap /dev/fb0 and memcpy pixels straight
	# into it; if the personality can't map the fb (no free MPU region on that engine) the mmap
	# fails and the driver falls back to the per-scanline pwrite, so ONE binary renders on every
	# engine. Copied here (not into dl/lvgl, which `ove download` re-clones) so it is tracked +
	# survives a re-sync, matching how lv_conf.h/main.c are vendored.
	cp $(OVERTOS_LVBENCH_PKGDIR)/src/lv_linux_fbdev.c $(@D)/src/drivers/display/fb/lv_linux_fbdev.c
	# DMA2D offload: route LVGL's DMA2D draw unit through an ioctl on /dev/dma2d (the
	# guest is unprivileged; the coordinator owns the peripheral). Same overlay pattern.
	cp $(OVERTOS_LVBENCH_PKGDIR)/src/lv_draw_dma2d.c $(@D)/src/draw/dma2d/lv_draw_dma2d.c
	cp $(OVERTOS_LVBENCH_PKGDIR)/src/ove_dma2d_hal_shim.h $(@D)/src/draw/dma2d/ove_dma2d_hal_shim.h
	# Shrink the music demo's spectrum redraw area from the whole screen to the
	# bars. A patch rather than an overlay: restore the pristine file first, since
	# the rsync keeps the newer patched copy and a second patch would fail.
	cp $(OVERTOS_LVBENCH_SITE)/demos/music/lv_demo_music_main.c $(@D)/demos/music/
	patch -d $(@D) -p1 < $(OVERTOS_LVBENCH_PKGDIR)/src/music-spectrum-ext-draw.patch
	# Fast axis-aligned ARGB8888 scaling path (!aa && ys_step == 0). Same restore-
	# before-patch pattern so rebuilds never double-apply.
	cp $(OVERTOS_LVBENCH_SITE)/src/draw/sw/lv_draw_sw_transform.c $(@D)/src/draw/sw/
	patch -d $(@D) -p1 < $(OVERTOS_LVBENCH_PKGDIR)/src/transform-argb8888-fast-scale.patch
	# Skip destination read-modify-write for alpha == 0 pixels in ARGB8888->RGB565 blend.
	cp $(OVERTOS_LVBENCH_SITE)/src/draw/sw/blend/lv_draw_sw_blend_to_rgb565.c $(@D)/src/draw/sw/blend/
	patch -d $(@D) -p1 < $(OVERTOS_LVBENCH_PKGDIR)/src/argb8888-skip-transp.patch
	$(MAKE) -C $(@D) -f Makefile.lvbench $(TARGET_CONFIGURE_OPTS) LVGL_DIR=$(@D) \
		LXP_UAPI_DIR=$(OVERTOS_LVBENCH_LXP_UAPI)
endef

define OVERTOS_LVBENCH_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/lvbench $(TARGET_DIR)/usr/bin/lvbench
	$(TARGET_STRIP) --strip-unneeded $(TARGET_DIR)/usr/bin/lvbench
	$(INSTALL) -D -m 0755 $(@D)/lvmusic $(TARGET_DIR)/usr/bin/lvmusic
	$(TARGET_STRIP) --strip-unneeded $(TARGET_DIR)/usr/bin/lvmusic
endef

$(eval $(generic-package))
