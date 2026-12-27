# Cry of Fear on Xbox

The tools and code to build **Cry of Fear** as a native 64-bit app for an **Xbox One in Dev Mode**, with a controller. **You need your own copy of the game**, which is [free on Steam](https://store.steampowered.com/app/223710/Cry_of_Fear/).

![The lake](screenshots/lake.jpg)
*Captured from an Xbox One S*

| | |
|---|---|
| ![Main menu](screenshots/menu.jpg) | ![The college](screenshots/college.jpg) |
| ![A street at night](screenshots/street.jpg) | ![The subway](screenshots/subway.jpg) |

## What's in here, and what isn't

This repository has **no game files, no game code and no ready-made app**. It holds only what was written for the port, plus two small patches. `setup.sh` downloads the rest from its own authors:

- [ReCoF](https://github.com/caixax/ReCoF): the game code
- [Xash3D FWGS](https://github.com/FWGS/xash3d-fwgs): the open source engine
- SDL2, RapidJSON, stb and miniaudio

Written for the port:

- `port/gl11`: OpenGL on top of Direct3D 11, because the Xbox has no OpenGL
- `port/uwp`: the Xbox app, controller support, and stand-ins for the parts of Windows and SDL the game expects
- `port/sound.cpp` and others: replacements for closed libraries the game used
- `patches`: changes for 64-bit and for running the game on Xash3D

## State

Tested on an Xbox One S:

- all 94 story maps load, at about 54 fps (1600x900)
- saving, loading, the inventory and the in-game computers work

A complete playthrough hasn't been done yet. To fit the small Dev Mode storage, only the main story and the Doctor story are copied. Co-op, custom campaigns and bonus maps are left out, and there are no Steam achievements.

## Controls

| Button | Action | Button | Action |
|---|---|---|---|
| A | Use | RT / LT | Attack / aim |
| B | Dodge | RB | Special attack |
| X | Reload | LB | Jump |
| Y | Inventory | Left stick click | Sprint |
| D-pad left, up, right | Quick slots | Right stick click | Crouch |
| D-pad down | Flashlight | View | Objectives |
| Menu | Pause | | |

In menus the left stick moves the pointer and A clicks.

## Build

You need Windows, Git Bash, Python 3, PowerShell 7, the Visual Studio C++ build tools and Windows SDK 10.0.26100.

```bash
bash setup.sh     # once: downloads and patches everything
bash build.sh     # makes work/build/Cof.msix
```

The first build creates a self-signed certificate (`CN=HomeDev`) in your Windows account to sign the package.

## Install on the Xbox

1. Put the console in Dev Mode and turn on **Remote Access** in Dev Home, without a password (the script has no login).
2. Make the smaller copy of your own game files (about 1.4 GB), then install the app and send them:

```bash
python port/uwp/pack.py "C:/Program Files (x86)/Steam/steamapps/common/Cry of Fear"
python port/uwp/deploy.py <xbox-ip> --data
```

If the upload is interrupted, run the last command again and it continues. For later updates, leave out `--data`.

## Licence and credits

The code written for this port is under the [MIT License](LICENSE). That doesn't cover what `setup.sh` downloads or what you build from it:

- ReCoF contains code from the Half-Life SDK and Paranoia, and code reconstructed from Cry of Fear that belongs to its original authors. See [its licence](https://github.com/caixax/ReCoF/blob/main/LICENSE).
- Xash3D FWGS is under the GPL version 3. The lines quoted from each project in `patches` stay under that project's terms.
- `port/gl11/glext.h` is by the Khronos Group (MIT).

Please build your own copy and **don't share the finished package**: these licences don't allow it to be passed on as a whole.

Cry of Fear is by Team Psykskallar. This is an unofficial fan project, not affiliated with or endorsed by Team Psykskallar, Valve or Microsoft. The screenshots show the original game's artwork, which belongs to its authors.
