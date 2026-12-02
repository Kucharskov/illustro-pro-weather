<p align="center">
  <img src="resources/banner.png" alt="Illustro PRO weather widget" width="800">
</p>

# Illustro PRO weather widget

A small [Rainmeter](https://www.rainmeter.net/) skin that shows live weather from OpenWeather on your desktop, in the dark-panel-with-blue-bars look of the *Illustro Pro* style.

**[⬇ Download the latest .rmskin](https://github.com/Kucharskov/illustro-pro-weather/releases/latest)** — double-click it and Rainmeter installs and loads the skin.

## What's new in 1.1

* **One settings file.** Location, API key, language, units, layout, fonts and colors all live in `@Resources/Settings.inc`.
* **Labels are variables**, so translating the skin is a one-place edit. Polish stays the default, an English block is ready to uncomment.
* **One skin, a few switches.** `feelsLikeMode` picks hidden / inline / separate row, and humidity, wind and a weather icon can each be turned on or off.
* **Click the title** to open the OpenWeather forecast for your city.
* **Tougher parsing, any locale.** Every value is read on its own, so a missing or reordered field no longer blanks the whole widget. Files are UTF-16, so `°`, `ś` and `ł` render on any Windows locale.
* **A proper `.rmskin`** that keeps your settings when you upgrade.
* **A little sibling for a Nokia N-Gage.** Yes, really. [Scroll down](#pogoda-for-nokia-n-gage-).

Everything else, including how to move your settings from 1.0, is in the [changelog](CHANGELOG.md).

<p align="center">
  <img src="resources/variants.png" alt="The skin in its feels-like variants, with and without humidity and wind" width="800">
</p>

<p align="center"><em>Same skin, different switches: feels-like inline, as a row, or not at all; humidity and wind optional.</em></p>

### The original 1.0 look

The skin started like this. With `feelsLikeMode=1` and the extra rows off, 1.1 is still exactly the same size.

<p align="center">
  <img src="resources/image.png" alt="Original 1.0 screenshot" width="220"> &nbsp;
  <img src="resources/image2.png" alt="Original 1.0 screenshot, second variant" width="220">
</p>

## Install

**The easy way:** download the `.rmskin` from the [latest release](https://github.com/Kucharskov/illustro-pro-weather/releases/latest) and double-click it.

**The manual way:** copy this repo's `Weather` and `@Resources` folders into `Documents\Rainmeter\Skins\illustro-pro-weather\`, then refresh Rainmeter and load `Weather\Weather.ini` from *Manage*.

Upgrading from 1.0? Your settings moved, see the [changelog](CHANGELOG.md#upgrading-from-100).

## Configuration

Open `@Resources/Settings.inc`, edit the `[Variables]` section and refresh the skin.

| Key | What it does |
| --- | --- |
| `latitude`, `longitude` | Your location in decimal degrees |
| `language` | Language of the weather description returned by OpenWeather (`en`, `pl`, `de`, ...) |
| `appid` | Your OpenWeather API key (see below) |
| `units` | `metric` or `imperial`. With `imperial` also set `unitTemp=°F` and `unitWind=mph`, they are just labels |
| `feelsLikeMode` | `0` hidden, `1` inline like `12° (~10°)` (default), `2` separate row |
| `showHumidity`, `showWind` | `1` shows the row, `0` hides it |
| `showIcon` | `1` shows the pixel-art weather icon in the title bar, `0` hides it |

Rows move up when something is hidden, and the skin shrinks with them. Fonts and colors (`fontName`, `textSize`, `colorBar`, `colorText`) are in the same file.

**About the API key.** The key in the repo is a shared demo key and may stop working at any time. Please [get your own](https://openweathermap.org/), it's free.

**Translating.** `language` only affects what OpenWeather sends back (`light rain` becomes `lekki deszcz`). The skin's own text (`labelTitle`, `labelPressure`, `labelWind`, `labelNA` and friends) lives in the same file, so the "language system" is just variables (no longer too lazy, but still not fancy). Uncomment the English block, or write your own.

**Editing tip.** The `.ini` and `.inc` files are saved as **UTF-16 LE with BOM**. Keep it that way: in Notepad choose *Save As → Encoding: UTF-16 LE*.

## Pogoda for Nokia N-Gage 📱

<p align="center">
  <img src="resources/ngage-photo-clock.png" alt="Pogoda running on a Nokia N-Gage" width="520">
</p>

You know that N-Gage in the drawer. The taco phone, the one you held sideways to make a call. Too much of a collector's item to sell, too slow for anything modern. So it got a job: **desk weather station**. A native Symbian app with a big clock, the date, a weather icon, temperature, humidity, wind, sunrise and sunset, in the same dark panel with blue bars as the skin.

If it runs on Symbian 6.1, it runs anywhere.

<p align="center">
  <img src="resources/ngage-screens.png" alt="Pogoda screens: clock page, details page, night palette" width="520">
</p>

It also has a night mode: it dims to red after dark, so your desk doesn't turn into a lamp.

<p align="center">
  <img src="resources/ngage-photo-night.png" alt="Pogoda in its dim night palette" width="520">
</p>

Build and install instructions, configuration and a few words about its battery are in [symbian/README.md](symbian/README.md).

## Releasing

For the maintainer:

1. Bump `Version` in `Weather/Weather.ini` and add a matching `## x.y.z` section to `CHANGELOG.md`.
2. `git tag v1.1.0 && git push --tags`

The release workflow builds the `.rmskin` and the N-Gage `.sis`, and publishes a GitHub release with the changelog section as its notes. It runs with minimal permissions and only official actions pinned to commit SHAs.

## Credits

This skin is based on the **Illustro Pro** Rainmeter style created by **pein**.
The original source/link for the Illustro Pro skin is no longer available, but the visual style and structure of this project are based on that work.

* Weather data by [OpenWeather](https://openweathermap.org/).
* N-Gage photo by Evan-Amos, public domain, via [Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Nokia-NGage-Front-Flat.jpg).
* N-Gage app toolchain: [N-Gage SDK](https://github.com/ngagesdk/ngage-toolchain) and [GnuPoc](https://github.com/mstorsjo/gnupoc-package).

The skin is released under CC BY-NC-SA 3.0, as stated in its metadata.
