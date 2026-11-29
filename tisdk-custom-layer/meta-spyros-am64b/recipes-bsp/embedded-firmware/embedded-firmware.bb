SUMMARY = "M4 and R5 firmware"
LICENSE = "CLOSED"

SRC_URI = "file://m4fw.out \
           file://r5fw.out"

S = "${WORKDIR}"

do_install() {
    install -d ${D}${nonarch_base_libdir}/firmware

    install -m 0644 \
        ${WORKDIR}/m4fw.out \
        ${D}${nonarch_base_libdir}/firmware/am64-mcu-m4f0_0-fw

    install -m 0644 \
        ${WORKDIR}/r5fw.out \
        ${D}${nonarch_base_libdir}/firmware/am64-main-r5f0_0-fw
}

FILES:${PN} += "${nonarch_base_libdir}/firmware/am64-mcu-m4f0_0-fw"
FILES:${PN} += "${nonarch_base_libdir}/firmware/am64-main-r5f0_0-fw"

INSANE_SKIP:${PN} += "arch"