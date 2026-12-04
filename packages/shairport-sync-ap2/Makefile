include $(TOPDIR)/rules.mk

PKG_NAME:=shairport-sync-ap2
PKG_VERSION:=5.6.2
PKG_RELEASE:=1

PKG_SOURCE:=shairport-sync-$(PKG_VERSION).tar.gz
PKG_SOURCE_URL:=https://codeload.github.com/mikebrady/shairport-sync/tar.gz/$(PKG_VERSION)?
PKG_HASH:=skip
PKG_BUILD_DIR:=$(BUILD_DIR)/shairport-sync-$(PKG_VERSION)

PKG_LICENSE:=MIT
PKG_FIXUP:=autoreconf
PKG_INSTALL:=1

include $(INCLUDE_DIR)/package.mk

define Package/shairport-sync-ap2
	SECTION:=sound
	CATEGORY:=Sound
	TITLE:=shairport-sync with AirPlay 2 (pipe output)
	DEPENDS:=+nqptp +libconfig +libopenssl +libpopt +libsodium +libplist \
	  +libgcrypt +libuuid +libavahi-client +libffmpeg-full +libstdcpp
endef

CONFIGURE_ARGS += \
	--with-pipe \
	--with-avahi \
	--with-ssl=openssl \
	--with-airplay-2

define Package/shairport-sync-ap2/install
	$(INSTALL_DIR) $(1)/usr/bin
	$(INSTALL_BIN) $(PKG_INSTALL_DIR)/usr/bin/shairport-sync $(1)/usr/bin/stereosplit-shairport
endef

$(eval $(call BuildPackage,shairport-sync-ap2))
