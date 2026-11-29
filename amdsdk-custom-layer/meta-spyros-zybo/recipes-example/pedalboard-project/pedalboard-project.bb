SUMMARY = "Custom Userspace Electric guitar effects codec App using CMake"

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=1f60a1ce268fcd75f4e477e74da9206b"

DEPENDS += "pedalboard-ip"

SRC_URI = " \
    file://CMakeLists.txt \
    file://main.c \
    file://i2c_codec/i2c_codec.c \
    file://i2c_codec/i2c_codec.h \
    file://pedalboard_cli/pedalboard_cli.c \
    file://pedalboard_cli/pedalboard_cli.h \
    file://LICENSE \
"

S = "${WORKDIR}"

inherit cmake