# IoT Based Smart Irrigation System

An ESP32 measures soil moisture, temperature and humidity, and waters the plant with a small pump. It shows the readings on an OLED display and serves its own web dashboard, so it needs no internet, app or cloud account.

- **Automatic watering** based on the plant, soil moisture, temperature and humidity
- **Dashboard** with live readings, a pump button, plant presets and graphs of the last hour
- **QR code** on the OLED that opens the dashboard
- **Demo mode** to set the readings by hand
- **Safety limit:** the pump never runs longer than 60 seconds in one go

<img src="docs/dashboard.png" alt="The dashboard, with made-up readings" width="420">

*The dashboard, with made-up readings.*

## Parts

| Part | Quantity |
|---|---|
| ESP32-C6-DevKitC-1 (an ESP32-C3 board also works, see [step 4](#4-upload-the-code)) | 1 |
| Capacitive soil moisture sensor | 1 |
| DHT11 temperature and humidity sensor | 1 |
| 0.96" I2C OLED display, 128 x 64, SSD1306 | 1 |
| 5 V relay module, 1 channel | 1 |
| Small DC water pump | 1 |
| Separate power supply that matches the pump's voltage | 1 |
| Breadboard and jumper wires | |
| 1N4007 diode across the pump (recommended) | 1 |
| 10 kΩ resistor between DATA and 3V3, only for a bare 4-pin DHT11 | 1 |

## Wiring

![Circuit diagram](docs/circuit.png)

| Board label | Connects to |
|---|---|
| 3V3 | VCC of the soil sensor, DHT11 and OLED |
| 5V | VCC of the relay module |
| G | GND of all four parts |
| 0 | Soil sensor AOUT |
| 3 | DHT11 DATA |
| 4 | OLED SDA |
| 5 | OLED SCL |
| 7 | Relay IN |

The pump has its own circuit: pump supply **+** to relay **COM**, relay **NO** to pump **+**, and pump **−** to supply **−**. The diode's striped end goes to pump **+**.

> [!WARNING]
> - Use a low-voltage DC pump only. Never connect this circuit to mains power.
> - Unplug USB before changing any wire.
> - Don't power the pump from the ESP32, and don't join the pump supply's − to the ESP32 ground.
> - Keep the electronics, including the top of the soil sensor, away from water.

## Running it

### 1. Install the Arduino tools

You need either the [Arduino IDE](https://www.arduino.cc/en/software) or [`arduino-cli`](https://arduino.github.io/arduino-cli/latest/installation/). On Arch Linux:

```sh
sudo pacman -S arduino-cli
```

On Linux, your user also needs access to the serial port. Log out and back in after running this:

```sh
sudo usermod -aG uucp $USER      # Arch
sudo usermod -aG dialout $USER   # Debian, Ubuntu, Fedora
```

### 2. Install the ESP32 core and the libraries

```sh
arduino-cli config init
arduino-cli config add board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index
arduino-cli core install esp32:esp32
arduino-cli lib install "Adafruit SSD1306" "Adafruit GFX Library" "DHT sensor library" "Adafruit Unified Sensor"
```

The ESP32 core is a large download, about 7 GB once installed. If `config init` says the file already exists, carry on with the next line.

Tested with esp32 core 4.0.0, Adafruit SSD1306 2.5.18, Adafruit GFX 2.0.1, DHT sensor library 1.4.7 and Adafruit Unified Sensor 1.2.0.

**Arduino IDE instead:** add the same URL under *File > Preferences > Additional boards manager URLs*. Install **esp32 by Espressif Systems** in the Boards Manager and the four libraries in the Library Manager.

### 3. Get the code and set up Wi-Fi

```sh
gh repo clone A7reus/smart-irrigation-system
cd smart-irrigation-system
cp smart_irrigation/wifi_secrets.example.h smart_irrigation/wifi_secrets.h
```

Edit `smart_irrigation/wifi_secrets.h`:

- **Own network (default):** leave `WIFI_NAME` empty. The ESP32 creates the network `Smart-Irrigation` with the password `irrigation123`. Change `AP_PASSWORD`, since the default is written here.
- **Your Wi-Fi:** fill in `WIFI_NAME` and `WIFI_PASSWORD`. It must be a 2.4 GHz network. If the ESP32 can't connect within 20 seconds, it creates its own network instead.

Git ignores `wifi_secrets.h`, so your password isn't uploaded.

### 4. Upload the code

**Disconnect the pump supply for the first upload.** Connect the board by USB and find its port:

```sh
arduino-cli board list
```

The ESP32-C6-DevKitC-1 has two USB-C ports, and each needs a slightly different command:

```sh
# Port marked USB
arduino-cli compile --upload -b esp32:esp32:esp32c6:CDCOnBoot=cdc -p /dev/ttyACM0 smart_irrigation

# Port marked UART
arduino-cli compile --upload -b esp32:esp32:esp32c6 -p /dev/ttyUSB0 smart_irrigation
```

Change the port if yours is different; on Windows it looks like `COM3`. For an ESP32-C3, replace `esp32c6` with `esp32c3`. The pins are the same. The code compiles for the C3 but has only been run on a C6.

**Arduino IDE instead:** open `smart_irrigation/smart_irrigation.ino`, choose the board **ESP32C6 Dev Module** and your port, and set *Tools > USB CDC On Boot* to **Enabled** if you use the port marked USB. Then click Upload.

### 5. Test the relay

Open the dashboard as described below and press the pump button with the pump supply still disconnected. The relay should click on and off to match the dashboard. If it works the wrong way round, change `RELAY_ACTIVE_LOW` in `config.h` and upload again. Then put the pump in water and connect its supply.

### 6. Calibrate the soil sensor

The moisture percentage is only a rough guess until you do this.

1. Put the sensor in dry soil and note the **Sensor reading** in mV on the dashboard.
2. Water the soil well, wait a few minutes and note the reading again.
3. Put the two numbers in `SOIL_DRY_MV` and `SOIL_WET_MV` in `config.h` and upload again.

## Using it

### Opening the dashboard

1. If the ESP32 made its own network, join `Smart-Irrigation` on your phone first.
2. Scan the QR code on the OLED, or open the address shown next to it. On its own network that is `http://192.168.4.1`.

The QR code shows for 20 seconds after startup. Press the **BOOT** button to see it again, or to close it early.

### Dashboard controls

| Control | What it does |
|---|---|
| Plant | Chooses the moisture levels at which watering starts and stops |
| Start and stop watering at | Sets your own levels, which switches the plant to **Custom** |
| Pump button | Turns the pump on or off, and turns automatic watering off |
| Automatic watering | Lets the ESP32 run the pump |
| Delay between automatic runs | Waiting time after each automatic run, 0 to 3600 seconds |
| History | Graphs of the last hour. Drag across them to read values |
| Set readings by hand | Demo mode. The sliders replace the sensors, and the pump reacts for real |

The plant, your custom levels, the delay and automatic watering are remembered after a restart. The graphs and demo mode are not.

### Demo without waiting for dry soil

1. Turn on **Set readings by hand**. Set moisture to 40%, temperature to 25 °C and humidity to 60%, and choose the plant **General**.
2. Turn on **Automatic watering**. The pump stays off, because it starts at 30%.
3. Set temperature to 35 °C and humidity to 40%. The start point rises to 44%, so the pump starts.
4. Set moisture to 80%. The pump stops.

## How automatic watering decides

Each plant has a start and a stop level for soil moisture:

| Plant | Start | Stop |
|---|---|---|
| General | 30% | 60% |
| Tomato | 60% | 90% |
| Pepper | 70% | 90% |
| Potato | 65% | 90% |
| Maize | 45% | 90% |
| Rice | 80% | 95% |
| Cactus | 15% | 40% |
| Custom | set on the dashboard | set on the dashboard |

Custom levels can start from 5% to 95%. The stop level must be at least 5 points higher, up to 100%.

The weather then moves the start level:

```
start = plant start + (temperature - 25) x 1.0 + (60 - humidity) x 0.2
```

The shift is limited to +15 and -10 points, and the result always stays at least 5 points below the stop level. This applies to custom levels too. The pump starts at or below this level. It stops at the plant's stop level, after 60 seconds, or if the soil sensor loses its signal. If the DHT11 fails, the plant's own start level is used.

**Where the numbers come from:** the start levels of the five crops are based on the soil water depletion fractions in [FAO Irrigation and Drainage Paper 56, Table 22](https://www.fao.org/4/x0490e/x0490e0e.htm). The paper also says that crops need water sooner in hot, dry weather. The exact weather formula, all the stop levels, and the General and Cactus levels are estimates.

## Settings

| File | Contents |
|---|---|
| [`config.h`](smart_irrigation/config.h) | Pins, relay type, display rotation, calibration, watering limits, graph length |
| [`plants.h`](smart_irrigation/plants.h) | Plant presets, one line per plant |
| `wifi_secrets.h` | Wi-Fi names and passwords |
| [`smart_irrigation.ino`](smart_irrigation/smart_irrigation.ino) | Main program: sensors, display, web server |
| [`pump_control.h`](smart_irrigation/pump_control.h) | Rules for when the pump runs |
| [`history.h`](smart_irrigation/history.h) | Stores the graph data in RAM |
| [`dashboard.h`](smart_irrigation/dashboard.h) | The web page |

## Troubleshooting

The board prints its readings every 5 seconds, which helps with most problems:

```sh
arduino-cli monitor -p /dev/ttyACM0 -c baudrate=115200
```

| Problem | What to try |
|---|---|
| Upload fails or the board isn't found | Try another USB cable, since some only charge. Hold **BOOT**, press and release **RESET**, release **BOOT**, then upload again |
| `OLED not found` | Check its four wires, then press **RESET**. SDA and SCL may be either way round |
| `DHT11 NO SIGNAL` | Check the DATA wire, and the 10 kΩ resistor if it's a bare 4-pin sensor |
| Soil reading jumps around | Check for a loose wire. An unconnected pin gives random values |
| Dashboard doesn't open | Check that the phone is on the right Wi-Fi, and turn off mobile data |
| Relay never turns off | The module may not work with 3.3 V signals. Use a transistor or a 3.3 V compatible module |
| Pump doesn't start in automatic mode | Compare the moisture with the start level on the dashboard, and look for a countdown under the pump |
| Screen is upside down | Change `OLED_ROTATION` in `config.h` |

## Limitations

- The dashboard has no login. Anyone on the same Wi-Fi network can control the pump.
- The graphs are kept in RAM, so a restart clears them. This avoids wearing out the flash memory.
