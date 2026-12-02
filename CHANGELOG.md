# Changelog

## 1.1.0

One skin, one settings file, a few more rows and a parser that doesn't fall
apart when OpenWeather changes its mind about field order.

### Upgrading from 1.0.0

* Your settings moved. Copy `latitude`, `longitude`, `language` and `appid`
  from your old `.ini` into `@Resources/Settings.inc`.
* `Weather mod.ini` and `Weather mod realfeel row.ini` are gone, both live in
  `Weather/Weather.ini` now. If you used the RealFeel row variant, set
  `feelsLikeMode=2`.
* Unload the old skin and load `Weather.ini` from Rainmeter Manage.

### Added

* **`@Resources/Settings.inc`** — every option in one place: location,
  API key, language, units, layout, fonts, colors and labels. Updating the
  skin no longer means hunting through meters.
* **Labels as variables** — `labelTitle`, `labelPressure`, `labelWind` and
  friends. Polish stays the default and an English block is ready to
  uncomment, so translating is a one-file edit (no more "I was too lazy" 😉).
* **`feelsLikeMode`** — `0` hidden, `1` inline `12° (~10°)` (the 1.0 look),
  `2` separate row (the old RealFeel variant).
* **Humidity and wind rows** — each with its own switch (`showHumidity`,
  `showWind`).
* **Units** — `units=metric` or `units=imperial`, with matching symbols
  (`unitTemp`, `unitWind`, ...).
* **Weather icon** in the title bar — the same pixel-art set as the N-Gage
  app, picked from the `icon` code in the API response (`na` when it's
  missing). Switch it off with `showIcon=0`.
* **Click the title** to open the OpenWeather forecast page for your city
  (with a tooltip, `labelTooltip`). The city comes straight from the API
  response; if it's missing, you get the weather map instead.
* **`.rmskin` package** — double-click to install. On upgrades Rainmeter keeps
  your `Settings.inc` values (`VariableFiles`), so your city and key survive.
* **Pogoda for Nokia N-Gage** in [`symbian/`](symbian/) — the skin's little
  sibling for a phone from 2003. Yes, really. See its README.

### Changed

* **Parsing** — instead of one big RegExp that expected fields in an exact
  order, the response is captured once and every value is read by its own
  WebParser child measure. Missing or reordered fields no longer blank out
  the whole widget, each value just falls back on its own.
* **Temperatures** are rounded by a Calc measure and only shown when the API
  answered with `cod 200`. Wind speed is rounded to one decimal.
* **Encoding** — `.ini` and `.inc` files are saved as UTF-16 LE with BOM
  instead of Windows-1250, so `°`, `ś` and `ł` render on any Windows locale,
  not only on a Polish one. `.gitattributes` keeps git from touching their
  line endings.
* **Layout** — row positions are calculated from the settings, so hidden rows
  don't leave gaps and the background shrinks with the skin. With
  `feelsLikeMode=1` and the new rows off, the skin is pixel-for-pixel the
  1.0 size.
* `Version=1.1.0` in the metadata, README updated.

### Fixed

* A failed request (wrong key, no network) shows `N/A` instead of empty or
  stale-looking values.
