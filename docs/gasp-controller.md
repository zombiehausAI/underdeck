# gasp controller for the Edge (plan)

On the back burner: nothing is built, and it is not to be started until asked for. The owner
is rewriting gasp in C++ and Qt, and the API will live entirely in the daemon. What follows
was based on reading the old gasp at `fa59b10` (1.1.1), so check it against the rewrite first.

## Goal

An Underdeck page that runs a show on `gaspd` from the Edge, while the normal gasp
console stays open on the main screen for setup.

    gaspd (engine) ── gasp console   (main screen, unchanged)
                   └─ Underdeck page (Edge)

## What gasp has today

- `gaspd admin enable` serves the console on port 9697. `AdminAuth` already accepts a
  `Bearer` or `X-Gasp-Key` header, so an API on the same port is protected by the existing keys.
- `/_gasp/health` and `/_gasp/whoami` exist. There is no control API.
- The stream port has public listener routes (`/api/status`, `/api/chat`, `/api/events`, ...).

## The catch: part of the studio lives in the console window

`Gasp.UI/UI/Pages/Dashboard.razor` holds logic that an API has no way to call. Under
`gaspd`, from reading the code (not run):

- Go live and stop for the primary station, and the choice of app, device and microphone.
- Microphone capture is only started by a console, so with none opened there is no mic.
- Jingle and sound effect loading (`PlaySoundEffect`, `PlayCustomSound`).
- The dead air watchdog is only fed by the console's meter timer.
- Scheduled events are only carried out by a console. Two open consoles would run each twice.
- The scheduled "play jingle" action is empty, so it never plays, even with a console.

## Step 1: move the studio into the engine (gasp)

A `StudioController` in `Gasp.Core`, registered in `AddGaspCoreServices`, that owns go live
and stop, mic state, source selection, sounds, the scheduler actions and the meter feed to
the watchdog. The console calls it instead of doing the work itself. No visible change.

This is worth doing without the controller: it fixes the four points above for `gaspd`.

## Step 2: the API (gasp)

In `gaspd`, after `AdminAuth`, under `/_gasp/api/v1`. One WebSocket is enough.

On connect the daemon sends the whole state, then changes:

| Message | Content | Rate |
| --- | --- | --- |
| `state` | on air, mic mode and state, station, format, listeners | on change |
| `track` | title, artist, art, position, up next | on change |
| `levels` | left, right, mic | 20 per second, only if asked for |
| `chat`, `request` | new chat lines and song requests | on change |
| `sounds` | names and ids of jingles and effects | on change |

Commands: `live.start`, `live.stop`, `mic.down`, `mic.up`, `mic.toggle`, `player.toggle`,
`player.next`, `player.previous`, `sound.play`, `chat.send`, `station.select`.

Rules:

- **A held mic button must release itself.** `mic.down` is renewed every second and expires
  after three, and a dropped connection releases it at once. A lost `mic.up` must never
  leave the mic open on air.
- Sounds are played by id. The API never accepts a file path.
- Commands answer with success or a reason ("FFmpeg is missing").
- The version is in the address, so an older Underdeck fails clearly.

Desktop `gasp` without the daemon gets no API in this version.

## Step 3: the page (Underdeck)

`src/gasp/` for the connection and `qml/` for the page, set up like the OBS page: enter the
address and API key once. With TLS, show the certificate fingerprint and pin it.

Layout at 2560x720, left to right:

1. ON AIR button, listeners, time on air.
2. Large push to talk or mute button, with level meters.
3. Now playing, previous, play, next, and up next.
4. Jingle pads.
5. Chat and requests, newest first.

Stop asks for a second tap. A lost connection is shown across the whole page, so stale
"on air" state is never mistaken for live.

## Testing

- gasp: xUnit tests for `StudioController` and the mic expiry, without an audio server.
- Underdeck: tests against a fake daemon, as for OBS.
- By hand: a real `gaspd` with a listener connected, including pulling the network while
  the mic is held.

## Left to the gasp console

Library, playlists, EQ, voice effects, encoder and server settings, plugins.

## Open questions

- Which of the five columns matter most during a real show?
- Is skip needed for other apps' music too, or only gasp's own player? Underdeck's media
  controls already cover other apps on the same machine.
