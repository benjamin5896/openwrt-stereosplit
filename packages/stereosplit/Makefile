include $(TOPDIR)/rules.mk

SHAIRPORT_VER:=5.6.2
NQPTP_VER:=1.2.9
FFMPEG_VER:=6.1.4

PKG_NAME:=stereosplit
PKG_VERSION:=5.0.0
PKG_RELEASE:=1

# main source tree: shairport-sync
PKG_SOURCE:=shairport-sync-$(SHAIRPORT_VER).tar.gz
PKG_SOURCE_URL:=https://codeload.github.com/mikebrady/shairport-sync/tar.gz/$(SHAIRPORT_VER)?
PKG_HASH:=0747706e19a64ec550ec8a6a5c26bf8e231a4d032de31644f5a5daa0632c41c4
PKG_BUILD_DIR:=$(BUILD_DIR)/shairport-sync-$(SHAIRPORT_VER)

PKG_FIXUP:=autoreconf
PKG_INSTALL:=1

include $(INCLUDE_DIR)/package.mk

# second source tree: nqptp (timing daemon that AirPlay 2 needs)
define Download/nqptp
  URL:=https://codeload.github.com/mikebrady/nqptp/tar.gz/$(NQPTP_VER)?
  FILE:=nqptp-$(NQPTP_VER).tar.gz
  HASH:=6aa1d73b8ee760bf19378c319db0d0537a867ff961764b150e19f87d96a02210
endef
$(eval $(call Download,nqptp))

# third source tree: FFmpeg, built minimal and static (AAC/ALAC decoding + sample conversion only)
define Download/ffmpeg
  URL:=https://ffmpeg.org/releases/
  FILE:=ffmpeg-$(FFMPEG_VER).tar.xz
  HASH:=a231e3d5742c44b1cdaebfb98ad7b6200d12763e0b6db9e1e2c5891f2c083a18
endef
$(eval $(call Download,ffmpeg))

FFMPEG_ROOT:=$(PKG_BUILD_DIR)/ffmpeg-root

# strip FPU notation, e.g. cortex-a7+neon-vfpv4 -> cortex-a7 (same logic as the OpenWrt ffmpeg package)
REAL_CPU_TYPE:=$(call qstrip,$(firstword $(subst +, ,$(CONFIG_CPU_TYPE))))

FFMPEG_CONFIGURE:= \
	CFLAGS="$(TARGET_CFLAGS) $(TARGET_CPPFLAGS) $(FPIC)" \
	LDFLAGS="$(TARGET_LDFLAGS)" \
	./configure \
	--enable-cross-compile \
	--cross-prefix="$(TARGET_CROSS)" \
	--arch="$(ARCH)" \
	$(if $(REAL_CPU_TYPE),--cpu=$(REAL_CPU_TYPE),) \
	--target-os=linux \
	--prefix="$(FFMPEG_ROOT)" \
	--enable-static --disable-shared --enable-pic --enable-small \
	--disable-everything --disable-autodetect --disable-programs --disable-doc --disable-debug \
	--disable-avdevice --disable-avfilter --disable-swscale --disable-postproc --disable-network \
	--enable-avcodec --enable-avformat --enable-avutil --enable-swresample \
	--enable-decoder=aac --enable-decoder=alac --enable-parser=aac

ifneq ($(findstring arm,$(CONFIG_ARCH)),)
FFMPEG_CONFIGURE+= --disable-runtime-cpudetect \
	$(if $(findstring neon,$(CONFIG_CPU_TYPE)),--enable-neon --enable-vfp,$(if $(findstring vfp,$(CONFIG_CPU_TYPE)),--enable-vfp,--disable-vfp --disable-neon))
endif

define Package/stereosplit
	SECTION:=sound
	CATEGORY:=Sound
	TITLE:=Stereo Split AirPlay
	DEPENDS:=+libconfig +libopenssl +libpopt +libsodium +libplist +libgcrypt +libuuid \
	  +libavahi-client +libstdcpp +libatomic +dbus +avahi-dbus-daemon
