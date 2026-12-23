TITLE := Lightbar Studio (shcrypta)
VERSION := 01.00
TITLE_ID := BREW00001
CONTENT_ID := IV0000-BREW00001_00-LIGHTBARCUSTOM00
TOOLCHAIN := $(OO_PS4_TOOLCHAIN)
PROJDIR := source
INTDIR := build
CDIR := linux
CC ?= clang
LD ?= ld.lld
LIBS := -lc -lm -lkernel -lSceUserService -lSceSystemService -lSceVideoOut -lScePad -lSceAudioOut -lSDL2
CFLAGS := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -c -O2 -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include -I$(TOOLCHAIN)/include/SDL2
LDFLAGS := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x --eh-frame-hdr -L$(TOOLCHAIN)/lib $(LIBS) $(TOOLCHAIN)/lib/crt1.o

.PHONY: all clean
all: Lightbar_Customizer.pkg

$(INTDIR):
	mkdir -p $(INTDIR) sce_sys/about sce_module

$(INTDIR)/main.o: $(PROJDIR)/main.c | $(INTDIR)
	$(CC) $(CFLAGS) -o $@ $<

$(INTDIR)/app.elf: $(INTDIR)/main.o
	$(LD) $^ -o $@ $(LDFLAGS)

eboot.bin: $(INTDIR)/app.elf
	$(TOOLCHAIN)/bin/$(CDIR)/create-fself -in=$< -out=$(INTDIR)/app.oelf --eboot $@ --paid 0x3800000000000011

sce_sys/about/right.sprx: | $(INTDIR)
	cp $$(find $(TOOLCHAIN) -name "right.sprx" | head -n 1) $@

sce_module/libc.prx: | $(INTDIR)
	cp $$(find $(TOOLCHAIN) -name "libc.prx" | head -n 1) $@

sce_module/libSceFios2.prx: | $(INTDIR)
	cp $$(find $(TOOLCHAIN) -name "libSceFios2.prx" | head -n 1) $@

sce_sys/icon0.png: | $(INTDIR)
	python3 -c "import zlib,struct,math; w,h=512,512; rows=[]; [rows.append(b'\x00'+b''.join((bytes([0,240,255]) if 145<=math.hypot(x-256,y-256)<=158 else (bytes([138,43,226]) if 115<=math.hypot(x-256,y-256)<=125 else (bytes([min(255,int(x*0.5)),220,255]) if 242<=y<=270 and 155<=x<=357 else bytes([10,12,22])))) for x in range(w))) for y in range(h)]; raw=b''.join(rows); chk=lambda t,d:struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d)&0xffffffff); open('$@','wb').write(b'\x89PNG\r\n\x1a\n'+chk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+chk(b'IDAT',zlib.compress(raw))+chk(b'IEND',b''))"

sce_sys/param.sfo: | $(INTDIR)
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_new $@
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ APP_TYPE --type Integer --maxsize 4 --value 1
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ APP_VER --type Utf8 --maxsize 8 --value '$(VERSION)'
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ ATTRIBUTE --type Integer --maxsize 4 --value 0
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ CATEGORY --type Utf8 --maxsize 4 --value gd
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ CONTENT_ID --type Utf8 --maxsize 48 --value '$(CONTENT_ID)'
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ PUBTOOLINFO --type Utf8 --maxsize 512 --value 'c_date=20210101,sdk_ver=05050000'
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ SYSTEM_VER --type Integer --maxsize 4 --value 0x05050000
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ TITLE --type Utf8 --maxsize 128 --value '$(TITLE)'
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ TITLE_ID --type Utf8 --maxsize 12 --value '$(TITLE_ID)'
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ VERSION --type Utf8 --maxsize 8 --value '$(VERSION)'

pkg.gp4: eboot.bin sce_sys/param.sfo sce_sys/icon0.png sce_sys/about/right.sprx sce_module/libc.prx sce_module/libSceFios2.prx
	$(TOOLCHAIN)/bin/$(CDIR)/create-gp4 -out $@ --content-id=$(CONTENT_ID) --files "eboot.bin sce_sys/about/right.sprx sce_sys/param.sfo sce_sys/icon0.png sce_module/libSceFios2.prx sce_module/libc.prx"

Lightbar_Customizer.pkg: pkg.gp4
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core pkg_build $< .
	mv -f $(CONTENT_ID).pkg $@

clean:
	rm -rf build eboot.bin pkg.gp4 sce_sys/param.sfo sce_sys/icon0.png sce_sys/about sce_module *.pkg
