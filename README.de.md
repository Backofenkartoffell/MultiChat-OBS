[English](README.md) · **Deutsch**

<img src="data/logo.svg" alt="MultiChat-Logo" width="96">

# MultiChat OBS Tools

Zeigt [MultiChat](https://github.com/Backofenkartoffell/MultiChat) direkt in OBS Studio: Twitch-, Kick-, YouTube- und TikTok-Chat an einem Ort, mit Moderation. Die Zuschauer sehen davon nichts.

![OBS Studio mit drei MultiChat-Docks rechts: Events mit Subs, Bits, Kicks und einem Raid, darunter das Mod-Protokoll, daneben der Chat](docs/de/obs-docks.png)

**Drei Docks:** Chat, Events (Subs, Bits, Kicks, Raids) und Mod-Protokoll. Jedes platzierst du, wo du willst.

![Das Dock: Chat mit hervorgehobenem Nutzer, die obere Leiste wird weg- und wieder aufgeklappt](docs/de/obs-dock.gif)

- Dieselben Streamer, Anmeldungen und Favoriten wie in der App. Änderungen sind sofort auf beiden Seiten da.
- Welchen Streamer sie zeigen, ihr Design, ob Mod an ist und die Aufteilung merken sich die Docks selbst.
- Ist die App zu, läuft sie unsichtbar im Hintergrund, solange OBS offen ist.

## Chat im Stream

![OBS Studio im Design MultiChat Dark: Das Menü Multichat Dockmanager ist offen, die Szene zeigt Chat und Zuschauerzahl](docs/de/obs-tools.png)

Füge mit „+“ eine Quelle hinzu und wähle „MultiChat“: Der Chat erscheint durchsichtig in deiner Szene. In den Eigenschaften der Quelle stellst du ein:

- von welchem Streamer der Chat kommt
- Plattform-Zeichen, Uhrzeit, Abzeichen, farbige Namen, Subs, Spenden und Raids
- Beleidigungen zensieren: Erkannte werden zu Sternchen (es wird nicht jede erkannt)
- Befehle und Namen ausblenden, zum Beispiel Bots, und Nachrichten nach einer Weile verschwinden lassen
- Schriftgröße, Farben, Hintergrund und Schatten

![Die Eigenschaften der Quelle: Vorschau, Streamer, was angezeigt und was ausgeblendet wird](docs/de/obs-quelle.png)

Änderungen siehst du sofort. Beispiel-Nachrichten helfen beim Einrichten, solange im Chat nichts los ist. Mod-Werkzeuge und Markierungen erscheinen dort nie, und gelöschte Nachrichten verschwinden.

Die Quelle „MultiChat Zuschauer“ zeigt, wie viele gerade zusehen: alle Plattformen zusammen, einzeln oder beides, mit eigenem Text dahinter. Twitch verrät das nur, wenn du in MultiChat bei Twitch angemeldet bist.

## Multichat Dockmanager

OBS merkt sich nur eine Anordnung der Docks. Das Menü „Multichat Dockmanager“ oben in OBS speichert beliebig viele, zum Beispiel eine für den Stream und eine für Aufnahmen, und wechselt mit zwei Klicks zwischen ihnen. Zu einem Layout gehören Lage und Größe aller Docks, nicht nur der von MultiChat, welche sichtbar sind, abgekoppelte Docks und die Größe des OBS-Fensters. Der letzte Wechsel lässt sich rückgängig machen.

## Designs für OBS

„MultiChat Dark“, „MultiChat Light“ und „MultiChat OLED“ stehen in OBS unter Einstellungen, Erscheinungsbild.

## Installieren

Braucht Windows und OBS Studio 32 oder neuer.

- **Du hast MultiChat schon:** Einstellungen, OBS, „In OBS installieren“.
- **Nur für OBS:** `MultiChat-OBS-Setup.exe` bei den [Releases](https://github.com/Backofenkartoffell/MultiChat-OBS-Tools/releases/latest) herunterladen und starten. Was es von MultiChat braucht, bringt es mit.

Danach OBS neu starten. Die Docks findest du im Menü „Docks“: „MultiChat“, „MultiChat Events“ und „MultiChat Mod-Protokoll“. Rastet eins nicht ein, nimm dort den Haken bei „Docks sperren“ weg.

## Selbst bauen

Braucht Visual Studio 2022 mit C++, aber keine OBS- oder Qt-Pakete: `powershell -ExecutionPolicy Bypass -File bauen.ps1`. Das Bauskript von MultiChat packt das Ergebnis dann in beide Setup-Dateien.

## Lizenz

GPL-2.0-or-later, wie OBS Studio. Privates Projekt, gehört nicht zu OBS.
