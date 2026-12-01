#!/bin/sh
# Runs after the stock board/raspberrypi5/post-build.sh.
set -eu

TARGET_DIR="$1"

# Development image: allow root login over SSH with the password set in
# BR2_TARGET_GENERIC_ROOT_PASSWD.
SSHD_CONFIG="${TARGET_DIR}/etc/ssh/sshd_config"
if [ -f "${SSHD_CONFIG}" ]; then
	sed -i -e '/^#\?PermitRootLogin/d' "${SSHD_CONFIG}"
	echo 'PermitRootLogin yes' >> "${SSHD_CONFIG}"
fi

# Persistent journal (journalctl -b -1 works after reboot)
mkdir -p "${TARGET_DIR}/var/log/journal"

# Mount point of the boot partition (wifi.conf lives there)
mkdir -p "${TARGET_DIR}/boot"

# SSH key comes from local/, which is not in git. The WiFi config in the rootfs
# is generated on the board from wifi.conf, so none is built in.
LOCAL_DIR="$(dirname "$0")/local"
rm -f "${TARGET_DIR}/etc/wpa_supplicant/wpa_supplicant-wlan0.conf" \
	"${TARGET_DIR}/root/.ssh/authorized_keys"

if [ -f "${LOCAL_DIR}/authorized_keys" ]; then
	install -d -m 700 "${TARGET_DIR}/root/.ssh"
	install -m 600 "${LOCAL_DIR}/authorized_keys" "${TARGET_DIR}/root/.ssh/authorized_keys"
fi
