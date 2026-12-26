**English** · [Deutsch](README.de.md)

<img src="data/logo.svg" alt="MultiChat logo" width="96">

# MultiChat OBS Tools

Shows [MultiChat](https://github.com/Backofenkartoffell/MultiChat) right inside OBS Studio: Twitch, Kick, YouTube and TikTok chat in one place, with moderation. Your viewers don't see any of it.

![OBS Studio with three MultiChat docks on the right: events with subs, bits, Kicks and a raid, the mod log below, and the chat](docs/obs-docks.png)

**Three docks:** chat, events (subs, bits, Kicks, raids) and mod log. Place each one wherever you like.

![The dock: chat with a highlighted user, the top bar folds away and comes back](docs/obs-dock.gif)

- Same streamers, sign-ins and favorites as the app. Changes show up on both sides right away.
- The docks remember on their own which streamer they show, their design, whether mod mode is on and how the chat is laid out.
- If the app is closed, it runs invisibly in the background as long as OBS is open.

## Chat on stream

![OBS Studio with the theme MultiChat Dark: the menu Multichat Dockmanager is open, the scene shows the chat and the viewer count](docs/obs-tools.png)

Add a source with “+” and pick “MultiChat”: the chat appears in your scene with a transparent background. The source's properties let you choose

- which streamer's chat it shows
- platform icons, time, badges, colored names, subs, donations and raids
- censoring insults: recognized ones turn into asterisks (it won't catch every one)
- hiding commands and names, bots for example, and making messages disappear after a while
- font size, colors, background and shadow

![The properties of the source: preview, streamer, what to show and what to hide](docs/obs-source.png)

Changes show up right away. Sample messages help you set it up while the chat is quiet. Mod tools and highlights never appear there, and deleted messages disappear.

The “MultiChat Viewers” source shows the live viewer count: all platforms together, separately or both, with your own text after it. Twitch only reveals it if you are signed in to Twitch in MultiChat.

## Multichat Dockmanager

OBS remembers only one dock arrangement. The “Multichat Dockmanager” menu at the top of OBS saves as many as you like, for example one for streaming and one for recording, and switches between them with two clicks. A layout holds position and size of all docks, not just MultiChat's, which ones are visible, detached docks and the size of the OBS window. The last switch can be undone.

## Themes for OBS

“MultiChat Dark”, “MultiChat Light” and “MultiChat OLED” are in OBS under Settings, Appearance.

## Install

Needs Windows and OBS Studio 32 or newer.

- **You already have MultiChat:** Settings, OBS, “Install in OBS”.
- **OBS only:** download `MultiChat-OBS-Setup.exe` from the [releases](https://github.com/Backofenkartoffell/MultiChat-OBS-Tools/releases/latest) and run it. It also installs what it needs from MultiChat.

Restart OBS afterwards. The docks are in the “Docks” menu: “MultiChat”, “MultiChat Events” and “MultiChat Mod Log”. If one won't snap into place, untick “Lock Docks” there.

## Build it yourself

Needs Visual Studio 2022 with C++, no OBS or Qt packages: `powershell -ExecutionPolicy Bypass -File bauen.ps1`. MultiChat's own build script then packs the result into both setup files.

## License

GPL-2.0-or-later, like OBS Studio. This is a private project and is not affiliated with OBS.
