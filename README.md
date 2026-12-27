# SvR2007-NX

A Switch port of WWE SmackDown vs. Raw 2007 (Xbox 360, USA/Europe version).

**Installer: https://seaman-271.github.io/SvR2007-NX/**

The game's code is translated to C++ and compiled for the Switch, with a deko3d renderer. It isn't an
emulator. It's built on
[renut_nx_ultimate_base](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base) and
[WWE-SVR2007-RECOMP](https://github.com/nefariousjosiah/WWE-SVR2007-RECOMP).

You need your own disc image of the game. The installer builds the `.nro` from it in your browser. There's no
game code or data here and no `.nro` to download, because a built `.nro` has the game's code in it. Please
don't share yours.

This is a fan project and has nothing to do with WWE, THQ, Yuke's, Microsoft or Nintendo.

## What works

I've played single matches, entrances and a six-man Armageddon Hell in a Cell on a real Switch at stock
clocks. I haven't tried season mode, the create modes or multiplayer much, so there may be bugs there I
haven't seen.

- 60 FPS in menus and matches, 30 FPS in entrances like the original. 60 FPS entrances are an option, see
  [Performance](#performance)
- 720p in handheld and 1080p in the dock
- If the frame rate drops in a match or entrance, the port tries to keep the game at normal speed instead
  of slowing it down
- Switch button prompts and a Pro Controller picture in the controls screen. Xbox prompts are still there
  as an option
- A confirms and B cancels in menus. In matches the buttons are by position, as on an Xbox controller, or
  by letter if you prefer
- Buttons can be remapped for each player, and single Joy-Cons work held sideways
- The background blur is off by default and can be turned on
- Anisotropic filtering, MSAA and dynamic resolution options
- Option to unlock everything without changing your save
- Option to skip the intros
- English and Italian
- The storage device question is skipped, and achievements are removed
- Text that said Xbox 360 or Xbox Live now says Nintendo Switch

Online play doesn't work.

If something breaks, open an issue and attach the files in `switch/svr2007-nx/logs/rex`.

## Performance

- **Entrance pyro:** if you turn on 60 FPS entrances, pyro effects drop the frame rate at stock clocks.
  Either set entrances back to 30 FPS or overclock. The setting is in `switch/svr2007-nx/svr2007.toml`:

  ```toml
  svr_60fps = false
  ```

- Matches with six wrestlers, like Hell in a Cell, are the heaviest and can drop below 60.
- MSAA costs GPU time and is off by default. With it on, the port can't draw pyro and smoke at half
  resolution, so entrances get slower too.
- Dynamic resolution is off by default. Turning it on lowers the resolution when the GPU can't keep up.

## Setup

You need a Switch that can run homebrew, about 8 GB free on the SD card, and a disc image of the USA/Europe
version as an `.iso`.

1. Open the [installer](https://seaman-271.github.io/SvR2007-NX/) on a computer and choose your `.iso`. It
   stays on your computer.
2. Press **Build** and keep the tab open. It takes about 15 minutes on a fast computer and needs about
   16 GB of memory. The first time it also downloads about 60 MB of build tools.
3. Save it. In Chrome and Edge, **Write to SD card** puts everything in place. In any browser,
   **Download .zip** gives you a zip to unpack to the top of the SD card. Both take the game's files out of the
   disc image for you.
4. Hold R while opening a game to get the homebrew menu, then start the port. It doesn't have enough memory
   when started from the album.

The first time a new effect shows up there can be a short stutter while its shader compiles. It's saved
after that.

To update, build again and replace `switch/svr2007-nx/svr2007-nx.nro`. Your saves and settings stay.

## Settings

Hold Minus to open the settings menu. Everything else is in `switch/svr2007-nx/svr2007.toml`, with a comment
for each option. Delete the file to get the defaults back.

### If it doesn't work

- **"This is a different game or version":** it needs the Xbox 360 disc of the USA/Europe version.
- **A build step crashed:** the browser ran out of memory. Close other tabs and programs, choose fewer
  parallel jobs and build again.

## Credits

- [ChanseyIsTheBest](https://github.com/ChanseyIsTheBest) for
  [renut_nx_ultimate_base](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base), which this port is
  built on
- [nefariousjosiah](https://github.com/nefariousjosiah) for
  [WWE-SVR2007-RECOMP](https://github.com/nefariousjosiah/WWE-SVR2007-RECOMP): the recompilation setup for
  this game, its fixes and the blur option
- [JohnJames29](https://github.com/JohnJames29) for the
  [NX-Controller-Integration-Guide](https://github.com/JohnJames29/NX-Controller-Integration-Guide), used for
  the controls and the Pro Controller picture
- [Ekmeian](https://www.steamgriddb.com/profile/76561199169549375) for the
  [icon](https://www.steamgriddb.com/grid/850126)
- [StevensND](https://github.com/StevensND) for
  [nfsmw-nx-installer](https://github.com/StevensND/nfsmw-nx-installer), which the web installer is based on,
  and [nfsmw-nx](https://github.com/StevensND/nfsmw-nx), whose Switch layer the base uses

Everyone else whose work is in here is listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Licence

GPL-3.0, see [LICENSE](LICENSE). Some parts have their own licence, listed in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
