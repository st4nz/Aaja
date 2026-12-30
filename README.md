# Aaja (आज)

A tiny macOS menu-bar app, written in [Blood](https://github.com/anomalyco/blood), that shows today's
Bikram Sambat date — e.g. **२०८३ पौष १५** — synced to **Nepal Time (UTC+05:45)**.

Click it for the full BS 2083–2084 calendar grid, clickable day details (tithi, sunrise/sunset,
Nepali + English festivals, public holidays), an **EN / ने** toggle, and a live Nepal Time clock
with seconds and offset vs system time.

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

## Notes

- Date range: 1943-04-14 .. 2043-04-13 (BS 2000 .. 2099). Calendar browser covers BS 2083–2084.
- Midnight rollover and live clock always follow Nepal Time (`UTC+05:45`), plus immediate refresh on wake from sleep.
- Launches automatically at login once `Aaja.app` is opened (`SMAppService.mainApp`).
- Run `blood test` for unit tests. `blood lint` reports a known `std.Unsafe` refusal in the `objc` dependency's unused `class_builder.blood` helpers.
