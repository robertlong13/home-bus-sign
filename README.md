# Sydney bus sign

An LED sign for above the front door showing the next three buses on each
route, each way on Pacific Hwy, using live Transport NSW data and refreshing
every 30 seconds.

![The sign's themes](mockups/themes.png)

| Panel | Stop | Stop number | Buses heading to |
|---|---|---|---|
| Left | Pacific Hwy opp Crows Nest Station | 206530 | Chatswood, Gladesville, Riverview, Epping |
| Right | Crows Nest Station, Pacific Hwy | 206515 | Manly, North Sydney, McMahons Point |

**Reading the sign**

- Each row is a route (amber) followed by its next three buses, in minutes from now.
- **Green minutes:** the bus is being tracked live by GPS.
- **Grey minutes:** timetable only, because the bus isn't sending its position.
- The next bus on each route is bright, and the two after it are dimmer.
- Up to four routes are shown each way. If more than four have a bus coming, the sign shows the four whose next bus is soonest.
- Cancelled trips are left out, and so is any bus 100 minutes or more away.
- Buses leaving in under a minute are hidden, because you can't catch them. You can change this with `HIDE_UNDER_MINUTES`.
- The sign goes dark from 11:30 pm to 5:30 am, and you can change those hours too.

**Themes**

The **UP** and **DOWN** buttons on the Matrix Portal step through the themes.
The sign shows the theme's name for a moment, and remembers the choice when
it's switched off.

| Theme | What it shows |
|---|---|
| BIG | Full-size numbers. Routes stay in number order, and the route with the next bus that way is lit white |
| BIG SORTED | The same, with rows reordered so the soonest route is on top |
| SMALL | Smaller letters, which make room for a heading over each direction and a short destination beside each route |
| SMALL SORTED | The same, with the soonest route on top |
| NORTHBOUND BIG | Only the left panel's stop, across both panels: full-size numbers with each destination spelled out |
| SOUTHBOUND BIG | The same for the right panel's stop |

The stop numbers come from the Transport NSW stop finder. Check that the routes
on the sign match the routes printed on the stops' signs. If they
don't, look the stop up at transportnsw.info and put its number in `settings.toml`.

## Parts (about A$215 from Core Electronics)

| Part | Notes |
|---|---|
| Adafruit **Matrix Portal S3** ([Core](https://core-electronics.com.au/adafruit-matrix-portal-s3-circuitpython-powered-internet-display.html)) | The brain. WiFi, plugs straight onto the back of the panel, no soldering |
| 2 × DFRobot **64×32 RGB LED Matrix Panel, 4 mm pitch** ([Core](https://core-electronics.com.au/64x32-rgb-led-matrix-panel-4mm-pitch.html)) | The two together make a sign about 51 × 13 cm, with letters about 26 mm (1″) tall, readable from 15 ft. Any 64×32 HUB75 panel works with the same code: 5 mm pitch is about 64 × 16 cm (33 mm letters), 6 mm pitch is about 77 × 19 cm (40 mm letters). Each panel comes with a ribbon cable and power cable |
| **Raspberry Pi USB-C power supply, 5.1 V 3 A** ([Core](https://core-electronics.com.au/raspberry-pi-4-official-power-supply-usb-c-5v-15w-white.html)) | Showing text draws well under 3 A. Keep BRIGHTNESS at 60 or below |
| Optional: smoked/tinted acrylic sheet | A strip in front of the LEDs makes it look much more like a real bus sign. The [enclosure](#enclosure) holds one cut to 520 × 135 × 3 mm |

The panels are for indoor use. If the sign goes outside, even under an awning,
it needs a weatherproof box.

## Assembly

1. Push the Matrix Portal S3 onto the **input** connector on the back of the
   first panel. The arrows printed on the panel point away from the input.
2. Run the ribbon cable from that panel's **output** connector to the second panel's **input**.
3. Connect the power cables from both panels to the Matrix Portal's two screw
   terminals (red to +5V, black to GND). The ribbon cables carry no power.
4. Power comes in through the Matrix Portal's USB-C port.

If the left and right halves of the text end up swapped, swap the two panels'
positions. Don't change the code.

## Enclosure

A 3D-printed frame that holds the two panels side by side behind a tinted
acrylic sheet and hangs on the wall. It is modeled in OpenSCAD in
[cad/enclosure.scad](cad/enclosure.scad), adapted from
Adafruit's [MatrixPortal S3 animated message board](https://learn.adafruit.com/matrixportal-circuitpython-animated-message-board)
enclosure. The back is open.

![The enclosure seen from behind](cad/preview/back.png)

Brackets screw into the panels' own M3 holes. Each carries a dovetail tongue,
and the top and bottom strips slide onto those lengthwise. The strips' front
lips hold the acrylic against the panel faces, and the two sides cap the ends.
The assembled frame is 526.6 × 141.6 × 46 mm.

The Matrix Portal sits on the bottom edge on a 3 mm spacer plate, clamped under
two raised brackets. The bottom strip has an opening for USB-C, flexing tabs
over the UP and DOWN buttons and a pinhole for RESET.

![The Matrix Portal on its spacer plate](cad/preview/board.png)

The sign hangs on two French cleats. There are two wall cleats that take the
same hanger: one sticks on with adhesive strips, the other screws on.

![A hanger bracket on its wall cleat](cad/preview/hanger.png)

**Printing**

`cad/build.sh` exports each part to `cad/stl/` in its printing orientation and
redraws the images above. It needs [OpenSCAD](https://openscad.org). The parts
can also be exported one at a time by setting `part` in the Customizer.

| Part | Print | Goes |
| --- | --- | --- |
| `strip` | 3 | Top of both panels, bottom of the panel without the board |
| `strip_cutout` | 1 | Bottom of the panel with the board |
| `bracket_joint` | 1 | Top, across the join between the panels |
| `bracket_joint_raised` | 1 | Bottom, across the join, over the spacer plate |
| `bracket_mid` | 1 | Bottom center of the panel without the board |
| `bracket_mid_raised` | 1 | Bottom center of the panel with the board, over the spacer plate |
| `bracket_hanger` | 2 | Top center of each panel |
| `side` | 2 | Each end |
| `portal_plate` | 1 | Under the Matrix Portal |
| `wall_cleat_strip` or `wall_cleat_screw` | 2 | On the wall, 256 mm apart |

The strips are 256 mm long, so on a 256 mm bed they print diagonally.
`strip_test` and `strip_test_cutout` are short offcuts for checking the fit
before printing the full strips.

The dimensions at the top of the file were measured off these particular
panels. Check them against yours, the M3 hole spacing above all, before
printing.

## Software setup

The sign runs the C++ firmware in `firmware/`. (It started out in CircuitPython;
see the end of this page for why that changed.)

**1. Get a free Transport NSW API key**

- Sign up at https://opendata.transport.nsw.gov.au.
- Create an application and add the **Trip Planner APIs** to it.
- Copy the API key.

**2. Settings**

- Copy `settings.toml.example` to `settings.toml` in this folder.
- Fill in your WiFi name, WiFi password and the API key. The WiFi must be 2.4 GHz.
- Stops, headings, brightness, night hours and routes to leave off the sign are set in the same file.

Settings are built into the firmware, so after changing `settings.toml` you
build and upload again (step 3, or over WiFi as described below).

**3. Build and upload**

You need [PlatformIO](https://platformio.org/install), either the VS Code
extension or the command line. With the board plugged in over USB:

```plaintext
cd firmware
pio run -t upload
```

The first build downloads the ESP32 tools and takes several minutes. If the
board is still running CircuitPython (or anything else that isn't this
firmware), put it in bootloader mode first: hold **BOOT**, tap **RESET**,
release **BOOT**.

You'll see "CONNECTING TO WIFI", then "LOADING", then the buses.

## Checking on the sign and updating it over WiFi

Once the sign is on your network, open **http://bussign.local/** (or its IP
address) in a browser on the same network. The page shows whether WiFi and the
bus data are working, the last error, and a text picture of what the panels
are showing. **http://bussign.local/theme** lists the themes and changes the
theme, for when the buttons are out of reach.

**http://bussign.local/options** changes the theme, brightness, night hours,
routes to leave off and how soon a bus is hidden, without rebuilding. It also
turns the picture upside down, for standing the sign on a table instead of
hanging it (the two buttons swap roles to match). Anything changed there
overrides `settings.toml` and is remembered when the sign is switched off; set
it back to the `settings.toml` value and that file is in charge of it again.

To update the sign without unplugging it, set `OTA_PASSWORD` in
`settings.toml` and upload once over USB. After that:

- In a browser, go to http://bussign.local/update, log in as user `sign` with
  that password, and choose `firmware/.pio/build/sign/firmware.bin`.
- Or from the command line, after `pio run` in `firmware/`:

  ```plaintext
  curl -u sign:YOUR_PASSWORD -H "Origin: http://bussign.local" -F "firmware=@.pio/build/sign/firmware.bin" http://bussign.local/update
  ```

The password travels over your WiFi unencrypted, so don't reuse an important one.

## Messages on the sign

| Message | What it means |
|---|---|
| CHECK SETTINGS.TOML | WiFi name or API key is missing |
| NO WIFI / RETRYING | Can't reach the WiFi. The sign keeps trying and restarts itself after about half an hour |
| NO BUS DATA / RETRYING | WiFi is fine but Transport NSW didn't answer. The last good times stay up for 5 minutes |
| API KEY NOT ACCEPTED | The key is wrong, or the Trip Planner APIs weren't added to the application |

## For tinkering on a computer

```plaintext
cd firmware
pio test -e native     # tests for the time, parsing, layout and theme logic
```

The tests need a C++ compiler (g++) on the computer.

- `firmware/lib/sign/busdata.*` covers parsing the departures, grouping them by route, the clock and Sydney daylight saving.
- `firmware/lib/sign/signlayout.*` holds the colors, the two LED fonts and the destination shortening.
- `firmware/lib/sign/themes.*` holds the themes.
- `firmware/src/main.cpp` is the device: display, WiFi, fetching, buttons, status page.

**Adding a theme.** A theme is one function that draws the board of buses, plus
a line in the `THEMES` table in `themes.cpp`. Try the layout as a picture first
in `mockups/render.py` (needs Pillow), which draws `mockups/themes.png`:

```plaintext
python mockups/render.py              # redraw the pictures
python mockups/render.py --fixtures   # also regenerate the tests' expected pictures
```

The tests check each built theme against its picture pixel for pixel, so a
theme on the sign is exactly what the picture shows.

Destination abbreviations (e.g. "City Sussex St" → "CITY") are at the top of
`firmware/lib/sign/signlayout.cpp`.

To see detailed errors, open the board's USB serial port at 115200 baud
(`pio device monitor`). Typing `s` there prints the same status as the web page.

## The panels

These DFRobot panels are labelled `P4-2121-64X32-32S` with a connector marked
HUB75-E. Unlike most 64×32 panels, they light one row at a time using five
address lines and only half of the data pins. The firmware handles that by
treating each panel as 64 rows tall and drawing in the top half. A different
make of 64×32 panel would probably need that changed back in `startDisplay()`
in `main.cpp`.

## The original CircuitPython version

`code.py`, `busdata.py` and `signlayout.py` are the first version of the sign,
for CircuitPython 9 or 10, with `tests/` and `tools/preview.py` (which draws
`preview.png`) to go with them. It works, but on this board CircuitPython's
panel driver flashes ghost images whenever WiFi is busy, which the sign is
every 30 seconds. The C++ firmware uses a driver that doesn't have that
problem. The CircuitPython version still has the sign's first layout, two
buses each way with destinations and minutes late or early, and none of the
themes.

To go back, double-press **RESET**, drag the CircuitPython UF2 onto the
`MATRXS3BOOT` drive, then copy the three `.py` files, the two libraries
(`adafruit_requests`, `adafruit_connection_manager`) and `settings.toml` onto
`CIRCUITPY`.
