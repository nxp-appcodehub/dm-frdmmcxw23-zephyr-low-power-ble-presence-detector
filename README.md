# NXP Application Code Hub
[<img src="https://mcuxpresso.nxp.com/static/icon/nxp-logo-color.svg" width="100"/>](https://www.nxp.com)

## FRDM-MCXW23 Zephyr low power BLE presence detector
This demo presents a low-power presence detection application on the FRDM-MCXW23 platform using a SparkFun Qwiic TMF8820 dToF (Direct Time-of-Flight) sensor and Zephyr RTOS. The application advertises over BLE and waits for a central device to connect before starting measurements.

Once a BLE connection is established, the application begins continuously polling the TMF882X sensor for distance measurements. When the measured distance changes by more than 100 mm from the last reported value, the result is transmitted to the NXP IoT Toolbox Wireless UART terminal. Zephyr's power management (`CONFIG_PM`) is enabled by default to reduce idle current consumption.

#### Boards: FRDM-MCXW23
#### Categories: Sensor, Wireless Connectivity
#### Peripherals: I2C, Bluetooth
#### Toolchains: VS Code

## Table of Contents
1. [Software](#step1)
2. [Hardware](#step2)
3. [Setup](#step3)
4. [Results](#step4)
5. [FAQs](#step5)
6. [Support](#step6)
7. [Release Notes](#step7)

## 1. Software<a name="step1"></a>
- [VSCode (1.130.0)](https://code.visualstudio.com/)
- [MCUXpresso for VSCode extension (26.9.44)](https://marketplace.visualstudio.com/items?itemName=NXPSemiconductors.mcuxpresso)
- [Zephyr repository (4.4.1 or newer)](https://github.com/zephyrproject-rtos)
- [Zephyr SDK version 1.0.1 or newer](https://docs.zephyrproject.org/latest/develop/toolchains/zephyr_sdk.html#toolchain-zephyr-sdk)
- NXP IoT Toolbox app version 5.1.12
- [SparkFun_Qwiic_TMF882X_Arduino_Library](https://github.com/sparkfun/SparkFun_Qwiic_TMF882X_Arduino_Library) 

## 2. Hardware<a name="step2"></a>
- [FRDM-MCXW23](https://www.nxp.com/design/design-center/development-boards-and-designs/FRDM-MCXW23)
  [<p align="center"><img src="images/FRDM-MCXW23-TOP.png" width="450"/></p>](images/FRDM-MCXW23-TOP.png)
- [Qwiic Shield for Arduino](https://www.sparkfun.com/sparkfun-qwiic-shield-for-arduino.html)
  [<p align="center"><img src="images/qwiic shield.png" width="400"/></p>](images/qwiic%20shield.png)
- [SparkFun Qwiic dToF Imager (TMF8820)](https://www.sparkfun.com/sparkfun-qwiic-dtof-imager-tmf8820.html)
  [<p align="center"><img src="images/TMF8820.png" width="300"/></p>](images/TMF8820.png)

## 3. Setup<a name="step3"></a>
### 3.1 Prepare before importing code
1. [Install VSCode.](https://www.nxp.com/design/design-center/training/TIP-GETTING-STARTED-WITH-MCUXPRESSO-FOR-VS-CODE)
2. [Install MCUXpresso for VSCode extension.](https://www.nxp.com/design/design-center/training/TIP-GETTING-STARTED-WITH-MCUXPRESSO-FOR-VS-CODE)
3. Follow the official Zephyr install guides:
   - [Zephyr Getting Started Guide](https://docs.zephyrproject.org/latest/develop/getting_started/index.html)
   - [Getting started NXP Zephyr](https://www.nxp.com/document/guide/getting-started-with-zephyr:GS-ZEPHYR?section=set-it-up)

### 3.2 Import example from Application Code Hub
1. Open MCUXpresso for VSCode extension.
2. In the *Quick Start Panel*, select *Application Code Hub*.
3. In the *Search* text field, type the name of the desired example.
4. Select the example and enter a name for the application as well as the directory where it will be saved.
5. Click *Import Project* and wait a few seconds.
6. Expand the project's *Build Configurations* tab and click on *Edit*. 
7. Ensure FRDM-MCXW23 is selected as Board.
[<p align="center"><img src="images/build conf.png" width="700"/></p>](images/build%20conf.png) 
8. Save the new Build Configuration.
9. Right-click the project folder and select *Clean*.

### 3.3 Add sensor SDK files
1. Download [SparkFun_Qwiic_TMF882X_Arduino_Library](https://github.com/sparkfun/SparkFun_Qwiic_TMF882X_Arduino_Library) from GitHub.

2. Copy the following files into the project directory `src/TMF882x/`:
   ```
   src/tmf882x_clock_correction.c
   src/tmf882x_interface.c
   src/tmf882x_interface.h
   src/tmf882x_mode.c
   src/tmf882x_mode_app.c
   src/tmf882x_mode_bl.c
   src/tof_bin_image.c
   src/tof_bin_image.h
   src/tof_factory_cal.h
   src/intel_hex_interpreter.c
   src/mcu_tmf882x_config.h
   ```

3. Copy the following files into the project directory `src/TMF882x/inc/`:
   ```
   inc/intel_hex_interpreter.h
   inc/tmf8x2x_application_registers.h
   inc/tmf8x2x_config_page_common.h
   inc/tmf8x2x_config_page_factory.h
   inc/tmf8x2x_config_page_SPAD.h
   inc/tmf8x2x_electrical_calibration.h
   inc/tmf8x2x_histogram_registers.h
   inc/tmf8x2x_result_registers.h
   inc/tmf8x2x_statistic_registers.h
   inc/tmf882x.h
   inc/tmf882x_clock_correction.h
   inc/tmf882x_host_interface.h
   inc/tmf882x_mode.h
   inc/tmf882x_mode_app.h
   inc/tmf882x_mode_app_ioctl.h
   inc/tmf882x_mode_app_protocol.h
   inc/tmf882x_mode_bl.h
   ```

### 3.4 Modify files
**tmf882x_interface.h**

Add the following include:
``` c
#include <zephyr/toolchain.h>
```
Delete the following macro definitions:
```c
#define QUOTE(x)                    #x
#define STRINGIFY(x)                QUOTE(x)
```

**tmf882x.h**

On line 45, change:
```c
#define TMF882X_MAX_MEAS_RESULTS 36
```
to:
```c
#define TMF882X_MAX_MEAS_RESULTS 1
```
This ensures only one target is reported per distance measurement.

**tmf882x_host_interface.h**

On line 38, change:
```c
#include "sfe_shim.h"
```
to:
```c
#include "../sfe_zephyr_shim.h"
```

**tmf882x_clock_correction.h**

On line 32, change:
```c
#include "inc/tmf882x_host_interface.h"
```
to:
```c
#include "tmf882x_host_interface.h"
```

4. Right-click the project folder and select *Pristine Build / Rebuild Project*.

### 3.5 Set up the Qwiic to Arduino adapter
The Qwiic Shield for Arduino uses the A4/A5 pins for I2C by default, but the FRDM-MCXW23 routes I2C to different Arduino header pins. The following rework redirects the shield's I2C lines to the correct pins.

1. Solder the headers to the Qwiic Shield board.
2. Cut or bend pins A5 and A4 on the shield to disconnect the default I2C routing.
3. Solder a wire from pad A5 to the SCL pin.
4. Solder a wire from pad A4 to the SDA pin.

[<p align="center"><img src="images/qwiic_shield_modified.jpg" width="350"/></p>](images/qwiic_shield_modified.jpg)

5. Connect the Qwiic Shield to the FRDM-MCXW23 Arduino headers.
6. Connect the TMF8820 to one of the Qwiic ports on the shield.

[<p align="center"><img src="images/top.jpg" width="700"/></p>](images/top.jpg)
[<p align="center"><img src="images/side.jpg" width="700"/></p>](images/side.jpg)

> **Note:** A plastic tie was used to secure the sensor in place.

**TMF8820 Calibration**

As noted in the datasheet (section 7.3 Calibration): "The calibration test shall be done in a housing with minimal ambient light and no target within 40 cm in field of view of the TMF8820/21." The TMF8820 generates a calibration data set that is stored in the FRDM-MCXW23's Non-Volatile Storage (NVS), so calibration does not need to be repeated on every power-up. If no calibration data is found in NVS, calibration is performed automatically at startup.

The application is configured for the sensor's maximum sampling rate of 33 ms, with 500,000 integration iterations, using SPAD map 1:

[<p align="center"><img src="images/SPAD map.png" width="250"/></p>](images/SPAD%20map.png)

## 4. Results<a name="step4"></a>
If no calibration data is found in NVS, factory calibration is performed and saved. Otherwise, the previously saved calibration is loaded.

[<p align="center"><img src="images/calibration loaded.png" width="700"/></p>](images/calibration%20loaded.png)

The Wireless UART profile in the NXP IoT Toolbox app displays measurements whenever the reported distance changes by more than 100 mm from the previous reading.

[<p align="center"><img src="images/WU.jpg" width="400"/></p>](images/WU.jpg)

> Sending `stop` through the Wireless UART terminal stops measurements. Send `start` to resume.

## 4.1. Current Measurement
### 4.1.1 Setup
To measure power consumption you will need a Joulescope and a 3.3 V power supply:

1. Move jumper JP4 to the 2-3 position to select VBAT as the supply rail.
2. Add a jumper on JP1 pins 1-2.
3. Cut solder bridges SH200 and SH201.
4. Connect the power supply positive terminal to JP4.
5. Connect the power supply GND to the Joulescope GND (the FRDM-MCXW23, Joulescope, and power supply must share a common GND).
6. Connect Joulescope IN- to OUT- and to the shared GND.
7. Connect Joulescope OUT+ to JP2 pin 1.
8. Connect Joulescope IN+ to JP2 pin 2.

[<p align="center"><img src="images/current measurement setup.jpg" width="400"/></p>](images/current%20measurement%20setup.jpg)

9. Connect the Qwiic to Arduino shield with the sensor.

### 4.1.2 Low-power measurements
**Without Zephyr's power management:**
Advertising:
[<p align="center"><img src="images/advertising no pm.png" width="900"/></p>](images/advertising%20no%20pm.png)
The average sleep current while advertising is 1.472 mA.

Connected:
[<p align="center"><img src="images/connected no pm.png" width="900"/></p>](images/connected%20no%20pm.png)
When connected, the idle current between measurement periods remains approximately the same at 1.473 mA.

**With Zephyr power management (`CONFIG_PM=y`):**

[<p align="center"><img src="images/advertising pm.png" width="900"/></p>](images/advertising%20pm.png)
With `CONFIG_PM=y`, the average sleep current while advertising drops to approximately 60 uA, a significant reduction compared to the unmanaged case.

[<p align="center"><img src="images/connected pm.png" width="900"/></p>](images/connected%20pm.png)
When connected, the idle current is slightly higher than in the advertising state due to the shorter 40 ms BLE connection interval keeping the radio active. Nonetheless, it remains well below the `CONFIG_PM=n` baseline.

## 5. FAQs<a name="step5"></a>
**Error: could not find CMAKE_PROJECT_NAME in Cache**
1. Expand the project's *Build Configurations* tab and click on *Edit*. 
2. Ensure FRDM-MCXW23 is selected as Board.
[<p align="center"><img src="images/build conf.png" width="700"/></p>](images/build%20conf.png) 
3. Save the new Build Configuration.
4. Right-click the project folder and select *Clean*.
5. Right-click the project folder and select *Pristine Build / Rebuild Project*.
   
## 6. Support<a name="step6"></a>
[NXP Community Forum](https://community.nxp.com/)

#### Project Metadata

<!----- Boards ----->
[![Board badge](https://img.shields.io/badge/Board-FRDM&ndash;MCXW23-blue)]()

<!----- Categories ----->
[![Category badge](https://img.shields.io/badge/Category-SENSOR-yellowgreen)](https://mcuxpresso.nxp.com/appcodehub?category=sensor)
[![Category badge](https://img.shields.io/badge/Category-WIRELESS%20CONNECTIVITY-yellowgreen)](https://mcuxpresso.nxp.com/appcodehub?category=wireless_connectivity)

<!----- Peripherals ----->
[![Peripheral badge](https://img.shields.io/badge/Peripheral-I2C-yellow)](https://mcuxpresso.nxp.com/appcodehub?peripheral=i2c)
[![Peripheral badge](https://img.shields.io/badge/Peripheral-BLUETOOTH-yellow)](https://mcuxpresso.nxp.com/appcodehub?peripheral=bluetooth)

<!----- Toolchains ----->
[![Toolchain badge](https://img.shields.io/badge/Toolchain-VS%20CODE-orange)](https://mcuxpresso.nxp.com/appcodehub?toolchain=vscode)

Questions regarding the content/correctness of this example can be entered as Issues within this GitHub repository.

>**Note**: For more general technical questions regarding NXP Microcontrollers and the difference in expected functionality, enter your questions on the [NXP Community Forum](https://community.nxp.com/)

[![Follow us on Youtube](https://img.shields.io/badge/Youtube-Follow%20us%20on%20Youtube-red.svg)](https://www.youtube.com/NXP_Semiconductors)
[![Follow us on LinkedIn](https://img.shields.io/badge/LinkedIn-Follow%20us%20on%20LinkedIn-blue.svg)](https://www.linkedin.com/company/nxp-semiconductors)
[![Follow us on Facebook](https://img.shields.io/badge/Facebook-Follow%20us%20on%20Facebook-blue.svg)](https://www.facebook.com/nxpsemi/)
[![Follow us on Twitter](https://img.shields.io/badge/X-Follow%20us%20on%20X-black.svg)](https://x.com/NXP)

## 7. Release Notes<a name="step7"></a>
| Version | Description / Update                           | Date                        |
|:-------:|------------------------------------------------|----------------------------:|
| 1.0     | Initial release on Application Code Hub        | December 14<sup>th</sup> 2026 |
