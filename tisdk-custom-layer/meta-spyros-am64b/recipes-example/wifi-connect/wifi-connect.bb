SUMMARY = "Custom Userspace Wi-Fi App using CMake"

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=1f60a1ce268fcd75f4e477e74da9206b"

DEPENDS += "wpa-supplicant"

SRC_URI = " \
    file://CMakeLists.txt \
    file://main.c \
    file://wpa_control/wifi_connect.cpp \
    file://wpa_control/wifi_connect.h \
    file://server_app/server_app.cpp \
    file://server_app/server_app.h \
    file://rproc_app/rproc_app.cpp \
    file://rproc_app/rproc_app.h \
    file://movement_tracker/movement_tracker.cpp \
    file://movement_tracker/movement_tracker.h \
    file://board_temp/board_temp.c \
    file://board_temp/board_temp.h \
    file://LICENSE \
"

S = "${WORKDIR}"

inherit cmake