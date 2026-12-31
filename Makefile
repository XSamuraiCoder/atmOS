# atmOS 2: a Flash App and its installer. "make" writes bin/ATMOS.8xp and bin/atmOS.*.8xv;
# send those and clibs.8xg ("make clibs"), then run ATMOS. Needs CEdev's cedev-config on PATH.
.DEFAULT_GOAL := all

NAME = atmOS
DESCRIPTION = "atmOS 2"
ICON = build/icon.png
APPLICATION = YES
APPLICATION_DESCRIPTION = "atmOS 2"
BINDIR = bin
APPVAR_PREFIX = ATMOS
APPVAR_SPLIT_SIZE = 65200

CFLAGS = -Wall -Wextra -Oz
CXXFLAGS = -Wall -Wextra -Oz

include $(shell cedev-config --makefile)

CLIBS_URL = https://github.com/CE-Programming/libraries/releases/latest/download/clibs.8xg
CLIBS = $(BINDIR)/clibs.8xg

.PHONY: all appvars installer clibs plugins release
all: appvars installer

appvars: target
	$(Q)$(CONVBIN) -j 8ek -i $(call QUOTE_ARG,$(BINDIR)/$(NAME).8ek) -k 8xv-split -m $(APPVAR_SPLIT_SIZE) -o $(call QUOTE_ARG,$(BINDIR)/atmOS.8xv) -n $(APPVAR_PREFIX)

installer:
	$(Q)$(MAKE) -C installer NAME=ATMOS BINDIR=../$(BINDIR)

clibs: $(CLIBS)

# the example plugins, in bin/plugins/
plugins:
	$(Q)$(MAKE) -C plugins

# everything to hand out, in bin/atmOS2.zip
release: all clibs plugins
	$(Q)python3 build/make_release.py

$(CLIBS):
	curl -fL --create-dirs -o $@ $(CLIBS_URL)
