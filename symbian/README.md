# Pogoda for Nokia N-Gage

<p align="center">
  <img src="screenshots/ngage-clock.png" alt="Clock page: big clock, date, icon, temperature and conditions" width="176">
  &nbsp;
  <img src="screenshots/ngage-details.png" alt="Details page with all readings, sunrise and sunset" width="176">
  &nbsp;
  <img src="screenshots/ngage-night.png" alt="Clock page in the dim night palette" width="176">
</p>

The little sibling of the Illustro PRO Rainmeter weather skin: a native app
for the classic Nokia N-Gage (Series 60 1st Edition, Symbian OS 6.1) that turns
the phone into a desk clock and weather station, in the same dark panel with
blue bars.

Version 1.1:

- **clock page**: a big segment clock with the date in Polish
  (*wtorek, 1 grudnia*), a weather icon, temperature, humidity, wind,
  conditions and the feels-like temperature
- **details page**: conditions, temperature with feels-like, pressure,
  humidity, wind, sunrise and sunset; joystick left/right switches pages
- **weather icons** for clear sky, few clouds (day and night), clouds, broken
  clouds, showers, rain, thunderstorms, snow and mist
- **keeps the backlight on** while the app is in front (`backlight=1`)
- **night palette**: dim red on black between `nightstart` and `nightend`, so
  it doesn't light up the bedroom
- fetches on start and every 30 minutes; **Odśwież** (left softkey or a
  joystick press) refreshes right away, **Wyjście** (right softkey) quits
- if a refresh fails, the last good readings stay on screen and the footer says
  why: *Brak połączenia*, *Błąd klucza*, *Błąd danych* or *Sprawdź pogoda.ini*
- `N/A` until the first successful fetch; `demo=1` shows sample data offline

<p align="center">
  <img src="screenshots/ngage-demo.png" alt="Pogoda in demo mode" width="176">
</p>

## Why?

You know that N-Gage in the drawer. The taco phone. The one you held sideways
to make a call. It's too much of a collector's item to sell for pocket money,
too slow for anything modern, and lately it has been working as a very
expensive paperweight.

Give the brick a job:

- **desk weather station** — prop it up next to the monitor, plug in the
  charger and let it refresh every 30 minutes
- **still a paperweight** — now one that knows whether to take an umbrella
- **conversation starter** — nobody at the office expects live data on a
  phone from 2003
- **proof of concept** — if it runs on Symbian 6.1, it runs anywhere

**A word about the battery.** Your N-Gage's battery is old enough to vote.
Lithium-ion cells that age don't love living on a charger 24/7 with the
backlight on, and a puffy battery turns the taco into a calzone. Before you make
it a permanent desk fixture, check that the battery is flat (the good kind of
flat), or pop in a fresh BL-6C replacement. The app keeps the screen on only
while it's in the foreground, so it's not the app's fault, but it would rather
not be blamed either.

It won't make calls any less awkward, but at least it'll tell you how cold it is.

## Build

On Linux x86-64 (tested on Ubuntu 24.04) with Python 3 and venv, Git, curl,
GNU make, GCC/G++, tar with xz support and dpkg-deb:

```sh
./build.sh
```

The first run downloads the [N-Gage SDK](https://github.com/ngagesdk/ngage-toolchain)
v2.0.4 and builds two [GnuPoc](https://github.com/mstorsjo/gnupoc-package)
tools (`makesis`, `rcomp -6`) under `~/symbian-toolchain`. No root needed.
The result is `build/pogoda.sis`. The launcher icon and the weather icons are
drawn by `tools/make-icon.py` and `tools/make-weather-icons.py` during the
build, so there are no image assets.

App UID: `0x0F7D9A64` (unprotected test range, fine for personal installs).

## Install on N-Gage

Copy `build/pogoda.sis` to the phone (Bluetooth, cable or MMC), open it and
accept the warning about an unsigned package. Install to the phone memory or the
card, then start **Pogoda** from the menu.

## Configuration

Settings live in `pogoda.ini` next to the app, e.g.
`C:\System\Apps\Pogoda\pogoda.ini` (or `E:\…` when installed to the card).
The file is re-read on every refresh. Reinstalling overwrites it.

```ini
latitude=50.286263
longitude=19.104078
language=pl
appid=636b09e672791faadaea7d58c117d1d4
demo=0
backlight=1
nightstart=23
nightend=6
```

| key | meaning |
| --- | --- |
| `latitude`, `longitude` | location in decimal degrees |
| `language` | OpenWeather description language (`pl`, `en`, `de`, …); labels stay Polish |
| `appid` | your OpenWeather API key (the default is the shared key from the Rainmeter skin) |
| `demo` | `1` shows fixed sample data and never touches the network |
| `backlight` | `1` (default) keeps the screen lit while Pogoda is in front, `0` leaves it to the phone's settings |
| `nightstart`, `nightend` | hours (0–23) of the dim night palette, default 23 to 6; equal values turn it off |
| `server`, `port` | optional, default `api.openweathermap.org` and `80`; point them at a plain-HTTP relay or a test server |

## Battery

The clock wakes the phone once a minute, which costs next to nothing. The
backlight is a different story: with `backlight=1` the app tells the phone
every few seconds that someone is using it, so the screen and backlight never
time out. That can drain a full battery in a few hours, so keep the charger
plugged in, or set `backlight=0` to use it on battery. The keep-alive stops when
you switch to another app. The night palette dims the picture, not the
backlight itself.

## Connectivity notes

- **Plain HTTP only.** OpenWeather requires TLS 1.2+, which Symbian 6.1 can't
  do, so the app sends an HTTP/1.0 request to port 80. Your API key travels
  unencrypted; use a free key you don't mind exposing.
- **GPRS through the default access point.** Symbian 6.1 has no `RConnection`,
  so the app can't pick an access point. The socket server starts the phone's
  default internet access point (GPRS) when the app opens its first socket.
  Depending on settings the phone may ask which access point to use. Each
  refresh is roughly one 1 KB request and response.
- The N-Gage has no Wi-Fi. If you have no 2G data, the `server`/`port` keys let
  you point the app at your own HTTP relay.

## Emulator testing

[EKA2L1](https://github.com/EKA2L1/EKA2L1) runs the app well. You need a
firmware dump from your own N-Gage (see the EKA2L1 wiki on
[dumping the ROM](https://github.com/EKA2L1/EKA2L1/wiki/Dumping-the-ROM-and-ROFS)).
Install `build/pogoda.sis` via **File → Install → Package** and launch
**Pogoda**. The softkeys map to F1/F2 by default. The emulator uses your PC's
network, so live data works. More details are in [docs/NOTES.md](docs/NOTES.md).

## Credits

- Look borrowed from the Illustro PRO weather skin, based on the
  *Illustro Pro* style by **pein**
- Weather data: [OpenWeather](https://openweathermap.org/)
- Toolchain: [N-Gage SDK](https://github.com/ngagesdk/ngage-toolchain) and
  [GnuPoc](https://github.com/mstorsjo/gnupoc-package)
