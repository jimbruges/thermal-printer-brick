# Thermal Printer (ESC/POS)

## Overview

Prints receipts on a cheap ESC/POS thermal printer from an App Lab app. Your app draws
each receipt as a 1-bit Pillow image, and the brick turns it into printer graphics and
sends it from a background queue, so the app never waits for the paper. The printer can
be wired to the MCU's UART through the sketch, or plugged into the board's USB.

It started in [BirdBox](https://github.com/jimbruges/birdbox), which prints a card for each
bird it hears, and was reused in [INTERCOM](https://github.com/jimbruges/unoq-intercom),
which prints spoken memos.

## Features

- Images print as bit-image graphics, so what you draw is exactly what comes out.
- Four image encodings for different printer firmwares: `gs_v0`, `dc2_star`, `esc_star`
  and `esc_k`.
- **Serial:** bytes stream to the sketch over the Router Bridge, and the sketch feeds the
  UART from a 4 KB ring buffer. It can pace the output and watch a busy pin.
- **USB:** the brick writes directly to `/dev/usb/lp*`, `/dev/ttyACM*` or `/dev/ttyUSB*`,
  and finds the printer automatically.
- Settings for darkness (heating time), vertical stretch, a 180° flip and the tear-off feed.
- An optional filter breaks up long solid black runs, so a printer powered from the board
  doesn't brown it out.
- A printer status query (DLE EOT) over serial.
- With no printer attached, jobs are skipped and the app carries on.

## Prerequisites

- **Boards:** tested on the **UNO Q 2GB**. It should also work on the **UNO Q 4GB** and
  the **VENTUNO Q**, but hasn't been tested on them yet.
- **Printers tested:** CSN-A2 (TTL serial and its mini-USB port) and SPRT-style 58 mm
  panel printers. Most 58 mm ESC/POS printers should work with one of the raster modes.
- **Serial wiring (3.3 V logic):** connect D21 (SCL, TX) to the printer's RX and D20
  (SDA, RX) to its TX. An RS-232 printer needs a MAX3232-style level shifter in between.
- **Serial mode needs sketch code.** A brick is Python only, so the MCU side comes as
  an example: copy the printer section, its `Bridge.provide_safe()` lines and
  `updatePrinter()` from `examples/hello_receipt/sketch/sketch.ino` into your sketch.
- **Power:** thermal printers draw 1-2 A while printing. Give the printer its own 5-9 V
  supply, or set `PRINTER_MAX_RUN`.

## Code example and usage

```python
from PIL import Image, ImageDraw
from arduino.app_utils import App
from jimbruges.thermal_printer import Printer

printer = Printer()     # settings come from the PRINTER_* variables
printer.begin()         # starts the sketch's UART in serial mode

img = Image.new("1", (384, 80), 1)
ImageDraw.Draw(img).text((10, 30), "Hello!", fill=0)
printer.submit(img, "hello")

App.run()
```

`examples/hello_receipt/` is a complete app, sketch included.

## Configuration

| Variable | Default | |
|---|---|---|
| `PRINTER_PORT` | `serial` | `serial` (MCU UART, through the sketch) or `usb` |
| `PRINTER_BAUD` | `9600` | 9600-115200 |
| `PRINTER_UART` | `3` | `3` = Serial3 on SCL/SDA, `1` = Serial1 on D0/D1 |
| `PRINTER_DEVICE` | `auto` | USB device path, or `auto` |
| `PRINTER_RASTER_MODE` | `gs_v0` | `gs_v0`, `dc2_star`, `esc_star`, `esc_k` |
| `PRINTER_FEED_MM` | `22` | Feed after each receipt |
| `PRINTER_FLIP` | `false` | Rotate 180° |
| `PRINTER_HEAT_TIME` | `0` | Darkness (ESC 7); 0 = leave the printer's setting |
| `PRINTER_STRETCH` | `100` | Vertical scale in % |
| `PRINTER_MAX_RUN` | `0` | >0 breaks up solid runs longer than this many dots (32 is good) |

Each one is also an attribute of `Printer` (`port`, `baud`, `uart`, `device_setting`,
`raster_mode`, `feed_mm`, `flip`, `heat_time`, `stretch`, `max_run`), so an app can
change them at runtime from its own settings page. Call `begin()` again after changing
`baud` or `uart`.

## Methods

- `Printer(bridge_call=None)`
- `begin()`, `check() -> int | None`, `describe_status() -> str`
- `submit(image, label, tear=True, mode=None) -> bool`, `submit_text(text, label)`, `submit_raw(data, label)`
- `device`, `usb_candidates`, `busy` (properties); `printed`, `last_error`, `status` (attributes)
- Helpers: `raster(image, mode)`, `raster_gs_v0`, `raster_dc2_star`, `raster_esc_star`,
  `raster_esc_k`, `feed(dots)`, `heat(time)`, `limit_runs(image, max_run)`,
  `find_device(setting)`, `candidates()`

## Errors

- `submit()` returns `False` and logs a message when no printer is found. In serial mode
  a job is always queued, because the brick can't tell whether a printer is attached.
- If the sketch stops answering, or its buffer stays full for 30 s, the job is dropped
  and `last_error` says why.
- In `check()` and `status`, `-1` means no reply (printer off, or its TX not wired) and
  `-2` means a print is still going out.

## License

[MPL-2.0](https://github.com/jimbruges/thermal-printer-brick/blob/main/LICENSE).