endef

define Package/stereosplit/conffiles
/etc/config/stereosplit
endef

define Build/Prepare
	$(call Build/Prepare/Default)
	mkdir -p $(PKG_BUILD_DIR)/nqptp
	tar -xzf $(DL_DIR)/nqptp-$(NQPTP_VER).tar.gz -C $(PKG_BUILD_DIR)/nqptp --strip-components=1
	mkdir -p $(PKG_BUILD_DIR)/ffmpeg
	tar -xf $(DL_DIR)/ffmpeg-$(FFMPEG_VER).tar.xz -C $(PKG_BUILD_DIR)/ffmpeg --strip-components=1
	$(CP) ./src/mixer.c $(PKG_BUILD_DIR)/stereosplit-mixer.c
	$(CP) ./src/ms.c $(PKG_BUILD_DIR)/stereosplit-ms.c
endef

# 1. minimal static FFmpeg  2. shairport-sync (AirPlay 2, pipe output) linked against it  3. nqptp
define Build/Configure
	cd $(PKG_BUILD_DIR)/ffmpeg && $(FFMPEG_CONFIGURE)
	$(MAKE) $(PKG_JOBS) -C $(PKG_BUILD_DIR)/ffmpeg install-libs install-headers
	$(call Build/Configure/Default,--with-pipe --with-avahi --with-ssl=openssl --with-airplay-2,\
		CPPFLAGS="$(TARGET_CPPFLAGS) -I$(FFMPEG_ROOT)/include" \
		LDFLAGS="$(TARGET_LDFLAGS) -L$(FFMPEG_ROOT)/lib" \
		LIBS="-lswresample -lavformat -lavcodec -lavutil -lm -latomic" \
		PKG_CONFIG_PATH="$(FFMPEG_ROOT)/lib/pkgconfig:$(PKG_CONFIG_PATH)")
	cd $(PKG_BUILD_DIR)/nqptp && autoreconf -fi && \
	  $(CONFIGURE_VARS) ./configure $(CONFIGURE_ARGS)
endef

define Build/Compile
	$(call Build/Compile/Default)
	$(MAKE_VARS) $(MAKE) -C $(PKG_BUILD_DIR)/nqptp $(MAKE_FLAGS)
	$(TARGET_CC) $(TARGET_CFLAGS) -o $(PKG_BUILD_DIR)/stereosplit-mixer $(PKG_BUILD_DIR)/stereosplit-mixer.c $(TARGET_LDFLAGS)
	$(TARGET_CC) $(TARGET_CFLAGS) -o $(PKG_BUILD_DIR)/stereosplit-ms $(PKG_BUILD_DIR)/stereosplit-ms.c $(TARGET_LDFLAGS)
endef

# every binary gets a private name so nothing collides with stock shairport-sync / nqptp packages.
# files/cliairplay is the static ARMv7 sender built by the "cliairplay" CI job.
define Package/stereosplit/install
	$(INSTALL_DIR) $(1)/usr/bin $(1)/etc/init.d $(1)/etc/config
	$(INSTALL_BIN) $(PKG_INSTALL_DIR)/usr/bin/shairport-sync $(1)/usr/bin/stereosplit-shairport
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/nqptp/nqptp $(1)/usr/bin/stereosplit-nqptp
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/stereosplit-mixer $(PKG_BUILD_DIR)/stereosplit-ms $(1)/usr/bin/
	$(INSTALL_BIN) ./files/stereosplit-sender $(1)/usr/bin/
	$(INSTALL_BIN) ./files/cliairplay $(1)/usr/bin/stereosplit-cliairplay
	$(INSTALL_BIN) ./files/stereosplit.init $(1)/etc/init.d/stereosplit
	$(INSTALL_CONF) ./files/stereosplit.config $(1)/etc/config/stereosplit
endef

$(eval $(call BuildPackage,stereosplit))
