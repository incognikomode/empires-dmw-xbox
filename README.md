# Empires: Dawn of the Modern World on Xbox One

Tools and code that turn **your own copy** of the PC strategy game **Empires: Dawn of the Modern World** (Stainless Steel Studios, 2003) into a native 64-bit app for an **Xbox One in Dev Mode**, played with a controller. It isn't an emulator: the game's 32-bit programs are converted to C and compiled again, and the parts of Windows they need (Direct3D 7 and 8, sound, music, windows, files) are written new.

![Skirmish](screenshots/skirmish.jpg)

| | |
|---|---|
| ![Campaign](screenshots/campaign.jpg) | ![Menu](screenshots/menu.jpg) |

*Taken from the Windows test build of the same code.*

**There is no game in here.** No game files, no converted game code and no licence key. You need the game yourself.

## State

On an Xbox One S a skirmish runs at about 55 pictures a second, over water 43 to 50, with a build tuned by measuring; this repository makes a normal build, which can be slower. Menus, skirmish, music and the pause menu were tested on the console; saving, loading and the start of all three campaigns only on Windows. Not tested: a whole campaign. Not working: multiplayer over the internet or a network, and the films.

## What you need

- the **GOG version** of the game, installed on your PC. `setup.sh` checks the files; no other version works
- Windows 10 or 11, and about 12 GB of free space
- Visual Studio 2022 or newer (or its Build Tools) with *Desktop development with C++* and a Windows 11 SDK, and PowerShell 7
- [Git for Windows](https://git-scm.com) (run the scripts in Git Bash), Python 3.11 or newer
- an Xbox One in Dev Mode and a USB drive with 2 GB free

## Build

```bash
bash setup.sh "C:/GOG Games/Empires Dawn of the Modern World"
bash build.sh
```

`setup.sh` also copies the entries your own installation made in the Windows registry (with your key) to `img/own.reg`, because the game looks for them. They go into your app and nowhere else.

To try it on Windows: `mkdir -p t/save; echo "600 quit 0" > t/s.txt; ./emp_pc.exe t/s.txt t/save`

## Install

1. Copy the `usb/EmpiresDMW` folder to the top level of the USB drive and plug it into the Xbox.
2. Open the Xbox Device Portal in a browser and install `xbox/out/emp.msix`. The first build makes its own signing certificate (`CN=HomeDev`) in your Windows account.
3. Start it from Dev Home.

## Controls

| Button | What it does |
|---|---|
| Left stick, right stick | pointer, scroll the map |
| A, X | select (hold and drag for a group), give an order |
| LT, RT | zoom |
| Y, View | next citizen without work, next soldier (in menus Y writes a save name) |
| RB, B, Menu | attack on the way, Esc, pause menu |
| D-pad | groups 1 to 4 (hold to make one) |

## Licence and credits

This repository is under the [GNU GPL version 3](LICENSE), because it changes GPL code.

- [xboxrecomp](https://github.com/phobos665/xboxrecomp) by its contributors (GPL-3, partly MIT and LGPL): the conversion toolkit, in the copy that [turok-evolution-recomp](https://github.com/danfreitas97/turok-evolution-recomp) (GPL-3) carries
- [minimp3](https://github.com/lieff/minimp3) (CC0) and [stb_truetype](https://github.com/nothings/stb) (public domain)

Made with a lot of help from Claude, an AI by Anthropic.

**Please don't share the finished app, the `img` folder or the `.pak` files**: they contain the game and your key. Empires: Dawn of the Modern World belongs to its owners. This is an unofficial fan project, not connected to or approved by them. The screenshots show the original game's artwork.
