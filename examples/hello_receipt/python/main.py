# SPDX-License-Identifier: MPL-2.0
"""Print a small test receipt once a minute."""

import time
from datetime import datetime

from PIL import Image, ImageDraw
from arduino.app_utils import App
from jimbruges.thermal_printer import Printer

WIDTH = 384  # dots across 58 mm paper

printer = Printer()
printer.begin()        # starts the sketch's UART (serial mode)
last = 0.0


def receipt() -> Image.Image:
    img = Image.new("1", (WIDTH, 120), 1)
    draw = ImageDraw.Draw(img)
    draw.rectangle((0, 0, WIDTH - 1, 119), outline=0, width=3)
    draw.text((16, 20), "Hello from the UNO Q", fill=0)
    draw.text((16, 50), datetime.now().strftime("%Y-%m-%d %H:%M:%S"), fill=0)
    draw.text((16, 80), f"printer: {printer.describe_status()}", fill=0)
    return img


def loop():
    global last
    if time.monotonic() - last >= 60:
        last = time.monotonic()
        printer.check()
        printer.submit(receipt(), "hello receipt")
    time.sleep(1)


App.run(user_loop=loop)
