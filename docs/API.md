# API: `jimbruges.thermal_printer`

```python
from jimbruges.thermal_printer import Printer, raster, feed, heat, limit_runs
```

## `class Printer`

Queues jobs (up to 50) and sends them to the printer one at a time from a background
thread, which starts as soon as the object is created.

### `Printer(bridge_call=None)`

`bridge_call(name, *args)` reaches the sketch. By default it is
`arduino.app_utils.Bridge.call(name, *args, timeout=5)`. Settings start from the
`PRINTER_*` variables.

### Settings (attributes)

| Attribute | Variable | |
|---|---|---|
| `port` | `PRINTER_PORT` | `"serial"` or `"usb"` |
| `baud` | `PRINTER_BAUD` | int |
| `uart` | `PRINTER_UART` | `3` or `1` |
| `device_setting` | `PRINTER_DEVICE` | `"auto"` or a path |
| `raster_mode` | `PRINTER_RASTER_MODE` | `"gs_v0"`, `"dc2_star"`, `"esc_star"`, `"esc_k"` |
| `feed_mm` | `PRINTER_FEED_MM` | int |
| `flip` | `PRINTER_FLIP` | bool |
| `heat_time` | `PRINTER_HEAT_TIME` | int, 0 = leave the printer's setting |
| `stretch` | `PRINTER_STRETCH` | int, % |
| `max_run` | `PRINTER_MAX_RUN` | int, 0 = off |
| `line_spacing` | | `esc_star` band spacing (24) |
| `reverse` | | `esc_k` direction (True) |

### Methods

- `begin()`: in serial mode, (re)starts the sketch's UART at `baud` on `uart`.
- `check() -> int | None`: asks a serial printer for its status byte. `-1` = no reply,
  `-2` = still printing. It does nothing while a job is being sent.
- `describe_status() -> str`: the status in words.
- `submit(image, label, tear=True, mode=None) -> bool`: queues a Pillow image (converted
  to 1-bit, 384 dots wide for 58 mm paper). `tear` adds `feed_mm` of paper after it.
  `mode` overrides `raster_mode` for this job.
- `submit_text(text, label) -> bool`: plain ASCII text, for testing the wiring.
- `submit_raw(data, label) -> bool`: ready-made printer bytes.

### Properties

- `device`: where jobs go, or `None`.
- `usb_candidates`: the USB printer nodes present now.
- `busy`: a job is queued or being sent.

## Module functions

- `raster(image, mode="gs_v0", spacing=24, reverse=True) -> bytes`
- `raster_gs_v0(image)`, `raster_dc2_star(image)`, `raster_esc_star(image, spacing)`, `raster_esc_k(image, reverse)`
- `feed(dots) -> bytes`: feeds the paper (8 dots = 1 mm).
- `heat(time) -> bytes`: sets the heating time with ESC 7.
- `limit_runs(image, max_run=32) -> Image`: breaks up solid black runs.
- `candidates() -> list[str]`, `find_device(setting="auto") -> str | None`

## Sketch functions (serial mode)

`examples/hello_receipt/sketch/sketch.ino` provides these over the Bridge:
`printer_begin(baud, port)`, `printer_write(base64)`, `printer_free()`,
`printer_status()`, `printer_set_busy_pin(pin, busyWhenHigh)`,
`printer_set_rate(bytesPerSecond)` and `printer_busy()`.
