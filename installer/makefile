# The installer program (built by the top Makefile).
NAME ?= ATMOS
DESCRIPTION ?= "atmOS installer"
ARCHIVED ?= NO
TARGETOBJ ?= INSTALL.obj
TARGETTMP ?= INSTALL.o
TARGETMAP ?= INSTALL.map
APPVAR_SPLIT_SIZE ?= 65200
CFLAGS ?= -Wall -Wextra -Oz
CFLAGS += -DAPPVAR_SPLIT_SIZE=$(APPVAR_SPLIT_SIZE)

include $(shell cedev-config --makefile)
