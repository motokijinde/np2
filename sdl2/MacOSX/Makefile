# Apple Silicon (M1) 向け np2sdl2 ビルド用 Makefile（Xcode 不要・Homebrew の SDL2 を使用し、アプリに同梱する）
# 使い方: cd sdl2/MacOSX && make

ROOT := ../..
include srcs.mk

SDL_CFLAGS := $(shell sdl2-config --cflags | sed 's|/SDL2||')
SDL_LIBS := $(shell sdl2-config --libs)
# アプリに同梱する SDL2（Homebrew がない Mac でも動くように）
SDL_DYLIB := $(shell sdl2-config --prefix)/lib/libSDL2-2.0.0.dylib
SDL_LICENSE := $(shell sdl2-config --prefix)/LICENSE.txt

INCS := -I./np2sdl2 -I.. -I$(ROOT) $(addprefix -I$(ROOT)/,cbus common embed embed/menu embed/menubase generic i286c io mem sound vram)
COMMON := -O2 -include np2sdl2/compiler.h $(INCS) $(SDL_CFLAGS) -Wno-everything
CFLAGS := -std=gnu99 $(COMMON)
CXXFLAGS := -std=gnu++11 $(COMMON)
OBJCFLAGS := -fobjc-arc $(COMMON)
LDLIBS := $(SDL_LIBS) -lz -framework Cocoa -framework IOKit

OBJDIR := build/obj
OBJS := $(patsubst $(ROOT)/%,$(OBJDIR)/%.o,$(SRCS))
APP := build/np2sdl2.app

all: $(APP)

$(OBJDIR)/%.c.o: $(ROOT)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/%.cpp.o: $(ROOT)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJDIR)/%.m.o: $(ROOT)/%.m
	@mkdir -p $(dir $@)
	$(CC) $(OBJCFLAGS) -c $< -o $@

build/np2sdl2: $(OBJS)
	$(CXX) $(OBJS) $(LDLIBS) -o $@

$(APP): build/np2sdl2
	mkdir -p $@/Contents/MacOS $@/Contents/Resources $@/Contents/Frameworks
	cp build/np2sdl2 $@/Contents/MacOS/np2sdl2.new
	# SDL2 をアプリの中から読むようにする
	install_name_tool -change "$$(otool -L build/np2sdl2 | awk '/libSDL2/ {print $$1}')" \
	    @executable_path/../Frameworks/libSDL2-2.0.0.dylib $@/Contents/MacOS/np2sdl2.new
	mv -f $@/Contents/MacOS/np2sdl2.new $@/Contents/MacOS/np2sdl2
	install -m 644 $(SDL_DYLIB) $@/Contents/Frameworks/libSDL2-2.0.0.dylib
	install_name_tool -id @executable_path/../Frameworks/libSDL2-2.0.0.dylib \
	    $@/Contents/Frameworks/libSDL2-2.0.0.dylib
	install -m 644 $(SDL_LICENSE) $@/Contents/Resources/SDL2-LICENSE.txt
	cp np2sdl2/np2.icns $@/Contents/Resources/
	sed -e 's/$${EXECUTABLE_NAME}/np2sdl2/g' \
	    -e 's/$${PRODUCT_NAME:rfc1034identifier}/np2sdl2/g' \
	    -e 's/$${PRODUCT_NAME}/np2sdl2/g' \
	    -e 's/$${MACOSX_DEPLOYMENT_TARGET}/11.0/g' \
	    np2sdl2/np2sdl2-Info.plist > $@/Contents/Info.plist
	# 書き換えたので署名し直す（Finder が付ける情報が残っていると署名できないので消す）
	xattr -cr $@
	codesign --force --deep -s - $@

.PHONY: all
