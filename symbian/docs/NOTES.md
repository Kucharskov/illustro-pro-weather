# Development notes

Target: Nokia N-Gage NEM-4, Series 60 1st Edition, Symbian OS 6.1 (EKA1),
176 × 208 screen.

## Toolchain

`build.sh` sets everything up under `~/symbian-toolchain` as a normal user:

- [N-Gage SDK v2.0.4](https://github.com/ngagesdk/ngage-toolchain/releases/tag/v2.0.4)
  provides a native Linux build of the GCC 2.9 backend (needed for the old
  Eikon C++ ABI and ARMv4T code), LLVM for linking and a Series 60 1.2 SDK base.
- Its bundled 64-bit `makesis` wrote 64-bit fields into the 32-bit SIS header,
  which the installer rejected, and its resource wrapper emitted the
  compressed-Unicode resource format introduced in Symbian 7.
  [GnuPoc](https://github.com/mstorsjo/gnupoc-package) at
  `d3ddaf58c734ad3ab34dc60a012f9d4768a9ed3e` fixes the SIS field sizes and
  supplies `rcomp -6`. CMake runs the preprocessor + `rcomp -6` for the `.rsc`.
- zlib headers come from the Ubuntu `zlib1g-dev` package unpacked with
  `dpkg-deb -x` (needed by `makesis`), and CMake/Ninja from a Python venv.
- The AIF registers the caption and the two icon bitmaps (42×29 list icon and
  44×44 context icon), drawn at native size by `tools/make-icon.py`.
- A clean rebuild embeds a new timestamp in the E32 header, so binaries are not
  byte-for-byte reproducible.

The UID `0x0F7D9A64` sits in the unprotected 0x01000000–0x0FFFFFFF test range.
The package declares the Series 60 product ID `0x101F6F88`.

## Code layout

- `src/main.cpp`: application, document and app UI: keys, the 30-minute
  refresh, a `CTimer::At` that fires at each minute boundary for the clock and
  the night check, and a 5 s `CPeriodic` calling `User::ResetInactivityTime()`
  while `backlight=1` and the app is in the foreground. Rather than switching
  `HAL::EBacklightState` directly, the app resets the user inactivity timer,
  which drives both the backlight timeout and the screensaver, so the phone's
  own power handling stays in charge. Clock and keep-alive stop in the
  background.
- `src/view.cpp`: the custom-drawn view with two pages. The app uses
  `ENoScreenFurniture` and paints the softkey labels and page dots itself. The
  clock and the main temperature are 7-segment digits drawn from 1px
  rectangles (tapered segment ends, dim unlit segments on the clock), so they
  look the same on every graphics driver and need no large font. Two palettes:
  day (Illustro dark panel, white text, blue bars) and night (dark red on
  black).
- Weather icons: `tools/make-weather-icons.py` draws 11 icons at 32×32 and a
  dim red copy of each for the night palette, with the panel colour baked in
  (no masks). `ngage-png2mbm --no-mask` packs them into `weather.mbm`, which
  the view loads with `CFbsBitmap::Load`. The bitmap order is the
  `TWeatherIcon` enum in `src/view.h`; OpenWeather icon codes map to it by
  their first two digits (`01`…`50`) and the `d`/`n` suffix.
- `src/fetch.cpp`: `CWeatherFetch`, one `CActive` state machine:
  DNS (`RHostResolver`) → `RSocket::Connect` → send → `RecvOneOrMore` until the
  response is complete (Content-Length or server close). A `CPeriodic` aborts
  after 20 s. Numeric `server` addresses skip DNS.
- `src/weather.cpp`: INI parsing with input validation, request building and a
  small order-independent JSON reader. Numbers are converted to integer
  display units directly from the text, so no floating point crosses the old
  SDK ABI. The description goes UTF-8 → UTF-16 through `CnvUtfConverter`, with
  JSON `\uXXXX` escapes handled. `weather[0].icon`, `sys.sunrise`,
  `sys.sunset` and `timezone` are optional; sunrise and sunset are shown in the
  location's local time (Unix time + `timezone`, modulo one day).
- The Symbian 6.1 ROM's `TDes::UpperCase` folds only ASCII here, so the code
  maps Latin-1 and Latin Extended-A to upper case itself (needed for Polish).

## Fonts and glyphs

The view uses the ROM fonts from `CEikonEnv`: `TitleFont` for the title,
`NormalFont` for values and `AnnotationFont` for labels, the date, the footer
and values that do not fit in the normal font. The ROM also has `LatinBold19`,
`LatinBold17`, `LatinBold13`, `LatinBold12`, `LatinPlain12` and digit-only
`Acb14`, `Acb30` and `Acalc21`, found by asking `GetNearestFontInTwips` for
each name. The emulator does not implement typeface enumeration
(`NumTypefaces` hangs the app). `LatinBold19` has narrow digits and `Acb30` thin ones,
which is why the clock is drawn instead. All Polish letters (ą ć ę ł ń ó ś ź ż and
their capitals), `°` and `…` are present. In the small font the accented capitals
(Ż, Ó, Ś, …) are drawn at about x-height so the accent fits in the cell. They
look small, but they are not missing.

## Network background

- The SDK exposes `RSocket`/`RHostResolver` but no HTTP client API for this
  target, and no `RConnection`. Access point selection is left to the socket
  server (the default IAP on a phone).
- OpenWeather answers plain HTTP on port 80 without redirecting. Its HTTPS side
  refuses TLS 1.0/1.1 (protocol-version alert), and Symbian 6.1 has nothing
  newer, so HTTPS is not an option on the device.
- The N-Gage has no Wi-Fi. Options are GPRS on a carrier that still runs 2G
  data, or a PC relay. The optional `server`/`port` keys are there for a relay.
  Bluetooth RFCOMM to a paired PC would be the other route, but it is not
  implemented.
