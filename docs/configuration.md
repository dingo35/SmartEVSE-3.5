
# How to configure
* First configure all settings that are shown to you (see below); don't configure your MAINSMET
* Now you are ready to test/operate your SmartEVSE in its simplest mode, called Normal Mode.
* If your EV charges at MAX current, everything works as expected, and you don't have a MAINSMET, you are done!
* If you have a MAINSMET, configure it now; browse through the settings again, since now other options have opened up
* If you feed meter data through an API, set up the feed before selecting "API" as the meter type. The mains and EV meters accept REST or MQTT. Use MQTT for the circuit meter. Send fresh readings regularly (preferably every 1–5 seconds). See [Feeding external meter readings](#feeding-external-meter-readings) for timeouts and test scripts.
* If you configured MULTIple SmartEVSE's, follow the instructions below
* Put your SmartEVSE in Solar Mode, and some specific settings for Solar Mode will open up
* Now your SmartEVSE is ready for use!
* If you, for some reason, need to reset your SmartEVSE to factory settings, browse to the `http://<your-smartevse>/erasesettings` webpage, and your SmartEVSE will be reset.

# All menu options on the LCD screen:
## MODE
By default, you are in normal EVSE mode. You can also choose smart mode or solar mode, but these modes require configuring a [MAINS MET](#mains-met) to function.

- **Normal**: The EV will charge with the current set at [MAX](#max).
- **Smart**: The EV will charge with a dynamic charge current, depending on [MAINSMET](#mains-met) data, [MAINS](#mains), [MAX](#max) and [MIN](#min) settings.
- **Solar**: The EV will charge using solar power.

## CONFIG
Configure SmartEVSE with Type 2 Socket or fixed cable.

- **Socket**: The SmartEVSE is connected to a socket, so it will need to sense the cable used for its maximum capacity.
- **Fixed**: The SmartEVSE is connected to a fixed cable, and MAX will determine your maximum charge current.

## LOCK
Only appears when [CONFIG](#config) is set to **Socket**.

- **Disabled**: No lock is used.
- **Solenoid**: Dostar, DUOSIDA DSIEC-ELB / ELM, or Ratio lock.
- **Motor**: Signal wire reversed, DUOSIDA DSIEC-EL or Phoenix Contact.

## PWR SHARE
Power Share (formerly LOAD BAL). 2 Upto 8 SmartEVSE’s can be connected via Modbus, and the available power will be shared.

- **Disabled**: Power sharing is not used (single SmartEVSE).
- **Master**: Set the first SmartEVSE to Master. Only one Master should be set.
- **Node1-7**: Set the other SmartEVSE’s to Node 1-7.

## MAINS MET
Only appears if [MODE](#mode) is **Smart** or **Solar**. Set the type of MAINS kWh Meter.

- **Disabled**: No MAINS meter connected (only Normal mode possible).
- **Sensorbox**: The Sensorbox sends measurement data to the SmartEVSE.
- **API**: MAINS meter data is fed through the [REST API](REST_API.md) or [MQTT API](#mqtt-api).
- **Phoenix C** / **Finder** / **...** / **Custom**: A Modbus kWh meter is used.
- **Homewizrd**: Mains meter data is polled from a network connected HomeWizard meter (P1 or kWh).

**Note**:  
- Eastron1P is for single-phase Eastron meters.  
- Eastron3P is for Eastron three-phase meters.  
- InvEastron is for Eastron three-phase meters fed from below (inverted).

If MAINS MET is not **Disabled** and not **API** and not **HomeWizrd**, these settings appear:

- **MAINSADR**: Set the Modbus address for the kWh meter.
- **GRID**: 3 or 4 wire (only appears when Sensorbox with CT’s is used).
  - **4Wire**: Star connection with 3 phase wires and neutral.
  - **3Wire**: Delta connection with 3 phase wires without neutral.

If MAINS MET is **HomeWizrd**, this settings appears:

- **MAINS HST**: Select a networked meter through a list of mDNS discovered hosts. Select 'Discover' to manually re-scan for meters.

## CIRCT MET
Set Type of kWh Meter (measures power and charged energy) of the circuit this SmartEVSE is on; only configure this when you are in "subpanel configuration", see [Installation](installation.md).

- **Disabled**: No circuit meter connected.
- **API**: Circuit meter currents are fed through [MQTT](#circuit-meter).
- **Phoenix C** / **Finder** / **...** / **Custom**: A Modbus kWh meter is used.

**Note**:
- Eastron1P is for single-phase Eastron meters.
- Eastron3P is for Eastron three-phase meters.
- InvEastron is for Eastron’s three-phase meter fed from below (inverted).

If CIRCT MET is not **Disabled** and not **API** and not **Homewizrd**, this setting appears:

- **CIRCT ADR**: Set the Modbus address for the Circuit Meter.

If CIRCT MET is **HomeWizrd**, this setting appears:

- **CIRCT HST**: Select a networked meter through a list of mDNS discovered hosts. Select 'Discover' to manually re-scan for meters.

## EV METER
Set Type of EV kWh Meter (measures power and charged energy)

- **Disabled**: No EV meter connected.
- **API**: EV meter data is fed through the REST API or MQTT API.
- **Phoenix C** / **Finder** / **...** / **Custom**: A Modbus kWh meter is used.
- **HomeWizrd**: A Networked Homewizard meter is used.

**Note**:  
- Eastron1P is for single-phase Eastron meters.  
- Eastron3P is for Eastron three-phase meters.  
- InvEastron is for Eastron’s three-phase meter fed from below (inverted).

If EV METER is not **Disabled** and not **API** and not **Homewizrd**, this setting appears:

- **EV ADR**: Set the Modbus address for the EV Meter.

If EV METER is **HomeWizrd**, this setting appears:

- **EV HST**: Select a networked meter through a list of mDNS discovered hosts. Select 'Discover' to manually re-scan for meters.

## MAINS
Only appears when a [MAINS MET](#mains-met) is configured. Set max mains current (10-200A) per phase.

## MIN
Only appears when a [MAINS MET](#mains-met) is configured. Set the min charge current for the EV (6-16A) per phase.

## MAX
Set the MAX charge current for the EV: (10-80A) per phase. If [CONFIG](#config) is set to **Fixed**, configure MAX to be lower than or equal to the maximum current that your fixed cable can carry.

## CIRCUIT
Only appears when [PWR SHARE](#pwr-share) is set to **Master** or a [CIRCT MET](#circt-met) is configured, in **Smart** or **Solar** mode. Set the max current the EVSE circuit can handle (power sharing): 10-200A. When no [CIRCT MET](#circt-met) is configured, it will only limit the total current the **Master** is using for itself and other connected SmartEVSEs.

## START
Only shown when [MODE](#mode) is set to **Solar** and [PWR SHARE](#pwr-share) is set to **Disabled** or **Master**. Set the current at which the EV should start solar charging: -0 to -48A (sum of all phases).

## STOP  
Only shown when [MODE](#mode) is set to **Solar** and [PWR SHARE](#pwr-share) is set to **Disabled** or **Master**. Stop charging when there is not enough solar power available. 1-60 minutes or
  - **Disabled**: Never stop charging.  
 
## IMPORT
Only shown when [MODE](#mode) is set to **Solar** and [PWR SHARE](#pwr-share) is set to **Disabled** or **Master**. Allow additional grid power when solar charging: 0-20A (sum of all phases). Use this when there is not enough solar power but you want to use as much solar power as possible.

**Important Note**: START and IMPORT are summed over all phases, and MIN is per phase!

## SWITCH
Set the Function of an External Switch (Pin SW or Connector P2).

- **Disabled**: A push button can be used to stop charging.
- **Access B**: A momentary push button is used to enable/disable access to the charging station.
- **Access S**: A toggle switch is used to enable/disable access to the charging station.
- **Sma-Sol B**: A momentary push button is used to switch between Smart and Solar modes.
- **Sma-Sol S**: A toggle switch is used to switch between Smart and Solar modes.
- **Grid Relay**: A relay from your energy provider is connected; when the relay is open, power usage is limited to 4.2kW (Energy Industry Act, par 14a).
- **Custom B**: A momentary push button can be used for external integrations.
- **Custom S**: A toggle switch can be used for external integrations.

## LED MODE
Select the LED color scheme for the SmartEVSE.

- **Standard**: The default green/red color scheme. Green = Normal or Smart mode, Yellow = Solar mode. Red indicates errors or waiting. Custom LED colors can be set via MQTT.
- **Public**: The color scheme used for public charging stations. Green = available, Blue (static) = EV connected / charging finished, Blue (fading) = charging, Yellow = reserved / waiting, Red = error / fault. Note that the blue LED output is only available on the 6 pin Button connector.

## RCMON
Residual Current Monitor (RCM14) plugged into connector RCM14 / P1.

- **Disabled**: The RCD option is not used.
- **Enabled**: When a fault current is detected, the contactor will be opened.

## RFID
Use an RFID Card Reader to Enable/Disable Access to the EVSE. A maximum of 100 RFID cards can be stored. Only a push button can be used simultaneously with the RFID reader.

- **Disabled**: RFID reader turned off.
- **EnableAll**: Accept all learned cards for enabling/disabling the SmartEVSE.
- **EnableOne**: Only allow a single (learned) card for enabling/disabling the SmartEVSE.
  - In this mode, the lock (if used) will lock the cable in the charging socket, and the same card is used to unlock it.
- **Learn**: Learn a new card and store it in the SmartEVSE. Present a card in front of the reader, and "Card Stored" will be shown.
- **Delete**: Erase a previously learned card. Hold the card in front of the reader, and "Card Deleted" will be shown.
- **DeleteAll**: Erase all cards from the SmartEVSE.
- **Rmt/OCPP**: Authorize remotely over OCPP and bypass the SmartEVSE's local RFID storage.

## WIFI
Enable Wifi connection to your network.

- **Disabled**: Wifi connection is disabled.
- **SetupWifi** 
  - v3.9.0 or newer:
  The SmartEVSE presents itself as a Wifi Acces Point with SSID "SmartEVSE-config"; the password is displayed at the top line of your LCD display. Connect with your phone to that access point, go to [http://192.168.4.1/](http://192.168.4.1/) and configure your Wifi SSID and password.
  - v3.6.4 until v3.8.x:
    - Connect your smartphone to the wifi network you want your SmartEVSE connected to.
Note: If you have a multi AP setup, with the same SSID, you need to be connected to the desired AP, as the configuration is based on the BSSID, so it will choos the specific AP your phone is connected to.
    - Download and run the ESPTouch app from your favorite app store [Android](https://play.google.com/store/apps/details?id=com.fyent.esptouch.android&hl=en_US:) (please ignore the strange Author name) or [Apple](https://apps.apple.com/us/app/espressif-esptouch/id1071176700) or  [Github](https://github.com/EspressifApp/EsptouchForAndroid) (for source code).
    - Choose EspTouch V2.
    - Fill in the key (password) of the wifi network.
    - Fill in **1** in device count for provisioning.
    - On the SmartEVSE LCD screen, select **Wifi**, select **SetupWifi**
    - Press the middle button to start the configuration procedure.
    - Once pressed, the bottom line shows you a 16 character key, first 8 are 01234567. note that from this point on, you have 120s TO FINISH this procedure!
    - Fill in that key in the ESPTouch app, in the AES Key field
    - Leave Custom Data empty
    - Press **Confirm**, within 30 seconds the app will confirm a MAC address and an IP address.
    - You are connected now. If you want special stuff (static IP address, special DNS address), configure them on your AP/router.

  - v3.6.4 and until v3.8.x: BACKUP PROCEDURE: if you don't get it to work with the ESPTouch app, there is a backup procedure:
    - connect your SmartEVSE with a USB cable to your PC
    - install the USB driver (Windows) or not (Linux) for ESP32 chipset
    - connect your favorite serial terminal to the appropriate port,
    - use the following settings:
      - 115200 bps
      - 8 bits
      - no parity
      - 1 stopbit
    - on the SmartEVSE LCD screen, select "Wifi", select "SetupWifi"
    - press the middle button to start the configuration procedure
    - on your terminal window you should see a request to enter your WiFi access point SSID and password. 
    - the controller should now connect to WiFi.
  - v3.6.3 or older:
  The SmartEVSE presents itself as a Wifi Acces Point with SSID "smartevse-xxxx". Connect with your phone to that access point, go to [http://192.168.4.1/](http://192.168.4.1/) and configure your Wifi SSID and key (password).
- **Enabled**: Connect to your network via Wifi.

## AUTOUPDAT
Only appears when [WIFI](#wifi) is **Enabled**. Automatic update of the SmartEVSE firmware.

- **Disabled**: No automatic update.
- **Enabled**: Checks daily for a new stable firmware version and installs it when no EV is connected.  
  **Note**: This will not work if your version is not in the format `vx.y.z` (e.g., v3.6.1). Locally compiled versions or RCx versions will not auto-update.

## APP PIN
Only appears when [WIFI](#wifi) is **Enabled**. Generate a 6-digit pairing PIN for connecting the SmartEVSE mobile app.

- Press the middle button to generate a new PIN.
- The PIN is displayed on the LCD screen and is valid for 2 minutes.
- Enter this PIN in the SmartEVSE mobile app to pair your device.
- The PIN is automatically cleared when you exit the menu or after the timeout expires.

## APP SERVR
Only appears when [WIFI](#wifi) is **Enabled**. Enable or disable the connection to the SmartEVSE cloud server for mobile app integration.

- **Disabled**: No connection to the SmartEVSE server.
- **Enabled**: Connect to `mqtt.smartevse.nl` for mobile app communication.

When enabled, the top row shows the current connection status:
- **Connected to server**: Successfully connected to the SmartEVSE server.
- **No server connection**: Not connected to the server.

This feature uses a unique per-device key stored in the controller. If you somehow erased the controller completely this data will be lost, and the controller will not be able to connect to the server. 

## MAX TEMP
Maximum allowed temperature for your SmartEVSE: 40-75°C (default 65°C).  
Charging will stop once the internal temperature reaches this threshold and resume once it drops to 55°C.

## CAPACITY MODE
In line with a EU directive, electricity providers can implement a "capacity rate" for consumers, encouraging more balanced energy consumption. This approach aims to smooth out usage patterns and reduce peak demand.
If you are unsure how to configure this, it is recommended to leave the setting at its default value, "Disabled".

Only appears when a [MAINSMET](#mains-met) is configured; it only applies to Smart or Solar mode.
In addition to other limits (Mains, MaxCircuit), the charging current will be restricted to ensure that the total current across all phases does not exceed the maximum current (Fixed) or power (Interval, Flanders) setting.

These settings can also be set at the `http://<your-smartevse>/capacity.html` webpage, that can also be reached through the "Capacity" button on the web dashboard.
The possible settings are:
- **Disabled**: No capacity rate limiting is exercised. For most users this is the normal setting.
- **Fixed**: In addition to other limits (Mains, MaxCircuit), the charging current will be restricted to ensure that the total current across all phases does not exceed the maximum current, as specified in the [CAPACITY](#capacity) setting.
- **Interval**: The power summed over all three phases will be limited according to the interval settings, which you can specify on the `http://<your-smartevse>/capacity.html` webpage.
- **Flanders**: The power summed over all three phases will be limited to stay under 2500W ceiling, but if other users "up" the ceiling, SmartEVSE will obey the new ceiling; SmartEVSE tries to minimize cost obeying these rules, currently used in Flanders (Belgium), as specified [here](https://www.vlaamsenutsregulator.be/elektriciteit-en-aardgas/nettarieven/capaciteitstarief).

For debugging and monitoring purposes you can navigate to `http://<your-smartevse>/power_day` , which will show you the recorded power usage of the MAINSMeter for the last 24 hours, in 15 minute intervals. For this to work your MainsMeter has to report its total power of the phases to the SmartEVSE, either by MQTT or modbus.
Please note this is the power as reported by your MAINSMeter, so it is not the power given out by your SmartEVSE !!

## CAPACITY
Only appears when a [CAPACITYMODE](#capacity-mode) is configured to "Fixed". Maximum allowed mains current summed over all phases: 10-600A. Used for the EU Capacity rate limiting.

## CAP STOP
Only appears when [CAPACITY](#capacity) is configured. Timer in minutes. If CAPACITY is exceeded, charging will not immediately stop but will wait until the timer expires.  
- If set to **Disabled**, charging stops immediately when CAPACITY is exceeded.

## LCD PIN
Pin code so that you can use the buttons on the LCD menu on the web-interface.
Left button increases the digit by one, Right button goes to next digit, Middle button ends entry.

## CONTACT2
Use a second contactor (C2) to switch phases L2 and L3. 

- **Not present**: The second contactor is not present, and SmartEVSE assumes 3-phase charging.
- **Always Off**: C2 is always off, single-phase charging. WE RECOMMEND THIS SETTING IF YOU ARE SINGLE PHASE CHARGING IN SOLAR MODE, EVEN IF YOU DONT HAVE A second contactor INSTALLED!
- **Always On**: C2 is always on, three-phase charging (default).
- **Solar Off**: C2 is always on except in Solar Mode, where it is always off.
- **Auto**: (only available when POWER SHARE Disabled or Master): SmartEVSE starts charging at 3-phase, but in Solar Mode, it will switch off C2 when there is not enough current for 3 phases, continuing on 1 phase; if there is enough current it will switch on C2, continuing on 3 phases. In Smart mode we will charge 3P, since we assume you are switching to Smart mode because not enough sun is available for Solar mode.

**Important**: Wire your C2 contactor according to the schematics in the [Hardware installation](installation.md).

# SINGLE PHASE CHARGING

SmartEVSE calculates with currents per phase; a problem arises in Solar mode, because there Isum (the sum of the currents of all phases) has to be guarded; to calculate with it per phase you have to know the number of phases you are charging.
We try to detect the number of phases you are charging with, with the help of the settings of the second contator C2 and the EVMeter, if present.
This detection can fail easily; not always an EVMeter is present, and even if there is, an EV could determine to start charging at one phase and later on add more phases (Teslas are known to do this); an EV could even decide during the charging process to stop charging on certain phases.
We could introduce a setting "1phase/3phase" charging, but this setting would be EV dependent if you are on a 3 phase grid; so you would have to change the setting every time another EV connects to your SmartEVSE.

Currently the most reliable way to get the correct behaviour at Solar mode is:
- if you are on a 3 phase grid and you are 3 phase charging, you have no problem
- if you are on a 3 phase grid and you are 1 phase charging in Solar mode, set CONTACT2 to "Always Off", even if you don't have a second contactor installed; it will tell the algorithm to calculate with single phase
- if you are on a 1 phase grid, set CONTACT2 to "Always Off" since you will always be charging single phase

If you are at Smart mode you just set CONTACT2 to the appropriate setting as documented above.

# OCPP (Open Charge Point Protocol)

Connect your charge point to a backend server. This allows you to use the SmartEVSE as a public charging station, or to bill a company or user for electricity costs.

## Setup

You will need a Backend Provider (BP) that supports the **OCPP 1.6j** protocol. The BP monitors your charger usage, bills the appropriate user and/or company, and pays you your share.

1. Configure the OCPP connection in the **OCPP section** of the SmartEVSE dashboard (identifiers, server URL, credentials).
2. Configure an [EV METER](#ev-meter) to measure the energy supplied to the car.
3. To use the **RFID reader** with OCPP, set the [RFID](#rfid) mode to **Rmt/OCPP**. Note that other RFID modes override OCPP access control.

## Requirements and limitations

- If the backend uses **OCPP SmartCharging** the SmartEVSE internal power sharing [PWR SHARE](#pwr-share) has to be turned off.
- **Remote firmware updates** are supported over OCPP. The SmartEVSE only accepts `http://` URLs pointing to signed firmware files.

For user experiences with backend providers, see [OCPP Backends](ocpp.md).

# REST API

For the specification of the REST API, see [REST API](REST_API.md)

# MQTT API

SmartEVSE can publish charging status, meter readings and other information to an MQTT broker. It can also receive commands and external meter readings via MQTT. This allows integrations with Home Assistant, Node-RED and other MQTT clients without polling the REST API.

## MQTT configuration

Open the SmartEVSE web interface and configure the MQTT connection. You need a reachable MQTT broker, such as Mosquitto.

| Setting | Description |
| --- | --- |
| Enable MQTT | Enable or disable the connection to your broker. |
| Broker address | Hostname or IPv4 address, up to 65 bytes. Set the port and TLS separately. |
| Port | Broker port, `1`–`65535`. Clear the field before saving to use `1883` without TLS or `8883` with TLS. |
| Username | Broker username, if required, up to 64 bytes. |
| Password | Broker password, if required, up to 128 bytes. Leaving this field empty in the web interface keeps the saved password, if any. |
| TLS | Enable an encrypted connection on firmware using the ESP MQTT client. The alternative Mongoose MQTT client uses plain MQTT. |
| CA certificate | With TLS enabled, paste the CA certificate in PEM format for your broker. Saving an empty certificate field uses the built-in Let's Encrypt ISRG Root X1. |
| Topic prefix | Unique prefix for this device. Leave empty to use `SmartEVSE/<serial number>` (for example, `SmartEVSE/12345`). |

Use a different prefix for every SmartEVSE connected to the same broker. The web interface limits the prefix to 32 bytes. When MQTT is enabled, use nonempty topic levels separated by `/` and omit `+`, `#` and control characters.

The firmware uses `SmartEVSE/<serial number>` when no prefix is stored or when you save an empty field. A firmware upgrade reuses any saved prefix verbatim, including `SmartEVSE-<serial number>` on older installations. On upgrade from firmware without the Enable MQTT setting, a saved broker address enables MQTT.

After saving, check the connection status in the web interface. When connected, SmartEVSE automatically publishes Home Assistant MQTT discovery messages. See [Integration with Home Assistant](#integration-with-home-assistant).

Use the prefix shown in the web interface in your automations. If you change it, update your subscribers and publishers to match.

## Testing your MQTT connection

MQTT Explorer is a graphical MQTT client for Windows, macOS and Linux. Connect it to the broker configured in SmartEVSE and look for your device's topic prefix in the topic tree, such as `SmartEVSE/12345`. You can inspect incoming messages and publish test messages. [Download MQTT Explorer](https://mqtt-explorer.com/#download)

The examples below use the Mosquitto command-line clients (`mosquitto_sub` and `mosquitto_pub`). Set the broker details and device prefix to match your installation. For a TLS broker, also set the appropriate port and certificate options for these clients. Omit the username and password options if your broker does not require authentication.

```bash
BROKER=192.168.1.10
PORT=1883
MQTT_USER='username'
MQTT_PASSWORD='password'
PREFIX='SmartEVSE/12345'

mosquitto_sub -v -h "$BROKER" -p "$PORT" -u "$MQTT_USER" -P "$MQTT_PASSWORD" -t "$PREFIX/#"
```

This subscribes to all topics for the selected SmartEVSE. Use `SmartEVSE/#` to monitor devices that use the default prefix, or `#` to monitor all ordinary topics on the broker.

The topic `$PREFIX/connected` reports `online` when SmartEVSE connects. The broker publishes the registered `offline` Last Will after an unexpected disconnect. The ESP MQTT client also attempts to publish `offline` before closing its connection. These messages are retained. The Last Will may take some time to appear after a network failure. To verify that live data is being received, also check a periodically updated topic, such as `$PREFIX/ESPUptime`.

> [!TIP]
> If no live messages arrive, check the broker address, port, authentication, TLS settings, topic prefix and broker access permissions. The broker must allow SmartEVSE to subscribe to its command topics and publish its status and discovery topics.

## MQTT topic reference

All topic names below are relative to the configured prefix. For example, `/Set/Mode` refers to `SmartEVSE/12345/Set/Mode` when the default prefix for serial number 12345 is used. Topic names and text payloads are case-sensitive.

Payloads are plain text (including numbers), not JSON. Unless otherwise specified, currents are expressed in deciamperes (dA): `10 dA = 1 A`, so `160` represents 16.0 A. Power is expressed in watts (W) and energy in watt-hours (Wh).

### Command topics (subscribe)

SmartEVSE subscribes to `<prefix>/Set/#` with QoS 1. Publish to the following topics to control the charger or supply external measurements. QoS 1 confirms MQTT delivery, not whether the firmware accepted a command; check the corresponding state topic where available.

Use non-retained messages for commands and live meter readings. A retained command could be replayed after reconnecting, and a retained measurement could be mistaken for a fresh reading.

#### Charging and control

| Topic | Accepted payload | Description / example |
| --- | --- | --- |
| `/Set/Mode` | `Off`, `Normal`, `Smart`, `Solar`, `Pause` | Set the operating mode or charging access. Example: `Smart`. Selecting `Solar` clears the current override. |
| `/Set/CurrentOverride` | Integer, dA | Override the charging current in Normal or Smart mode, within the configured minimum and maximum current. `150` = 15 A; `0` clears the override. A nonzero override is not accepted on a Power Share node. |
| `/Set/CurrentMaxSumMains` | `0` or integer `10`–`600`, A | Set the [CAPACITY](#capacity) limit (sum of currents across all three mains phases). `60` = 60 A total; `0` disables the limit. Not accepted on a Power Share node. Unlike most current topics, this uses whole amperes. |
| `/Set/CustomButton` | `On`, `Off` | Set the custom button state. Example: `On`. |
| `/Set/CableLock` | `0`, `1` | Set the permanent cable lock: `1` keeps the cable locked, `0` allows normal automatic locking/unlocking. Requires supported lock hardware. |
| `/Set/EnableC2` | `0`–`4` or the corresponding text | Configure the second contactor: `0` = `Not present`, `1` = `Always Off`, `2` = `Solar Off`, `3` = `Always On`, `4` = `Auto`. Example: `Auto`. |
| `/Set/CPPWMOverride` | `-1`, `0`–`1024` | Override the Control Pilot PWM value. `-1` releases the override, `0` disconnects the pilot, positive values set the raw PWM duty value (1024 = 100%). Advanced use only. |
| `/Set/RFID` | 12 or 14 hexadecimal characters | Submit a 6- or 7-byte RFID UID for normal RFID processing. Example: `112233445566`. Requires an enabled RFID reader. |

> [!WARNING]
> Do not change the second contactor configuration while charging. The Control Pilot PWM override is an advanced diagnostic control, not a substitute for normal charge-current control. Use `/Set/CurrentOverride` for normal current control.

#### External meters and home battery

| Topic | Accepted payload | Description / example |
| --- | --- | --- |
| `/Set/MainsMeter` | `L1:L2:L3`, `L1:L2:L3:P:E` or `L1:L2:L3:P:E:V` | Mains measurements. Example: `120:-30:80`. `V` is the optional L1 voltage in dV, used by the capacity modes. Requires Mains Meter = API and a standalone or master controller. |
| `/Set/EVMeter` | `L1:L2:L3:P:E` | EV charging meter measurements. Example: `160:160:160:11040:2500`. Requires EV Meter = API. |
| `/Set/CircuitMeter` | `L1:L2:L3` | Circuit current measurements. Example: `180:120:95`. Requires Circuit Meter = API. |
| `/Set/HomeBatteryCurrent` | Signed integer, dA | Total home battery current. `100` = charging at 10 A; `-50` = discharging at 5 A. Used for Solar mode compensation, not accepted on a Power Share node. |

For meter payloads, `L1`, `L2` and `L3` are the currents per phase in dA, `P` is power in W and `E` is cumulative imported energy in Wh. See [Feeding external meter readings](#feeding-external-meter-readings) for details and update intervals.

#### LED colors

All color commands accept three comma-separated integers (`R,G,B`) in the range 0–255. Their corresponding published state topics use the same format.

| Topic | Description | Example payload |
| --- | --- | --- |
| `/Set/ColorOff` | Off mode color | `255,0,0` |
| `/Set/ColorNormal` | Normal mode color | `0,0,255` |
| `/Set/ColorSmart` | Smart mode color | `0,255,0` |
| `/Set/ColorSolar` | Solar mode color | `255,255,0` |
| `/Set/ColorCustom` | Custom LED color | `128,0,255` |

### Published topics (state)

SmartEVSE publishes the following topics with QoS 0. Most state and measurement values are refreshed approximately every 11 seconds and may be published sooner after a state change or command. Connection and Home Assistant discovery messages are published when connecting, rather than as part of the periodic state update.

The **Retained** column indicates whether the broker stores the last published value for new subscribers. A retained value is not proof that the device is currently connected or that the measurement is fresh. Check `/connected` and live updates as appropriate.

Some topics are published only when the corresponding hardware or meter is configured, or when data is available. The **Condition** column identifies these cases; `—` means no additional condition in the MQTT publisher.

#### Charging status and settings

| Topic | Payload / unit | Description | Retained | Condition |
| --- | --- | --- | --- | --- |
| `/Mode` | `Off`, `Normal`, `Smart`, `Solar`, `Pause` (or `N/A`) | Current operating mode/access state. | Yes | — |
| `/Access` | `Allow`, `Deny`, `Pause` (or `N/A`) | Charging access status. | Yes | — |
| `/State` | Text | Human-readable charging state, e.g. `Ready to Charge`, `Connected to EV`, `Charging`. | Yes | — |
| `/StateID` | Text | Internal charging state name, e.g. `A`, `B`, `C`, `B1`, `C1`; not a numeric ID. | Yes | — |
| `/Error` | Text | Current error indication, e.g. `None`, `Communication Error`. | Yes | — |
| `/EVPlugState` | `Connected`, `Disconnected` | EV connection detected via the Control Pilot. | Yes | — |
| `/ChargeCurrent` | dA | Allocated charging current (not measured EV current). | Yes | — |
| `/ChargeCurrentOverride` | dA | Current override; `0` means no override. | Yes | — |
| `/MaxCurrent` | dA | Configured maximum charging current. | Yes | — |
| `/NrOfPhases` | Integer | Number of charging phases. | Yes | — |
| `/MaxSumMains` | A | Configured total mains current limit; `0` disables it. | Yes | — |
| `/MaxSumMainsTime` | min | Configured time limit for exceeding the total mains current limit. | Yes | — |
| `/SolarStopTimer` | s | Solar charging stop timer. | No | — |
| `/LoadBl` | Integer | Power Share role: `0` standalone, `1` master, `2`–`8` nodes 1–7. | Yes | — |
| `/EnableC2` | Text | Second contactor setting (see command topic). | Yes | — |
| `/CustomButton` | `On`, `Off` | Custom button state. | No | — |
| `/CustomButtonPressTime` | ms | Time between pressing and releasing the configured switch input. | No | Switch input release |
| `/CableLock` | `0`, `1` | Cable lock setting, not a physical lock position sensor. | Yes | Lock hardware configured |

#### Mains meter

| Topic | Unit | Description | Retained | Condition |
| --- | --- | --- | --- | --- |
| `/MainsCurrentL1` | dA | Mains current on L1 after any home battery compensation. | No | Mains meter |
| `/MainsCurrentL2` | dA | Mains current on L2 after any home battery compensation. | No | Mains meter |
| `/MainsCurrentL3` | dA | Mains current on L3 after any home battery compensation. | No | Mains meter |
| `/MainsImportActiveEnergy` | Wh | Cumulative imported energy. | No | Mains meter, nonzero value |
| `/MainsExportActiveEnergy` | Wh | Cumulative exported energy. | No | Mains meter, nonzero value |

#### EV meter

| Topic | Unit | Description | Retained | Condition |
| --- | --- | --- | --- | --- |
| `/EVCurrentL1` | dA | Measured EV current on L1. | No | EV meter |
| `/EVCurrentL2` | dA | Measured EV current on L2. | No | EV meter |
| `/EVCurrentL3` | dA | Measured EV current on L3. | No | EV meter |
| `/EVChargePower` | W | Measured EV charging power (all phases). | No | EV meter |
| `/EVEnergyCharged` | Wh | Energy charged during the current/last EV connection. | Yes | EV meter |
| `/EVTotalEnergyCharged` | Wh | Cumulative net energy (import minus export). | No | EV meter, nonzero value |
| `/EVImportActiveEnergy` | Wh | Cumulative imported energy. | No | EV meter, nonzero value |
| `/EVExportActiveEnergy` | Wh | Cumulative exported energy. | No | EV meter, nonzero value |

#### Circuit meter and home battery

| Topic | Unit | Description | Retained | Condition |
| --- | --- | --- | --- | --- |
| `/CircuitCurrentL1` | dA | Circuit current on L1. | No | Circuit meter |
| `/CircuitCurrentL2` | dA | Circuit current on L2. | No | Circuit meter |
| `/CircuitCurrentL3` | dA | Circuit current on L3. | No | Circuit meter |
| `/CircuitPower` | W | Circuit power. | No | Circuit meter |
| `/CircuitTotalEnergy` | Wh | Circuit net energy (import minus export). | No | Circuit meter |
| `/CircuitImportActiveEnergy` | Wh | Cumulative imported circuit energy. | No | Circuit meter, nonzero value |
| `/CircuitExportActiveEnergy` | Wh | Cumulative exported circuit energy. | No | Circuit meter, nonzero value |
| `/HomeBatteryCurrent` | dA | Last supplied total home battery current. | No | Battery update timestamp present |

When Circuit Meter = API, MQTT supplies only the three phase currents. The circuit power and energy topics are not populated by `/Set/CircuitMeter` and may remain zero or unchanged. A mains power value can be supplied via `/Set/MainsMeter`, but there is no corresponding mains power topic in the periodic MQTT publisher.

#### Connection and diagnostics

| Topic | Payload / unit | Description | Retained | Condition |
| --- | --- | --- | --- | --- |
| `/connected` | `online`, `offline` | MQTT availability. See [Testing your MQTT connection](#testing-your-mqtt-connection). | Yes | Connection events |
| `/ESPTemp` | °C | EVSE temperature. | No | — |
| `/ESPUptime` | s | Time since boot. | No | — |
| `/WiFiSSID` | Text | Wi-Fi network name. | Yes | — |
| `/WiFiBSSID` | Text | Wi-Fi access point MAC address. | Yes | — |
| `/WiFiRSSI` | dBm | Wi-Fi received signal strength. | No | — |
| `/OCPP` | `Enabled`, `Disabled` | OCPP configuration status. | Yes | — |
| `/OCPPConnection` | `Connected`, `Disconnected` | OCPP backend connection status. | No | — |
| `/RFID` | Text | RFID reader status, e.g. `Not Installed` or `Ready to read card`. | Yes | — |
| `/RFIDLastRead` | Hexadecimal UID | Last RFID card data. | Yes | RFID reader enabled |
| `/PairingPin` | Text | SmartEVSE app pairing PIN (may be empty). | Yes | — |

#### LED colors

| Topic | Payload | Description | Retained | Condition |
| --- | --- | --- | --- | --- |
| `/LEDColorOff` | `R,G,B` | Off mode color. | Yes | — |
| `/LEDColorNormal` | `R,G,B` | Normal mode color. | Yes | — |
| `/LEDColorSmart` | `R,G,B` | Smart mode color. | Yes | — |
| `/LEDColorSolar` | `R,G,B` | Solar mode color. | Yes | — |
| `/LEDColorCustom` | `R,G,B` | Custom LED color. | Yes | — |

#### Home Assistant discovery

SmartEVSE also publishes retained MQTT discovery messages with QoS 0 under `homeassistant/<component>/<topic prefix>-<entity>/config`. For discovery with a custom prefix, use one or two topic levels made up of letters `A`–`Z` or `a`–`z`, digits, hyphens and underscores. The firmware inserts the prefix directly into the discovery topic. The JSON payload describes the entity, its topics and availability. Some published device topics have no discovery entity.

See the [Home Assistant MQTT integration documentation](https://www.home-assistant.io/integrations/mqtt/#discovery-topic) for discovery topic rules. The optional [APP SERVR](#app-servr) connection uses its own `SmartEVSE-<serial number>` prefix on `mqtt.smartevse.nl`.

## MQTT examples

The following shell function uses the broker settings from [Testing your MQTT connection](#testing-your-mqtt-connection). It sends non-retained commands with QoS 1:

```bash
publish() {
  mosquitto_pub -h "$BROKER" -p "$PORT" -u "$MQTT_USER" -P "$MQTT_PASSWORD" \
    -q 1 -t "$PREFIX/Set/$1" -m "$2"
}
```

The examples below are independent. Execute only the commands appropriate for your installation.

To monitor selected state topics, for example the charging state and measured EV current on L1:

```bash
mosquitto_sub -v -h "$BROKER" -p "$PORT" -u "$MQTT_USER" -P "$MQTT_PASSWORD" \
  -t "$PREFIX/State" -t "$PREFIX/EVCurrentL1"
```

A value of `160` on `EVCurrentL1` means 16.0 A; the topic is only published when an EV meter is configured.

### Controlling the charger

```bash
# Select Smart mode
publish Mode Smart

# Override current to 15 A (Normal or Smart mode)
publish CurrentOverride 150

# Clear the override
publish CurrentOverride 0

# Set the combined mains current limit to 60 A
publish CurrentMaxSumMains 60

# Pause charging
publish Mode Pause
```

### Feeding external meter readings

For each external meter, select `API` as the corresponding meter type in SmartEVSE before sending measurements. A payload must contain the expected number of colon-separated integers, using `0` for an unused phase when it is known to carry no current.

Send fresh readings periodically, even if they have not changed. Do not send stale or fabricated readings when the external meter is unavailable. Use an interval of 1–5 seconds for responsive load balancing and send mains readings at least every 10 seconds. The inbound measurements have their own timeouts.

| Input | Current range per phase | Firmware timeout |
| --- | --- | --- |
| Mains meter | -199.9 to +199.9 A | 11 s |
| EV meter | 0 to 99.9 A | 64 s |
| Circuit meter | -199.9 to +199.9 A | 20 s |

The timeout is refreshed when a valid set of phase currents is received. These limits are firmware input-validation limits, not recommended electrical operating limits. Always configure the actual installation limits separately.

#### Mains meter

Send the total net current at the grid connection for each phase. Positive values indicate import and negative values indicate export.

```bash
# L1 = 12.0 A import, L2 = 3.0 A export, L3 = 8.0 A import
publish MainsMeter '120:-30:80'

# Optionally include 3,900 W of power and 125,000 Wh of cumulative import
publish MainsMeter '120:-30:80:3900:125000'

# Supply currents and cumulative energy, leaving power unchanged
publish MainsMeter '120:-30:80:-1:125000'
```

Optionally, add the voltage of L1 in dV as a sixth field (`2324` means 232.4 V):

```bash
# As above, with L1 at 232.4 V
publish MainsMeter '120:-30:80:3900:125000:2324'
```

The capacity modes (Flanders and Interval) use this voltage instead of 230 V to convert their power limit into MaxSumMains, when it is recent (less than 60 seconds old) and plausible (180–270 V); otherwise they use 230 V as before. With a HomeWizard P1 meter (Mains Meter = HomeWizrd) the voltage is read automatically (`active_voltage_l1_v`). `/settings` shows the last measured value as `mains_voltage` and the voltage in use as `capacity_voltage`.

Use three, five or six fields. In the five-field form, use `-1` for unavailable power or energy; these fields will not be updated. Negative power values are not accepted as measurements by this MQTT input. The supplied energy is cumulative imported energy, not net energy; the API does not accept a separate export energy counter.

For the `/power_day` history, supply both power and cumulative imported energy in the five-field form. The history is updated when the energy field is valid and the device clock is synchronized.

#### EV meter

Send the measured current of the EV on each phase, its total charging power and cumulative imported meter energy. All five fields are required.

```bash
# 16 A on each phase, 11,040 W, cumulative import of 25,000 Wh
publish EVMeter '160:160:160:11040:25000'

# Single-phase charging; power and energy are unavailable
publish EVMeter '160:0:0:-1:-1'
```

Use `-1` for unknown power or energy. A `-1` current is not a valid current reading: if any phase current is invalid, the three currents and their timeout are not updated, although valid power and energy fields may still be processed. The energy counter is the meter's cumulative import, not the energy of the current charging session; SmartEVSE derives session energy itself.

#### Circuit meter

Send the measured current for the circuit being limited, including the loads that share its current capacity. Configure the appropriate CIRCUIT current limit in SmartEVSE.

```bash
# L1 = 18.0 A, L2 = 12.0 A, L3 = 9.5 A
publish CircuitMeter '180:120:95'
```

The CircuitMeter MQTT interface accepts three phase currents only; it does not accept power or energy fields. Use actual circuit measurements, not merely the EV charging current when other loads share the circuit.

The [test directory](../SmartEVSE-3/test) contains scripts for feeding mains, EV and circuit meter data. They use the default `SmartEVSE/<serial number>` prefix. Adjust their topics if your device uses a different prefix.

### Sending home battery current

```bash
# Total battery current: charging at 10 A
publish HomeBatteryCurrent 100

# Total battery current: discharging at 5 A
publish HomeBatteryCurrent -50
```

Send the total battery current in dA, not a colon-separated list of phase currents. The compensation is only used in Solar mode. Send fresh values at least every 10 seconds (preferably more often); the current implementation clears the value when it is more than 60 seconds old when processing battery current. See [Home Battery Integration](#home-battery-integration) for the compensation strategy.

### LED colors and other controls

```bash
publish ColorOff '255,0,0'
publish ColorNormal '0,0,255'
publish ColorSmart '0,255,0'
publish ColorSolar '255,255,0'
publish ColorCustom '128,0,255'
publish CustomButton On
publish CustomButton Off

# Set the cable lock setting, if supported by the hardware
publish CableLock 1

# Select automatic contactor control (only when not charging)
publish EnableC2 Auto

# Release an existing Control Pilot PWM override
publish CPPWMOverride -1
```

### RFID

With the RFID reader enabled, publish the UID of an authorized card as a hexadecimal string, without spaces or separators:

```bash
# 6-byte UID (12 hexadecimal characters)
publish RFID '112233445566'

# 7-byte UID (14 hexadecimal characters)
publish RFID '11223344556677'
```

The UID goes through the same checks as a physical card swipe, including the local whitelist or OCPP authorization where configured. In charging authorization modes, sending the same authorized UID again can stop the session, depending on the reader mode. Use your own authorized card UID in place of the examples.

> [!IMPORTANT]
> Access to the MQTT command topics allows control of charging and submission of measurements and RFID data. Restrict publish permissions to trusted clients, use authentication and enable TLS where appropriate. Protect sensitive published data such as RFID UIDs and pairing PINs. Do not expose an unauthenticated broker to the internet.

# Multiple SmartEVSE controllers on one mains supply (Power Share)
Up to eight SmartEVSE modules can share one mains supply.
  - Hardware connections
    - Connect the A, B and GND connections from the Master to the Node(s).
    - So A connects to A, B goes to B etc.
    - If you are using Smart/Solar mode, you should connect the A, B , +12V and GND wires from the sensorbox to the same screw terminals of the SmartEVSE! Make sure that the +12V wire from the sensorbox is connected to only -one– SmartEVSE.

  - Software configuration
    - Set one SmartEVSE PWR SHARE setting to MASTER, and the others to NODE 1-7. Make sure there is only one Master, and the Node numbers are unique.
    - On the Master configure the following:
      - MODE	  Set this to Smart if a Sensorbox (or configured kWh meter) is used to measure the current draw on the mains supply.
      It will then dynamically vary the charge current for all connected EV’s.  If you are using a dedicated mains supply for the EV’s you can leave this set to Normal.
      - MAINS Set to the maximum current of the MAINS connection (per phase).
      If the sensorbox or other MainsMeter device measures a higher current than this value on one of the phases, it will immediately reduce the current to the EVSE’s
      - CIRCUIT Set this to the maximum current of the EVSE circuit (per phase).
      This will be split between the connected and charging EV’s.
      - MAX 		 Set the maximum charging current for the EV connected to -this- SmartEVSE (per phase).
      - MIN		 Set to the lowest allowable charging current for all connected EV’s.
    - On the Nodes configure the following:
      - MAX 		 Set the maximum charging current for the EV connected to -this- SmartEVSE (per phase).

# Home Battery Integration
In a normal EVSE setup, a sensorbox is used to read the P1 information to deduce if there is sufficient solar energy available. This however can give unwanted results when also using a home battery as this will result in one battery charging the other one.

Send the battery current using MQTT [`/Set/HomeBatteryCurrent`](#sending-home-battery-current) or REST [`POST /currents`](REST_API.md#post-currents).
* A positive current means the battery is charging
* A negative current means the battery is discharging

The battery current must be expressed in deci-Ampères. So 100 means charging with 10.0A, -5 means discharging with 0.5A.
The EVSE will use the battery current to neutralize the impact of a home battery on the P1 information.

**Send fresh battery current readings at least every 10 seconds. The firmware clears the battery current when it is more than 60 seconds old during battery current processing.**

**Home battery compensation applies in Solar mode.**

### Example
* Home battery is charging at 2300W -> 10A
* P1 has an export value of 230W -> -1A
* EVSE will neutralize the battery and P1 will be "exporting" -11A

The sender has several options when sending the home battery current:
* Send the current AS-IS -> EVSE current will be maximized
* Only send when battery is discharging -> AS-IS operation but EVSE will not discharge the home battery
* Reserve an amount of current for the home battery (e.g. 10A) -> Prioritize the home battery up to a specific limit

# Integration with Home Assistant
There are three options to integrate your SmartEVSE with Home Assistant:

## By MQTT (preferred)

If you already use MQTT in your Home Assistant setup, this is the easiest and fastest way to integrate your SmartEVSE into HA. As soon as you have MQTT configured correctly in the SmartEVSE, the device will automatically be discovered by Home Assistant!

> [!TIP]
> Just add the MQTT details in the SmartEVSE and you're good! There is no further integration needed to set up, you will find the SmartEVSE listed on the [MQTT integration page](https://my.home-assistant.io/redirect/integration/?domain=mqtt). Not even a HA restart needed!

## Through the HA-integration - DEPRECATED

If you cannot (or do not want to) use MQTT to integrate your SmartEVSE with Home Assistant, please have a look at [the SmartEVSE `custom_component` for Home Assistant](https://github.com/dingo35/ha-SmartEVSEv3). This `custom_component` uses the REST API to share data from the SmartEVSE to Home Assistant, and enables you to set SmartEVSE settings from Home Assistant. You will need SmartEVSE firmware version 1.5.2 or higher to use this integration.

> [!WARNING]
>  Because of how this `custom_component` and the REST API works, data updates will arrive considerably slower in HA when compared to the MQTT integration. When possible, consider using MQTT.

## By manually configuring your configuration.yaml

It's a lot of work, but you can have everything exactly your way. See examples in the integrations directory of our GitHub repository.
