include $(TOPDIR)/rules.mk

PKG_NAME:=stereosplit
PKG_VERSION:=4.0.0
PKG_RELEASE:=1

include $(INCLUDE_DIR)/package.mk

define Package/stereosplit
	SECTION:=sound
	CATEGORY:=Sound
	TITLE:=Stereo Split AirPlay
	DEPENDS:=+shairport-sync-ap2 +dbus +avahi-dbus-daemon
endef

define Package/stereosplit/conffiles
/etc/config/stereosplit
endef

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)/
endef

define Build/Configure
endef

define Build/Compile
	$(TARGET_CC) $(TARGET_CFLAGS) -o $(PKG_BUILD_DIR)/stereosplit-mixer $(PKG_BUILD_DIR)/mixer.c $(TARGET_LDFLAGS)
	$(TARGET_CC) $(TARGET_CFLAGS) -o $(PKG_BUILD_DIR)/stereosplit-ms $(PKG_BUILD_DIR)/ms.c $(TARGET_LDFLAGS)
endef

# files/cliairplay is the static ARMv7 binary built by the "cliairplay" CI job
define Package/stereosplit/install
	$(INSTALL_DIR) $(1)/usr/bin $(1)/etc/init.d $(1)/etc/config
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/stereosplit-mixer $(PKG_BUILD_DIR)/stereosplit-ms \
	  ./files/stereosplit-sender ./files/cliairplay $(1)/usr/bin/
	$(INSTALL_BIN) ./files/stereosplit.init $(1)/etc/init.d/stereosplit
	$(INSTALL_CONF) ./files/stereosplit.config $(1)/etc/config/stereosplit
endef

$(eval $(call BuildPackage,stereosplit))
