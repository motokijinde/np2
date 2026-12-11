# iOS 向け np2sdl2 の Makefile
# 事前に SDL2 を iOS 用にビルドし、SDL_PREFIX にインストールしておく
# SDL2 は https://github.com/motokijinde/SDL の np2-2.32.10 ブランチを使う
# （SDL 2.32.10 に、UIScene のライフサイクルで動かす変更を Lime から取りこんだもの）
# 使い方:
#   シミュレーター: cd sdl2/iOS && make（build/np2sdl2.app ができる）
#   実機:           np2sdl2-make.xcodeproj を Xcode でビルドする
#                   （Xcode がこの Makefile を DEVICE=1 で呼んでプログラムだけ作らせ、アプリにまとめて署名する）

ROOT := ../..
include ../MacOSX/srcs.mk

# Mac 専用のもの（Cocoa の画面・USB 機器・シリアル）を外し、iOS 用の main.m を使う
# USB 機器とシリアルは iOS 用の misc/usbdev.h・misc/tty.h（常に未接続）で置き換える
SRCS := $(filter-out \
	$(ROOT)/sdl2/MacOSX/np2sdl2/main.m \
	$(ROOT)/sdl2/MacOSX/np2sdl2/newdiskdlg.m \
	$(ROOT)/sdl2/MacOSX/np2sdl2/misc/usbdev.cpp \
	$(ROOT)/sdl2/MacOSX/np2sdl2/misc/tty.cpp, $(SRCS)) \
	$(ROOT)/sdl2/iOS/main.m \
	$(ROOT)/sdl2/iOS/vpad.c \
	$(ROOT)/sdl2/iOS/vkbd.m \
	$(ROOT)/sdl2/iOS/vicon.m \
	$(ROOT)/sdl2/iOS/winmng.m

MIN_IOS := 15.0
BUNDLE_ID ?= com.yourcompany.np2sdl2
ifeq ($(DEVICE),1)
SDK := iphoneos
TRIPLE := arm64-apple-ios$(MIN_IOS)
SDL_PREFIX ?= $(HOME)/Developer/GitHub/SDL2/install-ios
BUILD := build/device
else
SDK := iphonesimulator
PLATFORM := iPhoneSimulator
TRIPLE := arm64-apple-ios$(MIN_IOS)-simulator
SDL_PREFIX ?= $(HOME)/Developer/GitHub/SDL2/install-iossim
BUILD := build
endif
TARGET := -target $(TRIPLE) -isysroot $(shell xcrun --sdk $(SDK) --show-sdk-path)
CC := xcrun --sdk $(SDK) clang
CXX := xcrun --sdk $(SDK) clang++

INCS := -I. -I../MacOSX/np2sdl2 -I.. -I$(ROOT) $(addprefix -I$(ROOT)/,cbus common embed embed/menu embed/menubase generic i286c io mem sound vram) -I$(SDL_PREFIX)/include/SDL2
COMMON := $(TARGET) -O2 -include compiler.h $(INCS) -Wno-everything -MMD -MP
# -MMD で、取りこんでいるファイル（.h や sysmenu.str など）を変えたときも作り直す
CFLAGS := -std=gnu99 $(COMMON)
CXXFLAGS := -std=gnu++11 $(COMMON)
OBJCFLAGS := -fobjc-arc $(COMMON)
LDLIBS := -L$(SDL_PREFIX)/lib -lSDL2main -lSDL2 -lz \
	$(addprefix -framework ,AudioToolbox AVFoundation CoreAudio CoreBluetooth CoreGraphics CoreMotion CoreVideo Foundation Metal OpenGLES QuartzCore UIKit) \
	-weak_framework GameController -weak_framework CoreHaptics

OBJDIR := $(BUILD)/obj
OBJS := $(patsubst $(ROOT)/%,$(OBJDIR)/%.o,$(SRCS))
APP := $(BUILD)/np2sdl2.app

ifeq ($(DEVICE),1)
all: $(BUILD)/np2sdl2
else
all: $(APP)
endif

-include $(OBJS:.o=.d)

$(OBJDIR)/%.c.o: $(ROOT)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/%.cpp.o: $(ROOT)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJDIR)/%.m.o: $(ROOT)/%.m
	@mkdir -p $(dir $@)
	$(CC) $(OBJCFLAGS) -c $< -o $@

$(BUILD)/np2sdl2: $(OBJS)
	$(CXX) $(TARGET) $(OBJS) $(LDLIBS) -o $@

$(APP): $(BUILD)/np2sdl2 Info.plist font/font.tmp font/OFL.txt LICENSE-lime.txt
	mkdir -p $@
	cp $(BUILD)/np2sdl2 Icon.png Icon-72.png font/font.tmp font/OFL.txt LICENSE-lime.txt $@/
	sed -e 's/$${EXECUTABLE_NAME}/np2sdl2/g' \
	    -e 's/com.yourcompany.$${PRODUCT_NAME:identifier}/$(BUNDLE_ID)/g' \
	    -e 's/$${PRODUCT_NAME}/np2sdl2/g' \
	    Info.plist > $@/Info.plist
	# 今の iOS で全画面表示にし、「ファイル」アプリから書類フォルダに ROM やディスクを入れられるようにする
	plutil -insert UILaunchScreen -dictionary $@/Info.plist
	plutil -insert MinimumOSVersion -string $(MIN_IOS) $@/Info.plist
	plutil -insert UIFileSharingEnabled -bool YES $@/Info.plist
	plutil -insert LSSupportsOpeningDocumentsInPlace -bool YES $@/Info.plist
	plutil -insert CFBundleSupportedPlatforms -array $@/Info.plist
	plutil -insert CFBundleSupportedPlatforms.0 -string $(PLATFORM) $@/Info.plist
	codesign --force -s - $@

clean:
	rm -rf build

.PHONY: all clean
