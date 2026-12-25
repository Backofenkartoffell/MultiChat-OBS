[English](README.md) · **Deutsch**

<img src="data/logo.svg" alt="MultiChat-Logo" width="96">

# MultiChat für OBS

Zeigt [MultiChat](https://github.com/Backofenkartoffell/MultiChat) direkt in OBS Studio: Twitch-, Kick-, YouTube- und TikTok-Chat an einem Ort, mit Moderation. Die Zuschauer sehen davon nichts.

![OBS Studio mit drei MultiChat-Docks rechts: Events mit Subs, Bits, Kicks und einem Raid, darunter das Mod-Protokoll, daneben der Chat](docs/de/obs-docks.png)

**Drei Docks:** Chat, Events (Subs, Bits, Kicks, Raids) und Mod-Protokoll. Jedes platzierst du, wo du willst.

![Das Dock: Chat mit hervorgehobenem Nutzer, die obere Leiste wird weg- und wieder aufgeklappt](docs/de/obs-dock.gif)

- Dieselben Streamer, Anmeldungen und Favoriten wie in der App. Änderungen sind sofort auf beiden Seiten da.
- Welchen Streamer sie zeigen, ihr Design, ob Mod an ist und die Aufteilung merken sich die Docks selbst.
- Ist die App zu, läuft sie unsichtbar im Hintergrund, solange OBS offen ist.

## Installieren

Braucht Windows und OBS Studio 32 oder neuer.

- **Du hast MultiChat schon:** Einstellungen, OBS, „In OBS installieren“.
- **Nur für OBS:** `MultiChat-OBS-Setup.exe` bei den [Releases](https://github.com/Backofenkartoffell/MultiChat-OBS/releases/latest) herunterladen und starten. Was es von MultiChat braucht, bringt es mit.

Danach OBS neu starten. Die Docks findest du im Menü „Docks“: „MultiChat“, „MultiChat Events“ und „MultiChat Mod-Protokoll“. Rastet eins nicht ein, nimm dort den Haken bei „Docks sperren“ weg.

## Selbst bauen

Braucht Visual Studio 2022 mit C++, aber keine OBS- oder Qt-Pakete: `powershell -ExecutionPolicy Bypass -File bauen.ps1`. Das Bauskript von MultiChat packt das Ergebnis dann in beide Setup-Dateien.

## Lizenz

GPL-2.0-or-later, wie OBS Studio. Privates Projekt, gehört nicht zu OBS.
