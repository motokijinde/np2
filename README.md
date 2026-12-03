English | [日本語](README.ja.md)

# Neko Project II (np2) ver.0.86 for Apple Silicon

This is a modified version of the SDL2 port of "Neko Project II" (np2), an emulator of NEC's PC-9800 series (PC-9801 and others), so that it runs on Apple Silicon (M1 or later) Macs.
It also adds several features that make it easier to use on a Mac.

> [!NOTE]
> This is an unofficial modified version. It is not affiliated with the original authors of Neko Project II (NP2 developer team).
> Please do not send questions about this version to the original authors.

> [!NOTE]
> This English README was translated from the [Japanese README](README.ja.md) with the help of AI. If anything is unclear or wrong, please let us know in Issues.

![Booting up to the title screen of Toushin Toshi II (AliceSoft's free release)](docs/images/np2_boot.gif)

| Item | Details |
|---|---|
| Based on | Tag `VER_0_86` of the official np2 SVN |
| Version of this build | 0.86-applesilicon-0.02 (the last number goes up with each release of this build; the first release, `v0.86-applesilicon`, counts as 0.01) |
| Supported OS | The released app requires macOS 26 (Tahoe) or later |
| Supported CPU | Apple Silicon (M1 or later) |
| Tested on | Apple Silicon Macs |

## Contents

- [Changes](#changes)
- [Requirements](#requirements)
- [Download and install](#download-and-install)
- [Building from source](#building-from-source)
- [Usage](#usage)
- [Gamepad settings](#gamepad-settings)
- [Changed files](#changed-files)
- [Release notes](#release-notes)
- [License and copyright](#license-and-copyright)

## Changes

### Main: builds and runs on Apple Silicon Macs

- Added a `Makefile` that builds with `make` alone, without Xcode (`sdl2/MacOSX/Makefile`)
- The list of sources was taken from the original Xcode project (`np2sdl2.xcodeproj`) and put in `srcs.mk`
- Builds as a native Apple Silicon (arm64) app (no Rosetta)
- Builds against SDL2 from Homebrew and bundles it inside the app, so the released app runs on Macs without Homebrew or SDL2
- Fixed code that did not build with newer SDL2 headers (`sound/sndcsec.c`, `sound/sndcsec.h`)

### Extras: added and fixed features

#### Mouse support

In the original SDL2 port, mouse handling was only a placeholder that always reported "not moving, no buttons pressed". It now actually works.

- Left-click the emulator screen to capture the mouse into the emulator (the Mac cursor disappears)
- While captured, mouse movement and the left/right buttons are sent to the PC-98 as its mouse
- To release the mouse, do one of the following:
  - Click the middle mouse button (wheel)
  - Press F12 (when "F12 = Mouse" is selected in the "Keyboard" menu)
  - Press F11 to open the menu

#### Japanese file names are shown

Fixed Japanese file names showing up as "?" in the disk image selection screen and other places.
Non-ASCII characters are drawn using the glyphs of the PC-98 font (`font.rom`) that np2 loads.

#### Switch between window and fullscreen

"Window" and "Fullscreen" in the "Screen" menu, which could not be selected before, now work.

#### CRT-style scanlines

Added a new "Shaders" tab to "Screen option..." with a "Scanlines" option. When it is on, horizontal stripes (scanlines) like an old CRT are drawn over the screen.
The lines fade smoothly between light and dark, so uneven line thickness is hard to notice even at non-integer scales such as fullscreen. You can change the strength with "Ratio" right below it.
Also, on Retina displays, the screen is now drawn at the display's real resolution.

#### Choose the window size

Added "Size x1" and "Size x2" to the "Screen" menu.

#### Smooth scaling

Added "Smooth" to the "Shaders" tab of "Screen option...". When it is on, the picture is scaled up with sharp pixels to the nearest integer multiple, and only the remaining fraction is smoothed (sharp bilinear). When used together with scanlines, only the horizontal direction is smoothed so the scanlines do not blur.

#### Save states

Added a "Stat" menu. As in the Windows version, you can save the emulator's state to 10 slots and load it later.

Also, "Resume" in "Emulate" → "Configure..." (which restores the state from when you last quit) now starts normally without an error when there is no saved file yet.

#### Create new disk images

"NewDisk..." in the "Emulate" menu, which could not be selected before, now works. You can create the following disk images from a Mac save panel.

| Format | Details |
|---|---|
| HDI (SASI HDD) | SASI hard disk (5MB, 10MB, 15MB, 20MB, 30MB, 40MB) |
| NHD (HDD) | Hard disk (5MB to 512MB) |
| D88 (Floppy) | Floppy disk (2DD, 2HD, 1.44MB; you can also give the disk a name) |

New disk images are unformatted. Format them inside the emulator with MS-DOS `FORMAT`.

> [!TIP]
> With [HDI Explorer](https://github.com/motokijinde/hdi_explorer), you can also format them on the Mac.

#### Gamepad support

In the original SDL2 port, joystick handling was only a placeholder that always reported "nothing pressed".
You can now play with a gamepad connected to the Mac.

- The D-pad and buttons can be assigned to the PC-98 joystick, mouse buttons, or keyboard keys
- Each of the left and right sticks can act as the joystick, the mouse, or the cursor keys
- The settings screen looks the same as np2's other settings screens

See [Gamepad settings](#gamepad-settings) for details.

## Requirements

- An Apple Silicon (M1 or later) Mac
- To use the released app, macOS 26 (Tahoe) or later (it is built on macOS 26; to use it on an older macOS, build it from source on that Mac)
- PC-9801 ROM files (`bios.rom`, `itf.rom`, `font.rom`, etc.)

SDL2 is included in the app, so you do not need to install it separately.

> [!IMPORTANT]
> ROM files are not distributed. Please use ROMs dumped from your own PC-9801.

## Download and install

1. Download the latest zip from [Releases](../../releases) on GitHub
2. Open the zip and put `np2sdl2.app` in any folder you like
3. Put the ROM files **in the same folder as `np2sdl2.app`**

```
any folder/
├── np2sdl2.app
├── bios.rom
├── itf.rom
├── font.rom
└── np2.cfg      ← created automatically when you quit np2 (stores your settings)
```

np2 reads the ROM files from the folder where `np2sdl2.app` is, and saves its settings file (`np2.cfg`) there too.
If you move only the app to the `Applications` folder, it can no longer find the ROMs, so keep it in the same folder as the ROMs.

### First launch

The released app is not notarized by Apple, so macOS shows a warning that it cannot be opened the first time.
Follow these steps once to allow it.

1. Double-click `np2sdl2.app`, and when the warning appears, click "Done" to close it
2. Open "System Settings" → "Privacy & Security"
3. Near the bottom, next to ""np2sdl2.app" was blocked to protect your Mac", click "Open Anyway"
4. In the confirmation that appears, click "Open Anyway" again and enter your Mac password

After that, you can launch it with a normal double-click.

## Building from source

Xcode is not required. You only need the Xcode Command Line Tools and SDL2 from Homebrew.

1. If you do not have the Command Line Tools, install them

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

When the build finishes, you get `sdl2/MacOSX/build/np2sdl2.app`.
During the build, SDL2 from Homebrew is copied into the app (`Contents/Frameworks`), the app is changed to load that copy, and the app is signed again.

- You can rebuild while np2 is running. The new version is used after you restart np2
- The `Makefile` does not track header file changes. If you change a header, delete the `build/obj` folder and build again

## Usage

Basic usage is the same as the original Neko Project II. This section mainly covers what is different in this version.

### Opening the menu

np2's menu appears inside the emulator screen, not in the Mac menu bar.

- **Right-click** the emulator screen
- Press **F11**

If the mouse is captured by the emulator, release it first with a middle click, or use F11.

### Inserting disk images

- Floppy: "FDD1" or "FDD2" → "Open..." in the menu
- Hard disk: "HDD" → "SASI1" etc. → "Open..." in the menu

Japanese file names are shown as they are in the disk image selection screen.
After changing a hard disk, reset with "Emulate" → "Reset".

### Using the mouse

1. Left-click the emulator screen to capture the mouse
2. Moving and clicking the mouse now works as the PC-98's mouse
3. To go back to using the Mac, click the middle mouse button

When "F12 = Mouse" is selected in "Device" → "Keyboard", F12 also toggles capture on and off.

### Fullscreen

Choose "Fullscreen" in the "Screen" menu to fill the whole screen. To go back, choose "Window".

### Changing the window size

Choose "Size x1" (640×400) or "Size x2" (1280×800) in the "Screen" menu. The setting is saved in `np2.cfg`.

### Showing scanlines

Open "Screen option..." from the "Screen" menu, check "Scanlines" in the "Shaders" tab, and click "OK" to show scanlines. The setting is saved in `np2.cfg`.

- Scanlines are visible when the screen is shown at 2x or larger (on a Retina display, they are visible even at x1)
- You can change the strength from 0 to 100 with "Ratio" right below "Scanlines" (default: 50)
- Scanlines are hidden while the menu is open

### Smooth scaling

Check "Smooth" in the "Shaders" tab of "Screen option..." and click "OK" to smooth the picture when it is scaled up. The setting is saved in `np2.cfg`.

- It has an effect when the screen is scaled up (Size x2, fullscreen, Retina displays, etc.)
- At an exact integer scale such as x2, it looks the same as without smoothing
- When used together with scanlines, only the horizontal direction is smoothed
- While the menu is open, the screen is shown with sharp pixels, without smoothing, so the text is easy to read

### Saving and loading the state (save states)

Choose "Save 0" to "Save 9" in the "Stat" menu to save the current state to a slot. Choose "Load 0" to "Load 9" to go back to a saved state.

- Saved files are created in the same folder as `np2sdl2.app`, named `np2sdl2.s00` to `np2sdl2.s09`
- Saving to the same slot overwrites it
- If saving fails (for example, when the Mac is out of free space), "Couldn't save" is shown. The state previously saved in that slot is kept
- Loading a slot that has not been saved yet shows "Couldn't restart"

> **Warning: the contents of disks are not saved**
>
> A save state only stores the state of the PC-98 itself (memory, etc.). The contents of floppy and HDD disk images are not saved.
>
> For example, if you do the following, what the PC-98 thinks is on the disk and what is actually on the disk no longer match.
>
> 1. Save with "Save 0"
> 2. Save inside the game (this writes to the disk)
> 3. Go back to step 1 with "Load 0"
>
> If you keep playing in this mismatched state and the game writes to the disk, the data in the disk image may be corrupted. Back up important disk images before using save states.

### Creating a new disk image

1. Choose "Emulate" → "NewDisk..."
2. In "Format:" at the bottom of the save panel, choose HDI, NHD, or D88
3. Choose the size or floppy type, set the name and location, and save

Format the new disk image inside the emulator before using it.

## Gamepad settings

Open the settings screen with "Device" → "Keyboard" → "Gamepad option...".
Settings are saved in `np2.cfg` when you click "OK".

- Tested with the 8BitDo Ultimate 2 Wireless
- Other gamepads supported by SDL2 (Xbox and PlayStation style controllers, etc.) should work the same way
- You can connect and disconnect the gamepad while np2 is running
- While np2's menu or a settings screen is open, gamepad input is not sent to the PC-98

### Buttons tab (button assignments)

![Buttons tab](docs/images/np2_pad_buttons.png)

A picture of the gamepad is at the top left, the list of buttons at the bottom left, and the list of actions on the right.

1. In the list at the bottom left, select the button you want to change. You can also select it by pressing the button on the gamepad (the selected button is outlined in pink in the picture)
2. From the list on the right, choose what the button does
3. Click "OK" to save

You can assign the following actions.

| Type | Details |
|---|---|
| (none) | Does nothing |
| Joy Up / Down / Left / Right | Up/down/left/right on the PC-98 joystick |
| Joy Trigger 1 / 2 | Triggers (buttons) on the PC-98 joystick |
| Mouse Left / Right | Left/right buttons on the PC-98 mouse |
| Key ... | Keys on the PC-98 keyboard (ESC, RETURN, SPACE, function keys, letters, numbers, symbols, etc.) |
| Ten ... | Keys on the PC-98 numeric keypad |

**Rapid fire**: Available only when the button is assigned to "Joy Trigger 1" or "Joy Trigger 2". When checked, the trigger fires repeatedly while you hold the button.

**Use gamepad**: Uncheck it to stop using the gamepad.

The default assignments are:

| Button | Assignment |
|---|---|
| D-pad | Joystick up/down/left/right |
| A / B | Trigger 1 / Trigger 2 |
| X / Y | Trigger 1 / Trigger 2 (rapid fire) |
| LB / RB | Mouse left / right button |
| Back | ESC key |
| Start | RETURN key |
| Others | None |

### Sticks tab (stick behavior)

![Sticks tab](docs/images/np2_pad_sticks.png)

You can choose what each of the left and right sticks does when tilted.

| Option | Details |
|---|---|
| None | Does nothing |
| Joystick | Up/down/left/right on the PC-98 joystick |
| Mouse | Moves the PC-98 mouse (the speed depends on how far you tilt the stick) |
| Cursor keys | The PC-98 cursor keys (↑↓←→) |

By default, the left stick is "Joystick" and the right stick is "Mouse".

**Mouse speed**: Sets how fast the stick moves the mouse, from 1 to 20 (default: 5).

## Changed files

Files changed or added from the original `VER_0_86`.

| File | Details |
|---|---|
| `sdl2/MacOSX/Makefile` | Added. Makefile that builds without Xcode and bundles SDL2 into the app |
| `sdl2/MacOSX/srcs.mk` | Added. List of sources to build |
| `sdl2/MacOSX/np2sdl2/newdiskdlg.h`, `newdiskdlg.m` | Added. Save panel for creating new disk images |
| `sdl2/dlgpad.h`, `dlgpad.c` | Added. Gamepad settings screen |
| `sdl2/joymng.h`, `joymng.c` | Gamepad input handling |
| `sdl2/mousemng.h`, `mousemng.c` | Mouse capture and input handling |
| `sdl2/fontmng.c` | Drawing Japanese characters from the font ROM |
| `sdl2/scrnmng.h`, `scrnmng.c` | Switching between window and fullscreen, window scale, scanlines, smooth scaling, Retina support |
| `sdl2/sysmenu.c`, `sysmenu.res`, `sysmenu.str` | New menu items, and enabling items that could not be used |
| `sdl2/taskmng.c` | Event handling for the mouse, gamepad, F12 key, and window |
| `sdl2/np2.h`, `np2.c`, `ini.c` | Settings for the gamepad, scanlines, smooth scaling, and window scale, with their defaults and saving. Saving and loading save states, and starting normally with Resume when there is no saved file |
| `embed/menu/dlgscr.c` | Added the "Shaders" tab to "Screen option...", with scanlines on/off and strength, and smooth scaling on/off |
| `sdl2/MacOSX/np2sdl2/np2sdl2-Info.plist` | Setting for drawing at the real resolution on Retina displays, and the version of this build |
| `np2ver.h` | Version number of this build (shown in the About screen) |
| `embed/menu/dlgabout.h`, `dlgabout.c` | Wider About screen so the version number fits |
| `sound/sndcsec.h`, `sndcsec.c` | Fixes for building with newer SDL2 |

## Release notes

### 0.86-applesilicon-0.02

- Added the "Stat" menu for save states (10 slots). If saving fails, "Couldn't save" is shown and the previous save is kept
- Added the "Shaders" tab to "Screen option...", with scanlines on/off and strength, and smooth scaling on/off (both off by default)
- Added "Size x1" and "Size x2" to the "Screen" menu
- On Retina displays, the screen is now drawn at the real resolution
- Fixed the screen staying stretched or squashed after switching between full screen and window
- When "Resume" is on and there is no saved file yet, the emulator now starts normally instead of showing an error
- The About screen now shows the version of this build
- Split the README into English (README.md) and Japanese (README.ja.md)

### 0.86-applesilicon-0.01 (`v0.86-applesilicon`)

- First public release

## License and copyright

- Neko Project II is copyrighted by its original authors (NP2 developer team)
  - Official site: http://www.yui.ne.jp/np2/
  - Source: http://amethyst.yui.ne.jp/svn/pc98/np2/
- The original `VER_0_86` source does not include a license document. Please follow the distribution terms of the original Neko Project II when using or redistributing this version
- Please treat the parts added or changed in this version under the same terms as the original Neko Project II
- The SDL2 bundled in the app is distributed under the [zlib license](https://www.libsdl.org/license.php) (© Sam Lantinga). The full license text is in `Contents/Resources/SDL2-LICENSE.txt` inside the app

This version comes with no warranty. The modifier is not responsible for any damage caused by its use (including corrupted disk images). Always back up important disk images before use.

The PC-9800 series (PC-9801, PC-9821, etc.) are personal computers made by NEC Corporation.

Modified by: © 2026 JINDE
