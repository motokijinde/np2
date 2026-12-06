English | [日本語](README.ja.md)

# Neko Project II (np2) ver.0.86 for Apple Silicon

A modified version of the SDL2 port of Neko Project II (np2), an emulator for NEC's PC-9800 series (PC-9801 and others), that runs natively on Apple Silicon (M1 or later) Macs.
It also adds a few features that make it more comfortable to use on a Mac.

> [!NOTE]
> This is an unofficial modified version and is not affiliated with the authors of Neko Project II (NP2 developer team).
> Please do not contact the Neko Project II authors about this version.

> [!NOTE]
> This English README was translated from the [Japanese README](README.ja.md) with the help of AI. If anything is unclear or wrong, please let us know in Issues.

![Booting up to the title screen of Toushin Toshi II (AliceSoft's free release)](docs/images/np2_boot.gif)

| Item | Details |
|---|---|
| Based on | Tag `VER_0_86` of the official np2 SVN |
| Version | 0.86-applesilicon-0.04 (the last number goes up with each release) |
| Supported OS | macOS 26 (Tahoe) or later (for the prebuilt app) |
| Supported CPU | Apple Silicon (M1 or later) |

## Contents

- [Changes](#changes)
- [Requirements](#requirements)
- [Download and install](#download-and-install)
- [About ROM files](#about-rom-files)
- [Building from source](#building-from-source)
- [Usage](#usage)
- [Gamepad settings](#gamepad-settings)
- [Changed files](#changed-files)
- [Release notes](#release-notes)
- [License and copyright](#license-and-copyright)

## Changes

This section summarizes what differs from the original np2. For a list of the files that were changed, see [Changed files](#changed-files).

### Main: builds and runs on Apple Silicon Macs

- Added a `Makefile` so the app can be built with just `make`, without Xcode (`sdl2/MacOSX/Makefile`)
- The list of source files was extracted from the original np2 Xcode project (`np2sdl2.xcodeproj`) into `sdl2/MacOSX/srcs.mk`
- Builds as a native Apple Silicon (arm64) app, so it runs without Rosetta
- Builds against SDL2 from Homebrew and bundles it in the app
- Fixed code that failed to compile with newer SDL2 headers (`sound/sndcsec.c`, `sound/sndcsec.h`)

### Extras: new and fixed features

Follow the links for details on how to use each feature.

| Feature | What's new |
|---|---|
| [Mouse](#using-the-mouse) | Use your Mac's mouse as the PC-98 mouse |
| [Gamepad](#gamepad-settings) | Use a gamepad connected to your Mac as the PC-98 joystick, mouse, and keyboard |
| [Save states](#save-states) | Save the emulator state to one of 10 slots and restore it later |
| [Resume](#resume) | With "Resume" on, np2 now starts normally even when `np2sdl2.sav` doesn't exist |
| [Creating disk images](#creating-a-new-disk-image) | Create blank disk images (HDI, NHD, D88) |
| [Fullscreen](#fullscreen) | Switch between windowed and fullscreen mode |
| [Window size](#changing-the-window-size) | Choose a window size of 640×400 or 1280×800 |
| [Scanlines](#showing-scanlines) | Overlay CRT-style scanlines on the screen |
| [Smooth scaling](#smooth-scaling) | Smooth the image when it is scaled up |
| Retina displays | Render at full native resolution on Retina displays |
| [Japanese file names](#inserting-disk-images) | Show Japanese file names in the disk image file dialog |

## Requirements

To run this version, you need:

- An Apple Silicon (M1 or later) Mac
- macOS 26 (Tahoe) or later. The prebuilt app is built on macOS 26 and won't run on earlier versions. To use an earlier version of macOS, [build from source](#building-from-source) on that Mac
- A PC-98 font file (np2 starts without one, but kanji won't be displayed. See [About ROM files](#about-rom-files))

SDL2 is bundled with the app, so you don't need to install it separately.

## Download and install

This section explains how to download the prebuilt app (`np2sdl2.app`) and set it up with your ROM files.

1. Download the latest zip from [Releases](../../releases) on GitHub
2. Extract the zip and move `np2sdl2.app` to a folder of your choice. This README calls this folder "the np2 folder"
3. Put your ROM files in the np2 folder (see [About ROM files](#about-rom-files) for which ones you need)

The np2 folder should look like this:

```
np2 folder/
├── np2sdl2.app
├── bios.rom     ← BIOS (optional)
├── sound.rom    ← sound board ROM (optional)
├── 2608_bd.wav  ← rhythm sound file (also 2608_sd, 2608_top, 2608_hh, 2608_tom, 2608_rim)
├── FONT.ROM     ← font file
└── np2.cfg      ← settings file (created automatically when you quit np2)
```

### First launch

The prebuilt app is notarized by Apple, so you can open it with a double-click. The first time you open it, macOS may ask whether to open an app downloaded from the internet; click "Open".

Apps from 0.86-applesilicon-0.02 and earlier aren't notarized, so macOS will say they can't be opened. Please use the latest version.

## About ROM files

This section describes the ROM files (the BIOS, the sound board ROM and the font file) and the rhythm sound files.

> [!IMPORTANT]
> ROM files are not included. Please use ROMs dumped from your own PC-9801.

### The BIOS (`bios.rom`, `itf.rom`) is optional

np2 has built-in code that emulates the PC-98 BIOS, so it works without `bios.rom`. With `bios.rom`, it behaves more like real hardware.

`itf.rom` is not used.

### The sound board ROM (`sound.rom`) is optional

np2 looks for the sound board ROM in the following order, depending on the board selected in "Device" → "SoundBoard".

1. The file named after the board (see the table below)
2. `sound.rom`

| Board | File checked first |
|---|---|
| PC-9801-14 | `sound14.rom` |
| PC-9801-26K, Sound Orchestra, Sound Orchestra-V | `sound26.rom` |
| PC-9801-86, PC-9801-26K + 86, PC-9801-86 + ADPCM | `sound86.rom` |
| PC-9801-118 | `sound118.rom` |
| Speak board, Spark board | `soundSPB.rom` |

If neither file exists, np2 fills in a minimal substitute, so it still works.

### Rhythm sound files (`2608_*.wav`)

Boards such as the PC-9801-86 have a rhythm sound source (drum sounds such as bass drum and snare). np2 loads these sounds from the following six WAV files.

| File | Sound |
|---|---|
| `2608_bd.wav` | Bass drum |
| `2608_sd.wav` | Snare drum |
| `2608_top.wav` | Cymbal |
| `2608_hh.wav` | Hi-hat |
| `2608_tom.wav` | Tom |
| `2608_rim.wav` | Rim shot |

A sound whose file is missing will not play. In games that use the rhythm sound source, the drums will be missing.

The boards with a rhythm sound source are PC-9801-86, PC-9801-26K + 86, PC-9801-86 + ADPCM, PC-9801-118, Speak board and Spark board in "Device" → "SoundBoard". The default is PC-9801-86.

### Where to put the ROM files and rhythm sound files

np2 looks for the BIOS, the sound board ROM and the rhythm sound files in the np2 folder. To keep them in a different folder, set `biospath=` in `np2.cfg` to that folder.

`biospath=` does not apply to font files. Even if you set `biospath=`, np2 looks for font files in the np2 folder. To use a font file in a different folder, set `fontfile=` in `np2.cfg` to that file.

If you put all the files in the np2 folder, you don't need to edit `np2.cfg`.

### Font file (`FONT.ROM`, `FONT.BMP`, `font.tmp`)

At startup, np2 looks for a font file in the following order. Entries higher in the list take priority.

1. The file specified by `fontfile=` in `np2.cfg`
2. `FONT.BMP` in the np2 folder
3. `FONT.ROM` in the np2 folder
4. `font.tmp` in the np2 folder (np2 generates it if it doesn't exist)

A font from real hardware can be used either as `FONT.ROM` (the raw ROM dump) or as `FONT.BMP` (converted to np2's BMP format).

np2 starts without a font file, but the `font.tmp` it generates contains no kanji and looks quite different from a real PC-98.

#### If you don't have a font from real hardware

Use a font file made with [pc98-fontmaker](https://github.com/motokijinde/pc98-fontmaker). It is made from the free font DotGothic16 and includes kanji and kana.

1. Download [pc98-fontmaker](https://github.com/motokijinde/pc98-fontmaker) ("Code" → "Download ZIP" on its GitHub page)
2. Copy `prebuilt/font.tmp` from it into the np2 folder. If np2 has already generated a `font.tmp`, overwrite it
3. Start np2

Because `font.tmp` comes last in the search order, a `FONT.BMP` or `FONT.ROM` from real hardware will take priority if you add one later.

## Building from source

This section explains how to build `np2sdl2.app` from the source in this repository. You don't need Xcode itself, only the Xcode Command Line Tools and SDL2 from Homebrew.

1. Install the Command Line Tools if you haven't already

   ```bash
   xcode-select --install
   ```

2. Install SDL2

   ```bash
   brew install sdl2
   ```

3. Go to the `sdl2/MacOSX` folder and run `make`

   ```bash
   cd sdl2/MacOSX
   ```

   ```bash
   make
   ```

When the build finishes, `sdl2/MacOSX/build/np2sdl2.app` is created.

### Build notes

- During the build, the `Makefile` copies Homebrew's SDL2 into `np2sdl2.app` (`Contents/Frameworks`), updates the app to use that copy, and re-signs it
- You can rebuild while np2 is running. The new build takes effect the next time you start np2
- The `Makefile` doesn't track changes to header files. After changing a header file, delete the `sdl2/MacOSX/build/obj` folder and rebuild

## Usage

This section covers the features that differ from the original np2. Everything else works the same way.

Settings you change in the menu or in settings dialogs are saved to `np2.cfg` and kept the next time you start np2.

### Opening the menu

The np2 menu appears inside the emulator window, not in the Mac menu bar. To open it, either:

- **Right-click** the emulator window, or
- Press **F11**

While the mouse is captured as the PC-98 mouse (see [Using the mouse](#using-the-mouse)), right-clicks go to the PC-98, so right-clicking won't open the menu.

### Inserting disk images

- Floppy disk: "FDD1" or "FDD2" → "Open..."
- Hard disk: "HDD" → "SASI1", etc. → "Open..."

After swapping a hard disk image, reset with "Emulate" → "Reset".

Japanese file names are also shown in the file dialog, using the font file that np2 loaded.

### Using the mouse

Left-click the emulator window to capture the mouse, so it works as the PC-98 mouse.

- While the mouse is captured, the Mac cursor is hidden, and mouse movement and left/right clicks are sent to the PC-98
- To release the mouse and go back to the Mac, click the middle button (wheel). Opening the menu with F11 also releases it
- If "F12 = Mouse" is selected under "Device" → "Keyboard", F12 also toggles mouse capture

### Fullscreen

Choose "Screen" → "Fullscreen" to fill the entire Mac screen. To go back to a window, choose "Screen" → "Window".

### Changing the window size

Choose "Screen" → "Size x1" (640×400) or "Screen" → "Size x2" (1280×800).

On Retina displays, the actual rendering resolution is twice that (1280×800 for "Size x1", 2560×1600 for "Size x2").

### Showing scanlines

You can overlay CRT-style scanlines on the emulator window.

1. Open "Screen" → "Screen option..."
2. On the "Shaders" tab, check "Scanlines"
3. Click "OK"

- Scanlines are visible when the screen is scaled up 2× or more (on Retina displays, even at "Size x1")
- Adjust their intensity from 0 to 100 with "Ratio", just below "Scanlines" (default: 50)
- Scanlines are hidden while the menu is open

### Smooth scaling

You can smooth out jagged pixels when the emulator window is scaled up.

1. Open "Screen" → "Screen option..."
2. On the "Shaders" tab, check "Smooth"
3. Click "OK"

- The image is scaled with sharp pixels up to the largest whole-number multiple, and only the remaining fraction is smoothed. This makes a difference at non-integer scales such as fullscreen; at an exact integer scale like "Size x2", the result looks the same as without smoothing
- When combined with scanlines, only horizontal smoothing is applied, so the scanlines stay crisp
- While the menu is open, the screen is shown without smoothing so the text stays easy to read

### Save states

Save states let you save the emulator's state to a file and return to it later. There are 10 save slots, numbered 0 to 9.

- Choose "Stat" → "Save 0"–"Save 9" to save the current state to a slot
- Choose "Stat" → "Load 0"–"Load 9" to restore the state saved in a slot

Slot files are saved in the np2 folder as `np2sdl2.s00`–`np2sdl2.s09`.

- Saving to a slot overwrites whatever was in it
- If saving fails (for example, if your Mac runs out of disk space), "Couldn't save" is shown and the slot's previous contents are kept
- Loading an empty slot shows "Couldn't restart"

> **Caution: disk image contents are not saved**
>
> A save state stores only the state of the PC-98 itself (memory, etc.), not the contents of floppy or hard disk images.
>
> For example, the following sequence leaves the PC-98's view of a disk image out of sync with what is actually on it:
>
> 1. Save with "Stat" → "Save 0"
> 2. Save your game in-game (this writes to the disk image)
> 3. Go back to step 1 with "Stat" → "Load 0"
>
> If you keep playing in this state and the game writes to the disk image, the disk image may become corrupted. Always back up important disk images.

### Resume

Resume saves the emulator's state when you quit np2 and restores it the next time you start it. Turn it on with "Resume" in "Emulate" → "Configure...".

- The state is saved to `np2sdl2.sav` in the np2 folder
- In the original np2, starting with Resume on and no `np2sdl2.sav` caused an error. This version starts normally

### Creating a new disk image

"Emulate" → "NewDisk..." creates a blank disk image in one of these formats:

| Format | Details |
|---|---|
| HDI (SASI HDD) | SASI hard disk (5, 10, 15, 20, 30, or 40 MB) |
| NHD (HDD) | Hard disk (5–512 MB) |
| D88 (Floppy) | Floppy disk (2DD, 2HD, or 1.44 MB; you can also set a disk name) |

1. Choose "Emulate" → "NewDisk..."
2. A Mac save panel opens. Choose a format from "Format:" at the bottom
3. Choose the capacity or floppy type, enter a name and location, and save

New disk images are unformatted. Format them inside the emulator with the MS-DOS `FORMAT` command.

> [!TIP]
> [HDI Explorer](https://github.com/motokijinde/hdi_explorer) can also format them on your Mac.

## Gamepad settings

This section describes the gamepad settings dialog. Open it with "Device" → "Keyboard" → "Gamepad option...".

- Tested with the 8BitDo Ultimate 2 Wireless
- Other gamepads supported by SDL2 (Xbox and PlayStation controllers, etc.) should work too
- A gamepad connected while np2 is running can be used right away, without restarting np2
- Gamepad input is not sent to the PC-98 while the np2 menu or a settings dialog is open

### Buttons tab (button assignments)

![Buttons tab](docs/images/np2_pad_buttons.png)

The tab shows a gamepad diagram at the top left, the list of buttons at the bottom left, and the list of actions you can assign on the right.

1. Select the button you want to change in the bottom-left list. You can also select it by pressing that button on the gamepad (the selected button is outlined in pink in the diagram)
2. Choose an action for it from the list on the right
3. Click "OK" to save

Actions you can assign:

| Type | Details |
|---|---|
| (none) | Nothing |
| Joy Up / Down / Left / Right | Up, down, left, or right on the PC-98 joystick |
| Joy Trigger 1 / 2 | PC-98 joystick triggers (buttons) |
| Mouse Left / Right | PC-98 mouse left/right button |
| Key ○○ | A key on the PC-98 keyboard (ESC, RETURN, SPACE, function keys, letters, numbers, symbols, etc.) |
| Ten ○○ | A key on the PC-98 numeric keypad |

**Rapid fire**: Available only for buttons assigned to "Joy Trigger 1" or "Joy Trigger 2". When checked, holding the button fires the trigger repeatedly.

**Use gamepad**: Uncheck to disable gamepad input.

Default assignments:

| Button | Assignment |
|---|---|
| D-pad | Joystick up/down/left/right |
| A / B | Trigger 1 / Trigger 2 |
| X / Y | Trigger 1 / Trigger 2 (rapid fire) |
| LB / RB | Left / right mouse button |
| Back | ESC key |
| Start | RETURN key |
| Others | None |

### Sticks tab (stick actions)

![Sticks tab](docs/images/np2_pad_sticks.png)

Choose what each stick does when you tilt it.

| Option | Details |
|---|---|
| None | Nothing |
| Joystick | Up, down, left, or right on the PC-98 joystick |
| Mouse | Moves the PC-98 mouse (the farther you tilt, the faster it moves) |
| Cursor keys | PC-98 cursor keys (↑↓←→) |

By default, the left stick is set to "Joystick" and the right stick to "Mouse".

**Mouse speed**: How fast a stick moves the mouse, from 1 to 20 (default: 5).

## Changed files

Files changed or added from the original np2:

| File | Details |
|---|---|
| `sdl2/MacOSX/Makefile` | New. Builds without Xcode and bundles SDL2 in the app |
| `sdl2/MacOSX/srcs.mk` | New. List of source files to build (extracted from the original np2 Xcode project) |
| `sdl2/MacOSX/np2sdl2/newdiskdlg.h`, `newdiskdlg.m` | New. Save panel for creating disk images |
| `sdl2/MacOSX/np2sdl2/main.m` | Looks for ROM files in the app's original location, even when the downloaded app is opened |
| `sdl2/dlgpad.h`, `dlgpad.c` | New. Gamepad settings dialog |
| `sdl2/joymng.h`, `joymng.c` | Gamepad input |
| `sdl2/mousemng.h`, `mousemng.c` | Mouse capture and input |
| `sdl2/fontmng.c` | Draws Japanese text using the font file that np2 loaded |
| `sdl2/scrnmng.h`, `scrnmng.c` | Windowed/fullscreen switching, window scale, scanlines, smooth scaling, Retina support |
| `sdl2/sysmenu.c`, `sysmenu.res`, `sysmenu.str` | New menu items, and enabling items that were previously unavailable |
| `sdl2/taskmng.c` | Event handling for the mouse, gamepad, F12 key, and window |
| `sdl2/np2.h`, `np2.c`, `ini.c` | Settings for the gamepad, scanlines, smooth scaling, and window scale (defaults and saving). Saving and loading save states, and starting normally when Resume is on and `np2sdl2.sav` doesn't exist |
| `embed/menu/dlgscr.c` | Adds the "Shaders" tab to "Screen option..." for scanlines (on/off and intensity) and smooth scaling (on/off) |
| `sdl2/MacOSX/np2sdl2/np2sdl2-Info.plist` | Setting for rendering at full native resolution on Retina displays, and the version of this build |
| `np2ver.h` | Version of this build (shown in the About screen) |
| `embed/menu/dlgabout.h`, `dlgabout.c` | Widens the About screen to fit the version of this build |
| `sound/sndcsec.h`, `sndcsec.c` | Fixes for building with newer SDL2 |

## Release notes

### 0.86-applesilicon-0.04

- Fixed ROM files in the same folder (font file, BIOS, etc.) not being loaded when opening the downloaded app (this happened in 0.03)

### 0.86-applesilicon-0.03

- The prebuilt app is now notarized by Apple, so macOS no longer says it can't be opened the first time
- Fixed full-width spaces in file names showing as "?" (for example, on the screen for choosing a disk image)

### 0.86-applesilicon-0.02

- Added the "Stat" menu for save states (10 slots). If saving fails, "Couldn't save" is shown and the previous save is kept
- Added a "Shaders" tab to "Screen option..." for turning scanlines (Scanlines) on and off and setting their intensity, and for turning smooth scaling (Smooth) on and off (both off by default)
- Added "Size x1" and "Size x2" to the "Screen" menu
- Now renders at full native resolution on Retina displays
- Fixed the screen staying stretched or squashed after switching between fullscreen and windowed mode
- With "Resume" on, np2 now starts normally even when `np2sdl2.sav` doesn't exist
- The About screen now shows the version of this build
- Split the README into English (README.md) and Japanese (README.ja.md)

### 0.86-applesilicon-0.01 (`v0.86-applesilicon`)

- First release

## License and copyright

- Neko Project II is copyrighted by its authors (NP2 developer team). The source code carries the notice "Copyright by Yui/Studio Milmake 1999-2003"
  - Official site: http://www.yui.ne.jp/np2/
  - Source: http://amethyst.yui.ne.jp/svn/pc98/np2/
  - Terms of use (Japanese): http://www.retropc.net/yui/np2copy.html
- The `VER_0_86` source this version is based on doesn't include a license document, but the terms of use page above sets out the terms. In summary:
  - Personal use is unrestricted
  - The source code is under the modified BSD license
  - The core and the Windows / Mac OS 9 parts carry no obligation to show the copyright notice when redistributed. The SDL2 port (`sdl2/`) used by this version is neither, so this README shows the copyright notice
  - If you redistribute binaries for commercial purposes, the authors ask you to contact them in advance
- Parts added or changed in this version are provided under the same modified BSD license as Neko Project II
- The SDL2 library bundled with the app is distributed under the [zlib license](https://www.libsdl.org/license.php) (© Sam Lantinga). The full license text is included in the app at `Contents/Resources/SDL2-LICENSE.txt`

This version is provided without warranty. The modifier accepts no responsibility for any damage resulting from its use (including corrupted disk images). Always back up important disk images before use.

The PC-9800 series (PC-9801, PC-9821, etc.) are products of NEC Corporation.

Modifications: © 2026 JINDE
