# Aaja (आज)

[![CI](https://img.shields.io/github/actions/workflow/status/st4nz/Aaja/ci.yml?branch=main&style=flat-square&label=CI)](https://github.com/st4nz/Aaja/actions)
[![Release](https://img.shields.io/github/v/release/st4nz/Aaja?style=flat-square)](https://github.com/st4nz/Aaja/releases)
[![macOS 15.0+](https://img.shields.io/badge/macOS-15.0%2B-000000?style=flat-square&logo=apple)](https://github.com/st4nz/Aaja#requirements)
[![Apple Silicon](https://img.shields.io/badge/arch-arm64-blue?style=flat-square)](https://github.com/st4nz/Aaja#requirements)
[![License: MIT](https://img.shields.io/badge/license-MIT-green?style=flat-square)](LICENSE)

A tiny native macOS menu-bar Bikram Sambat calendar and live Nepal Time clock, written in [Blood](https://github.com/anomalyco/blood).

## Features

- **Always Nepal Time (UTC+05:45):** menu-bar date, midnight rollover (`00:00:00.050` NPT), and live clock with seconds + offset vs your system clock — works accurately from any timezone.
- **Full BS 2083–2084 calendar grid:** weekends (Sunday & Saturday) and public holidays in red, festival dots, and native hover tooltips.
- **Clickable day details:** tithi, sunrise/sunset, Nepali + English festival names, holiday/weekend badge, and relative day offset (`Today`, `in 5 days`, `13 days ago`).
- **Instant EN / ने toggle:** switches both the calendar popup and menu-bar title between Nepali and English.
- **Auto-update check:** silently checks GitHub Releases once a day (and on demand via **Check for Updates…**) and opens the latest DMG when a newer version is available.
- **Ultra-lightweight:** builds the calendar lazily on first open, reuses the built view while its visible state is unchanged (instant reopen), ticks seconds only while open, and sleeps until midnight when closed (`0.0%` idle CPU, `1` wakeup/day).

## Screenshots

| Menu bar (Nepali) | Menu bar (English) |
|---|---|
| ![Menu bar Nepali](screenshots/menu-bar-ne.png) | ![Menu bar English](screenshots/menu-bar-en.png) |

| Calendar (Nepali, with hover tooltip) | Calendar (English) |
|---|---|
| <img src="screenshots/calendar-ne.png" width="320" alt="Aaja calendar in Nepali mode" /> | <img src="screenshots/calendar-en.png" width="320" alt="Aaja calendar in English mode" /> |

## Requirements

- **macOS 15.0 (Sequoia) or later** (macOS only; Windows and Linux are not supported)
- **Apple Silicon (`arm64`)**
- [Blood](https://github.com/anomalyco/blood) toolchain installed at `~/.blood/bin` (only needed to build from source)

## Install

Download `Aaja.dmg` from [Releases](https://github.com/st4nz/Aaja/releases), open it, and drag **Aaja** into **Applications**.

Because the app is ad-hoc signed (not notarized with a paid Apple Developer ID), macOS may warn on first launch:
- Open **System Settings → Privacy & Security → Open Anyway**, or run:
  ```sh
  xattr -dr com.apple.quarantine /Applications/Aaja.app
  ```

Once opened, Aaja registers itself to launch at login using `SMAppService.mainApp`.

## Uninstall

1. Disable **Aaja** in **System Settings → General → Login Items**.
2. Quit **Aaja** from the menu bar and delete `/Applications/Aaja.app`.

## Build from source

```sh
export PATH="$HOME/.blood/bin:$PATH"

# run straight from source
blood run

# run unit tests
blood test

# build Aaja.app
./build-app.sh
open "build/Aaja.app"

# package drag-and-drop Aaja.dmg
./build-dmg.sh
```

## Files

| File | Purpose |
|---|---|
| `nepali.blood` | BS↔AD conversion (BS 2000–2099), Nepal Time helpers, Nepali/English formatting, tests |
| `calendar_data.blood` | Offline BS 2083–2084 day data (tithi, sunrise/sunset, festivals, holidays) |
| `appkit.blood` | Minimal AppKit FFI: `NSStatusItem`, `NSMenu`, `NSView`, `NSButton`, `NSTextField`, `CALayer` |
| `calendar_bridge.c` | Tiny C/ObjC bridge for button actions, reusable timer, menu delegate, wake and memory-pressure observers, login item, and async update check |
| `update.blood` | Semantic version comparison and GitHub `/releases/latest` parser |
| `main.blood` | Menu-bar app, lazy calendar view, card details, EN/ने toggle, and NPT clock |
| `build-app.sh` | Builds, icons, and ad-hoc signs `build/Aaja.app` |
| `build-dmg.sh` | Packages `build/Aaja.app` into compressed `build/Aaja.dmg` |

## Metrics (`v0.1.3`, Apple Silicon)

Measured on macOS 27.2.1 (`arm64`) with `du`, `footprint`, `leaks`, `ps`, and `blood test`.

| Size | Value |
|---|---|
| `Aaja.dmg` (compressed installer) | **332 KB** (`340,154` B) |
| `Aaja.app` bundle | **540 KB** |
| `Contents/MacOS/aaja` binary | **345 KB** (`353,760` B) |
| `Contents/Resources/Aaja.icns` | **181 KB** (`185,032` B) |
| Source code (`*.blood` + `calendar_bridge.c`) | **3,398 lines** (6 files) |

| Runtime & Memory | Value |
|---|---|
| Idle CPU (menu closed) | **0.0%** |
| Background wakeups (menu closed) | **1 / day** (at `00:00:00.050` NPT) |
| Memory footprint (fresh launch, menu closed) | **~13 MB** |
| Memory footprint (menu open) | **~31 MB** (peak 32 MB) |
| Memory footprint (after use, menu closed) | **~35 MB** (cached view; peak 38 MB) |
| Memory leaks (`leaks`) | **0 leaks (0 bytes)** |
| Calendar view rebuild (month / selection change) | **~9 ms** |
| Menu reopen, unchanged state (cached view) | **~0.7 µs** |
| Unit tests (`blood test`) | **13 / 13 passed** |

> Memory footprint grows after first menu open because macOS loads AppKit, CoreText, and Devanagari font/image caches into the process; `leaks` reports 0 leaked bytes and repeated open/close cycles hold flat. Calendar subviews are built lazily on `menuWillOpen:`, cached on the app object, and rebuilt only when the visible state (month, selection, language, update flag) or the settings screen changes; the cached view is released again when macOS reports memory pressure. Fonts are cached on the app object too.

## Notes

- **BS 2084 data:** month grids, AD dates, and weekends for BS 2084 are included; tithi, sunrise/sunset, festivals, and public holidays will be added once officially published.
- **Conversion range:** 1943-04-14 .. 2043-04-13 (BS 2000 .. 2099). Calendar browser covers BS 2083–2084.
- **Sleep/wake:** refreshes immediately on wake via `NSWorkspaceDidWakeNotification`.
- **Lint note:** `blood lint` reports a known `std.Unsafe` refusal in the `objc` dependency's unused `class_builder.blood` helpers.

## License

[MIT](LICENSE)
