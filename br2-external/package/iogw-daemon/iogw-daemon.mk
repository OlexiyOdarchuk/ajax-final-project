################################################################################
#
# iogw-daemon
#
################################################################################

IOGW_DAEMON_VERSION = 1.0
IOGW_DAEMON_SITE = $(BR2_EXTERNAL_IOGW_PATH)/../code/gateway-daemon
IOGW_DAEMON_SITE_METHOD = local
IOGW_DAEMON_DEPENDENCIES = libgpiod2
IOGW_DAEMON_OVERRIDE_SRCDIR_RSYNC_EXCLUSIONS = \
	--exclude build --exclude .xmake --exclude .cache

define IOGW_DAEMON_BUILD_CMDS
	$(TARGET_CC) $(TARGET_CFLAGS) -std=gnu23 -Wall -Wextra -I$(@D)/include $(@D)/src/*.c $(@D)/src/*/*.c \
		-o $(@D)/iogwd $(TARGET_LDFLAGS) -lgpiod
endef

define IOGW_DAEMON_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/iogwd $(TARGET_DIR)/usr/bin/iogwd
endef

$(eval $(generic-package))
