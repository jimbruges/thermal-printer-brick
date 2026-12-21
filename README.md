# thermal-printer-brick

An Arduino App Lab brick, `jimbruges:thermal_printer`, that prints images and text on
ESC/POS thermal receipt printers. The printer connects to the MCU's UART (through the
sketch) or to the board's USB.

- **Brick documentation:** [src/jimbruges/thermal_printer/README.md](src/jimbruges/thermal_printer/README.md)
- **API:** [docs/API.md](docs/API.md)
- **Example app, with the sketch side:** [examples/hello_receipt](examples/hello_receipt)
- **Where it came from:** this brick was extracted from `python/printer.py` in
  [jimbruges/birdbox](https://github.com/jimbruges/birdbox) and
  [jimbruges/unoq-intercom](https://github.com/jimbruges/unoq-intercom), which had copies
  of the same module.

**Boards:** tested on the UNO Q 2GB. It should also work on the UNO Q 4GB and the VENTUNO Q.

## Use it

Add **Thermal Printer (ESC/POS)** to your app from the App Lab brick list, then:

```python
from jimbruges.thermal_printer import Printer
```

For a printer on the MCU's UART, copy the printer section of
[the example sketch](examples/hello_receipt/sketch/sketch.ino) into your sketch.

## Release

1. Set `version` in `src/jimbruges/thermal_printer/brick_config.yaml` and commit.
2. Publish a GitHub release whose tag is that exact version (`1.0.1`, no `v`).
3. `.github/workflows/release.yml` attaches the zip and adds a link to the release notes
   that submits it to the [Arduino Brick Registry](https://github.com/arduino/arduino-brick-registry).

## License

[MPL-2.0](LICENSE)
