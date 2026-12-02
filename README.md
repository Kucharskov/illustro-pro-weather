<p align="center">
  <img src="resources/image.png" alt="Screenshoot"> <img src="resources/image2.png" alt="Screenshoot">
</p>

# Illustro PRO weather widget

A minimal Rainmeter weather skin displaying live weather conditions using the OpenWeather API.

## About

This repo contains a lightweight weather widget for [Rainmeter](https://www.rainmeter.net/) that displays current weather information directly on your desktop.

The skin currently shows:

* Current weather status (in selected language)
* Current temperature
* Feels-like temperature (inline or as a separate row)
* Atmospheric pressure
* Humidity (optional)
* Wind speed (optional)

The widget uses the **OpenWeather API** as the data source and refreshes weather information periodically to avoid unnecessary API requests.
Clicking the title opens the OpenWeather map for your location.

## Configuration

All settings are in one file: `@Resources/Settings.inc`. Open it and edit the `[Variables]` section, then refresh the skin.

```ini
latitude=50.286263
longitude=19.104078
language=pl
appid=YOUR_API_KEY
units=metric
```

* `latitude` — your location latitude
* `longitude` — your location longitude
* `language` — language code used by OpenWeather (for example `en`, `pl`, `de`)
* `appid` — your OpenWeather API key
* `units` — `metric` or `imperial`

You can get an API key by creating an account on the OpenWeather website.
The key in the repository is a shared demo key and may stop working at any time, so please use your own.

Fonts and colors (`fontName`, `textSize`, `colorBar`, `colorText`) are in the same file.

## Layout

There is a single skin, `Weather/Weather.ini`. What it shows is controlled by variables in `Settings.inc`:

* `feelsLikeMode=0` — feels-like temperature hidden
* `feelsLikeMode=1` — inline, like `12° (~10°)` (default)
* `feelsLikeMode=2` — separate "feels like" row
* `showHumidity=1` / `0` — show or hide the humidity row
* `showWind=1` / `0` — show or hide the wind row
* `showIcon=1` / `0` — show or hide the weather icon in the title bar (pixel-art icons from `@Resources/Icons`, the same set as the N-Gage app; `tools/make-skin-icons.py` redraws them)

Rows are moved up automatically when something is hidden, and the skin shrinks with them.

## Units

Set `units=imperial` to get Fahrenheit and mph. The symbols shown next to the values are just labels, so change them too:

```ini
units=imperial
unitTemp=°F
unitWind=mph
```

## Language

The weather status returned by the OpenWeather API can be translated automatically by changing the `language` variable in the configuration.

Example:

```ini
language=pl
```

This affects values returned by the API, such as:

* `clear sky` › `bezchmurnie`
* `few clouds` › `małe zachmurzenie`
* `light rain` › `lekki deszcz`

All widget labels (`labelTitle`, `labelPressure`, `labelWind`, units and so on) are variables in `Settings.inc`, so translating the skin is a one-place edit. Polish is the default and the file contains a commented English example.
Missing values are shown as `labelNA` (`N/A` by default).

## Editing

The `.ini` and `.inc` files are saved as **UTF-16 LE with BOM**, so characters like `°`, `ś` or `ł` work on any Windows locale. Keep this encoding when you edit them (Notepad does it when you choose "UTF-16 LE" in the Save As dialog).

## Credits

This skin is based on the **Illustro Pro** Rainmeter style created by **pein**.
The original source/link for the Illustro Pro skin is no longer available, but the visual style and structure of this project are based on that work.
