# ESP32-LoveTV Domain & Architecture Glossary

Shared vocabulary used across firmware modules, tests, and architecture reviews.

## Core Modules

- **`TvController`** (`firmware/love_mini_tv_web/tv_controller.h`): Deep in-process state machine and command dispatcher. Sole mutator of device state across EC11, K0, and Web inputs; owns mode transitions, debounced NVS saves, backlight gamma policy, and OSD scheduling.
- **`DisplayDriver`** (`firmware/love_mini_tv_web/display_driver.h`): Deep graphics primitive and SPI clipping layer (`SurfaceGfx` + `St7789Surface` adapter) behind the `DisplaySurface` seam.
- **`ScreenCompositor`** (`firmware/love_mini_tv_web/screen_compositor.h`): Pure snapshot-driven renderer for all 4 Sakura Café channels, unified 2-rect OSD overlay, and OTA progress overlay.
- **`AudioEngine`** (`firmware/love_mini_tv_web/audio_engine.h`): Core 1 FreeRTOS audio module driven by a mutex-protected command interface and single PCM pipeline (downmix, gain, peak meter, I2S).
- **`MediaLibrary`** (`firmware/love_mini_tv_web/media_library.h`): In-RAM index over `/music`, `/photos`, and `/music_titles.txt` behind the `StoragePort` seam.
- **`PlatformPorts`** (`firmware/love_mini_tv_web/platform_ports.h`): Narrow hardware seams (`DisplaySurface`, `KvStore`, `ClockPort`, `StoragePort`) with ESP32 adapters (`esp32_adapters.h`) and host test adapters (`tests/test_core.cpp`).

## Domain Terms

- **Channel**: One of 4 TV screens (`0` Polaroid Album, `1` Desk Calendar, `2` Flip Clock + Weather + Vinyl Hi-Fi, `3` Sakura Café).
- **Knob Mode**: Active EC11 rotary function (`0` CH, `1` PIC, `2` VOL, `3` BRI, `4` SONG).
- **OSD**: Transient bottom-center `244×40` overlay displaying either a text capsule (`MODE`, `CH`, `NEXT SONG`) or progress bar (`VOL`, `BRI`).
