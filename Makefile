TITLE := Lightbar Customizer
VERSION := 1.00
TITLE_ID := LBCU00001
CONTENT_ID := IV0000-LBCU00001_00-LIGHTBARCUSTOM00
TOOLCHAIN := $(OO_PS4_TOOLCHAIN)
PROJDIR := source
INTDIR := build
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Linux)
CDIR := linux
CC ?= clang
LD ?= ld.lld
else
CDIR := macos
CC ?= clang
LD ?= ld.lld
endif
ORBIS_INC := $(shell dirname $$(dirname $$(find $(TOOLCHAIN) -name Kernel.h | head -n 1)))
LIBS := -lc -lkernel -lSceUserService -lSceVideoOut -lScePad -lSDL2
CFLAGS := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -c -O2 -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include -I$(TOOLCHAIN)/include/SDL2 -I$(ORBIS_INC)
LDFLAGS := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x --eh-frame-hdr -L$(TOOLCHAIN)/lib $(LIBS) $(TOOLCHAIN)/lib/crt1.o
.PHONY: all clean
all: Lightbar_Customizer.pkg
$(INTDIR):
	mkdir -p $(INTDIR) sce_sys
$(INTDIR)/main.o: $(PROJDIR)/main.c | $(INTDIR)
	$(CC) $(CFLAGS) -o $@ $<
$(INTDIR)/app.elf: $(INTDIR)/main.o
	$(LD) $^ -o $@ $(LDFLAGS)
eboot.bin: $(INTDIR)/app.elf
	$(TOOLCHAIN)/bin/$(CDIR)/create-fself -in=$< -out=$(INTDIR)/app.oelf --eboot $@ --paid 0x3800000000000011
sce_sys/param.sfo:
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_new $@
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ APP_TYPE --type Integer --maxsize 4 --value 1
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ APP_VER --type Utf8 --maxsize 8 --value '$(VERSION)'
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ ATTRIBUTE --type Integer --maxsize 4 --value 0
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ CATEGORY --type Utf8 --maxsize 4 --value gd
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ CONTENT_ID --type Utf8 --maxsize 48 --value '$(CONTENT_ID)'
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ TITLE --type Utf8 --maxsize 128 --value '$(TITLE)'
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ TITLE_ID --type Utf8 --maxsize 12 --value '$(TITLE_ID)'
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ VERSION --type Utf8 --maxsize 8 --value '$(VERSION)'
pkg.gp4: eboot.bin sce_sys/param.sfo sce_sys/icon0.png
	$(TOOLCHAIN)/bin/$(CDIR)/create-gp4 -out $@ --content-id=$(CONTENT_ID) --files "$^"
Lightbar_Customizer.pkg: pkg.gp4
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core pkg_build $< .
clean:
	rm -rf build eboot.bin pkg.gp4 Lightbar_Customizer.pkg
