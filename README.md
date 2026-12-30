# Aaja (आज)

A tiny macOS menu-bar app, written in [Blood](https://github.com/anomalyco/blood), that shows today's
Bikram Sambat date — e.g. **२०८३ पौष १५** — synced to **Nepal Time (UTC+05:45)**.

Click it for the full BS 2083–2084 calendar grid, clickable day details (tithi, sunrise/sunset,
Nepali + English festivals, public holidays, relative day offset), an **EN / ने** toggle, and a
live Nepal Time clock with seconds and offset vs system time.

## Screenshots

| Menu bar (Nepali) | Menu bar (English) |
|---|---|
| ![Menu bar Nepali](screenshots/menu-bar-ne.png) | ![Menu bar English](screenshots/menu-bar-en.png) |

| Calendar (Nepali, with hover tooltip) | Calendar (English) |
|---|---|
| <img src="screenshots/calendar-ne.png" width="320" alt="Aaja calendar in Nepali mode" /> | <img src="screenshots/calendar-en.png" width="320" alt="Aaja calendar in English mode" /> |

## Requirements

- **macOS 15.0 (Sequoia) or later** (macOS only; Windows/Linux are not supported)
- **Apple Silicon (`arm64`)**
- [Blood](https://github.com/anomalyco/blood) toolchain installed at `~/.blood/bin` (to build from source)

## Install

Download `Aaja.dmg` from [Releases](https://github.com/st4nz/Aaja/releases), open it, and drag **Aaja** into **Applications**.

Because the app is ad-hoc signed (not notarized with a paid Apple Developer ID), macOS may warn on first launch:
- Open **System Settings → Privacy & Security → Open Anyway**, or run:
  ```sh
  xattr -dr com.apple.quarantine /Applications/Aaja.app
  ```

## Build from source

```sh
export PATH="$HOME/.blood/bin:$PATH"

# straight from source
blood run

# or bundle a .app you can double-click
./build-app.sh
open "build/Aaja.app"
```

## Files

| File | What it holds |
|---|---|
| `nepali.blood` | BS↔AD conversion (BS 2000–2099), Nepal Time helpers, Nepali/English formatting, tests |
| `calendar_data.blood` | Offline BS 2083–2084 day data (tithi, sunrise/sunset, festivals, holidays) |
| `appkit.blood` | Minimal AppKit FFI: `NSStatusItem`, `NSMenu`, `NSView`, `NSButton`, `NSTextField`, `CALayer` |
| `calendar_bridge.c` | Tiny C/ObjC bridge for button actions, reusable timer, menu delegate, wake observer, and launch at login |
| `main.blood` | Menu-bar app, lazy calendar view, card details, EN/ने toggle, and NPT clock |

## Metrics (`v0.1.0`, Apple Silicon)

Measured on macOS 27.2.1 (`arm64`) with `du`, `footprint`, `leaks`, `ps`, and `blood test`.

### Size

| Artifact | Size |
|---|---|
| `Aaja.dmg` (compressed installer) | **296 KB** (`302,523` B) |
| `Aaja.app` bundle | **492 KB** |
| `Contents/MacOS/aaja` binary | **316 KB** (`319,568` B) |
| `Contents/Resources/Aaja.icns` | **168 KB** (`168,859` B) |
| Source code (`*.blood` + `calendar_bridge.c`) | **2,396 lines** (5 files) |

### Runtime & Memory

| Metric | Value |
|---|---|
| Idle CPU (menu closed) | **0.0%** |
| Background wakeups (menu closed) | **1 / day** (at `00:00:00.050` NPT) |
| Memory footprint (fresh launch, menu closed) | **~13 MB** (6.1 MB live heap, 28,315 nodes) |
| Memory footprint (after opening calendar, 11 min uptime) | **~31 MB** (10.3 MB live heap, 44,858 nodes; RSS ~29.6 MB) |
| Peak footprint (menu open) | **~43.7 MB** |
| CoreAnimation dirty memory | **368 KB** (9 regions) |
| Memory leaks (`leaks`) | **0 leaks (0 bytes)** |
| Unit tests (`blood test`) | **10 / 10 passed** |

> Memory footprint grows after first menu open because macOS loads AppKit, CoreText, and Devanagari font/image caches into the process; `leaks` reports 0 leaked bytes. Calendar subviews are built lazily on `menuWillOpen:` and freed on `menuDidClose:`.

## Notes

- Date range: 1943-04-14 .. 2043-04-13 (BS 2000 .. 2099). Calendar browser covers BS 2083–2084.
- Midnight rollover and live clock always follow Nepal Time (`UTC+05:45`), plus immediate refresh on wake from sleep.
- Launches automatically at login once `Aaja.app` is opened (`SMAppService.mainApp`).
- Run `blood test` for unit tests. `blood lint` reports a known `std.Unsafe` refusal in the `objc` dependency's unused `class_builder.blood` helpers.

## License

[MIT](LICENSE)

