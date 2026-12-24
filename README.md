**English** · [Deutsch](README.de.md)

<img src="data/logo.svg" alt="MultiChat logo" width="96">

# MultiChat for OBS

Shows [MultiChat](https://github.com/Backofenkartoffell/MultiChat) right inside OBS Studio as a dock: Twitch, Kick, YouTube and TikTok chat in one place, with moderation. Your viewers don't see any of it.

![The dock: chat with a highlighted user, the top bar folds away and comes back](docs/obs-dock.gif)

- Same streamers, sign-ins, favorites and design as the app. Changes show up on both sides right away.
- The dock remembers on its own which streamer it shows, whether mod mode is on and how it is laid out.
- If the app is closed, it runs invisibly in the background as long as OBS is open.

## Install

Needs Windows and OBS Studio 32 or newer.

- **You already have MultiChat:** Settings, OBS, “Install in OBS”.
- **OBS only:** download `MultiChat-OBS-Setup.exe` from the [releases](https://github.com/Backofenkartoffell/MultiChat-OBS/releases/latest) and run it. It also installs what it needs from MultiChat.

Restart OBS afterwards. The dock is in the “Docks” menu under “MultiChat”.

## Build it yourself

Needs Visual Studio 2022 with C++, no OBS or Qt packages: `powershell -ExecutionPolicy Bypass -File bauen.ps1`. MultiChat's own build script then packs the result into both setup files.

## License

GPL-2.0-or-later, like OBS Studio. This is a private project and is not affiliated with OBS.
