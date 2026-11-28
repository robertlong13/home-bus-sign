# Sydney bus sign

An LED sign for above the front door showing the next two buses each way on
Pacific Hwy, using live Transport NSW data and refreshing every 30 seconds.

![What the sign shows](preview.png)

| Rows | Stop | Stop number | Buses heading to |
|---|---|---|---|
| Top two | Pacific Hwy opp Crows Nest Station | 206530 | Chatswood, Epping, Gladesville, Ryde… |
| Bottom two | Crows Nest Station, Pacific Hwy | 206515 | City, North Sydney, Manly, Milsons Pt… |

**Reading the sign**

- **Amber number:** the route.
- **Green minutes:** the bus is being tracked live by GPS.
- **Grey minutes:** timetable only, because the bus isn't sending its position.
- **Red `+2`:** running 2 minutes late. **Blue `-1`:** running 1 minute early.
- **Red `CANX`:** that trip is cancelled.
- **`9:05` instead of minutes:** the next bus is more than an hour away.
- Buses leaving in under a minute are hidden, because you can't catch them. You can change this with `HIDE_UNDER_MINUTES`.
- The sign goes dark from 11:30 pm to 5:30 am, and you can change those hours too.

The stop numbers come from the Transport NSW stop finder. Check that the routes
on the sign match the routes printed on the stops' signs. If they
don't, look the stop up at transportnsw.info and put its number in `settings.toml`.

## Parts (about A$215 from Core Electronics)

| Part | Notes |
|---|---|
| Adafruit **Matrix Portal S3** ([Core](https://core-electronics.com.au/adafruit-matrix-portal-s3-circuitpython-powered-internet-display.html)) | The brain. WiFi, plugs straight onto the back of the panel, no soldering |
| 2 × DFRobot **64×32 RGB LED Matrix Panel, 4 mm pitch** ([Core](https://core-electronics.com.au/64x32-rgb-led-matrix-panel-4mm-pitch.html)) | The two together make a sign about 51 × 13 cm, with letters about 26 mm (1″) tall, readable from 15 ft. Any 64×32 HUB75 panel works with the same code: 5 mm pitch is about 64 × 16 cm (33 mm letters), 6 mm pitch is about 77 × 19 cm (40 mm letters). Each panel comes with a ribbon cable and power cable |
| **Raspberry Pi USB-C power supply, 5.1 V 3 A** ([Core](https://core-electronics.com.au/raspberry-pi-4-official-power-supply-usb-c-5v-15w-white.html)) | Showing text draws well under 3 A. Keep BRIGHTNESS at 60 or below |
| Optional: smoked/tinted acrylic sheet | A strip in front of the LEDs makes it look much more like a real bus sign |

The panels are for indoor use. If the sign goes outside, even under an awning,
it needs a weatherproof box.

## Assembly

1. Push the Matrix Portal S3 onto the **input** connector on the back of the
   first panel. The arrows printed on the panel point away from the input.
2. Run the ribbon cable from that panel's **output** connector to the second panel's **input**.
3. Connect the power cables from both panels to the Matrix Portal's screw terminals
   (red to +5V, black to GND).
4. Power comes in through the Matrix Portal's USB-C port.

If the left and right halves of the text end up swapped, swap the two panels'
positions. Don't change the code.

## Software setup

**1. Get a free Transport NSW API key**
- Sign up at https://opendata.transport.nsw.gov.au.
- Create an application and add the **Trip Planner APIs** to it.
- Copy the API key.

**2. Install CircuitPython on the Matrix Portal S3**
- Go to https://circuitpython.org/board/adafruit_matrixportal_s3/ and follow the
  install steps (version 9 or 10).
- Afterwards, a USB drive called **CIRCUITPY** appears when the board is plugged in.

**3. Copy two libraries onto the board**
- From the CircuitPython Library Bundle (https://circuitpython.org/libraries,
  matching your CircuitPython version), copy these into `CIRCUITPY/lib/`:
  - `adafruit_requests.mpy`
  - `adafruit_connection_manager.mpy`
- Or, if you have `circup` installed, run:
  `circup install adafruit_requests adafruit_connection_manager`

**4. Copy this project onto the board.** Copy these three files to the top
level of CIRCUITPY:
- `code.py`
- `busdata.py`
- `signlayout.py`

**5. Settings**
- Copy `settings.toml.example` to CIRCUITPY as `settings.toml`.
- Fill in your WiFi name, WiFi password and the API key.
- Brightness, night hours and routes to leave off the sign are set in the same file.

The board restarts by itself whenever you save a file. You'll see "CONNECTING TO
WIFI", then "LOADING", then the buses.

## Messages on the sign

| Message | What it means |
|---|---|
| CHECK SETTINGS.TOML | WiFi name or API key is missing |
| NO WIFI / RETRYING | Can't reach the WiFi. The sign keeps trying and restarts itself after about half an hour |
| NO BUS DATA / RETRYING | WiFi is fine but Transport NSW didn't answer. The last good times stay up for 5 minutes |
| API KEY NOT ACCEPTED | The key is wrong, or the Trip Planner APIs weren't added to the application |

To see detailed errors, open the board's serial console. The Mu editor or
https://code.circuitpython.org can show it.

## For tinkering on a computer

```
python3 -m unittest discover tests     # tests for the time and layout logic
python3 tools/preview.py               # redraws preview.png (needs Pillow)
```

- `busdata.py` covers fetching and parsing the departures, the clock and Sydney daylight saving.
- `signlayout.py` holds the LED font and the layout.
- `code.py` is the device loop.

Destination abbreviations (e.g. "City Sussex St" → "CITY") are at the top of `signlayout.py`.
