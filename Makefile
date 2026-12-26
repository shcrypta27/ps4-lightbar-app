# Lightbar Studio (shcrypta) - PS4 application
# Requires: OO_PS4_TOOLCHAIN, clang, lld, python3.

SHELL := /bin/bash

ifndef OO_PS4_TOOLCHAIN
$(error OO_PS4_TOOLCHAIN is not set)
endif

TITLE      := Lightbar Studio (shcrypta)
VERSION    := 01.00
TITLE_ID   := BREW00001
CONTENT_ID := IV0000-BREW00001_00-LIGHTBARCUSTOM00

TOOLCHAIN := $(OO_PS4_TOOLCHAIN)
BIN       := $(TOOLCHAIN)/bin/linux
INTDIR    := build

CC := clang
LD := ld.lld

export DOTNET_SYSTEM_GLOBALIZATION_INVARIANT := 1

# PkgTool.Core requires OpenSSL 1.1, which is no longer shipped with ubuntu-22.04.
UBUNTU_MIRROR := http://ubuntu.com
SSL_DIR       := $(CURDIR)/$(INTDIR)/ssl
SSL_LIB       := $(SSL_DIR)/usr/lib/x86_64-linux-gnu/libssl.so.1.1

CFLAGS  := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -c -O2 -Wall -Wextra \
           -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include -isystem $(TOOLCHAIN)/include/SDL2
LDFLAGS := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x --eh-frame-hdr -L$(TOOLCHAIN)/lib \
           -lc -lm -lkernel -lSceUserService -lSceSystemService -lSceVideoOut -lScePad -lSceAudioOut -lSDL2 \
           $(TOOLCHAIN)/lib/crt1.o

MODULES := sce_module/libc.prx sce_module/libSceFios2.prx
RIGHT   := sce_sys/about/right.sprx
SYS_IMG := sce_sys/icon0.png $(wildcard sce_sys/pic1.png) $(wildcard sce_sys/pic0.png)
FILES   := eboot.bin $(RIGHT) sce_sys/param.sfo $(SYS_IMG) $(MODULES)

.PHONY: all clean
all: Lightbar_Customizer.pkg

$(INTDIR)/main.o: source/main.c
	@mkdir -p $(INTDIR)
	$(CC) $(CFLAGS) -o $@ $<

eboot.bin: $(INTDIR)/main.o
	$(LD) $(INTDIR)/main.o -o $(INTDIR)/app.elf $(LDFLAGS)
	$(BIN)/create-fself -in=$(INTDIR)/app.elf -out=$(INTDIR)/app.oelf --eboot "eboot.bin" --paid 0x3800000000000011

sce_module/%.prx:
	@mkdir -p sce_module
	cp $(TOOLCHAIN)/src/modules/$*.prx $@

$(RIGHT):
	@mkdir -p sce_sys/about
	cp $(TOOLCHAIN)/src/modules/right.sprx $@

sce_sys/icon0.png:
	@mkdir -p sce_sys
	python3 -c "import zlib,struct,math,colorsys;S=512;g=lambda d,w:math.exp(-(d/w)**2);mix=lambda a,c,k:tuple(min(255,int(a[i]+c[i]*k)) for i in range(3));px=lambda x,y:mix(mix(mix((10,12,22),(0,240,255),g(math.hypot(x-256,y-256)-200,5)),(138,43,226),g(math.hypot(x-256,y-256)-170,7)),tuple(int(255*v) for v in colorsys.hsv_to_rgb(min(max((x-136)/240,0),0.85),1,1)),g(math.hypot(max(abs(x-256)-110,0),y-256),16));raw=b''.join(b'\0'+bytes(v for x in range(S) for v in px(x,y)) for y in range(S));c=lambda t,d:struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d));open('$@','wb').write(b'\x89PNG\r\n\x1a\n'+c(b'IHDR',struct.pack('>IIBBBBB',S,S,8,2,0,0,0))+c(b'IDAT',zlib.compress(raw,9))+c(b'IEND',b''))"

sce_sys/param.sfo: Makefile
	@mkdir -p sce_sys
	$(BIN)/PkgTool.Core sfo_new $@
	$(BIN)/PkgTool.Core sfo_setentry $@ APP_TYPE --type Integer --maxsize 4 --value 1
	$(BIN)/PkgTool.Core sfo_setentry $@ APP_VER --type Utf8 --maxsize 8 --value '$(VERSION)'
	$(BIN)/PkgTool.Core sfo_setentry $@ ATTRIBUTE --type Integer --maxsize 4 --value 0
	$(BIN)/PkgTool.Core sfo_setentry $@ CATEGORY --type Utf8 --maxsize 4 --value 'gd'
	$(BIN)/PkgTool.Core sfo_setentry $@ CONTENT_ID --type Utf8 --maxsize 48 --value '$(CONTENT_ID)'
	$(BIN)/PkgTool.Core sfo_setentry $@ DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
	$(BIN)/PkgTool.Core sfo_setentry $@ PUBTOOLINFO --type Utf8 --maxsize 512 --value 'c_date=20210101,sdk_ver=05050000'
	$(BIN)/PkgTool.Core sfo_setentry $@ SYSTEM_VER --type Integer --maxsize 4 --value 84213760
	$(BIN)/PkgTool.Core sfo_setentry $@ TITLE --type Utf8 --maxsize 128 --value '$(TITLE)'
	$(BIN)/PkgTool.Core sfo_setentry $@ TITLE_ID --type Utf8 --maxsize 12 --value '$(TITLE_ID)'
	$(BIN)/PkgTool.Core sfo_setentry $@ VERSION --type Utf8 --maxsize 8 --value '$(VERSION)'

pkg.gp4: $(FILES)
	$(BIN)/create-gp4 -out $@ --content-id=$(CONTENT_ID) --files "$(FILES)"

$(SSL_LIB):
	@mkdir -p $(SSL_DIR)
	@read -r DEB_PATH DEB_SHA <<< "$$(curl -fsSL $(UBUNTU_MIRROR)/dists/focal-security/main/binary-amd64/Packages.gz | gzip -dc | awk '/^Package: libssl1\.1$$/{f=1} f && /^Filename:/{fn=$$2} f && /^SHA256:/{print fn, $$2; exit}')"; \
	test -n "$$DEB_PATH" && test -n "$$DEB_SHA"; \
	curl -fsSL -o $(INTDIR)/libssl1.1.deb "$(UBUNTU_MIRROR)/$$DEB_PATH"; \
	echo "$$DEB_SHA  $(INTDIR)/libssl1.1.deb" | sha256sum -c -; \
	dpkg-deb -x $(INTDIR)/libssl1.1.deb $(SSL_DIR)

Lightbar_Customizer.pkg: pkg.gp4 $(SSL_LIB)
	LD_LIBRARY_PATH=$(SSL_DIR)/usr/lib/x86_64-linux-gnu $(BIN)/PkgTool.Core pkg_build pkg.gp4 .
	mv $(CONTENT_ID).pkg $@

clean:
	rm -rf $(INTDIR) sce_module sce_sys/about sce_sys/param.sfo eboot.bin pkg.gp4 Lightbar_Customizer.pkg
