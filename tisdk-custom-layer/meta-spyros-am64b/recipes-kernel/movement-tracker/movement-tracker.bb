SUMMARY = "Movement tracker kernel module"
LICENSE = "GPL-2.0-only"
LIC_FILES_CHKSUM = "file://${COREBASE}/meta/files/common-licenses/GPL-2.0-only;md5=801f80980d171dd6425610833a22dbe6"

SRC_URI = "file://movement_tracker.c \
           file://movement_tracker.h \
           file://Makefile"

inherit module

S = "${WORKDIR}"