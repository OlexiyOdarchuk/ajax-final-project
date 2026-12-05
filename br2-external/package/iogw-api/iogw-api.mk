################################################################################
#
# iogw-api
#
################################################################################

IOGW_API_VERSION = 1.0
IOGW_API_SITE = $(BR2_EXTERNAL_IOGW_PATH)/../code/gateway-api
IOGW_API_SITE_METHOD = local
IOGW_API_OVERRIDE_SRCDIR_RSYNC_EXCLUSIONS = \
	--exclude .venv --exclude __pycache__

define IOGW_API_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/iogw_api.py $(TARGET_DIR)/usr/bin/iogw-api
endef

$(eval $(generic-package))
