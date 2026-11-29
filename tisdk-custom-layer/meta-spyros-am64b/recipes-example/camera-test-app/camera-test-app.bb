SUMMARY = "Custom Userspace Wi-Fi App using CMake"

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=1f60a1ce268fcd75f4e477e74da9206b"

DEPENDS += "opencv"

SRC_URI = " \
    file://CMakeLists.txt \
    file://main.cpp \
    file://LICENSE \
    file://best.onnx \
"

S = "${WORKDIR}"

inherit cmake

do_install:append() {
    install -d ${D}${datadir}/camera-test-app
    install -m 0644 ${WORKDIR}/best.onnx ${D}${datadir}/camera-test-app/best.onnx
}