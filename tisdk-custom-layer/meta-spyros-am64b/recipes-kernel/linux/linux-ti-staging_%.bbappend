FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

SRC_URI += " \
    file://0001-Add-remote-proc-boot-control-by-user.patch \
    file://0001-New-gpio-instance-and-remove-eqep.patch \
    file://cores-disable.cfg \
"

KERNEL_CONFIG_FRAGMENTS += "${WORKDIR}/cores-disable.cfg"
