# Fallout-StreamDeck-Arduino

<img align="right" width="380" src="ReadmeFile/thumbnail.jpg" alt="Fallout Stream Deck">

A custom, open-source desktop Stream Deck built using the **Arduino GIGA R1 WiFi** and **GIGA Display Shield**.

Inspired by Fallout's Pip-Boy, this project combines physical buttons, potentiometers and a touchscreen interface to control your PC, manage audio, monitor system resources and access useful shortcuts.

The project includes both the Arduino firmware and a Python application running on your PC.

**Watch the project video:** coming soon
- [Download the full 3D model here](https://www.thingiverse.com/thing:7445517)
- [Download the buttons design (remix, compatible with Cherry MX)](https://www.thingiverse.com/thing:7445382)

## Overview

<img align="right" width="380" src="ReadmeFile/gifv.gif" alt="Demo">

All components are fully customizable. The provided code already includes the following controls:

### Physical buttons controls:
- PC media play/pause
- PC audio mute
- Microphone mute
- Screenshot
- Webcam preview
- OBS recording
- LED master toggle

### Potentiometers controls (only 2/3 active)
- PC volume control
- Microphone volume control
- 1 free slot

### Touchscreen interface

**Page 1 – System Monitor**
- Current time
- CPU and RAM usage
- Focus Mode
- OBS stream preview

**Page 2 – Shortcuts**

Shortcuts to launch OBS, Steam, Google and Discord with a single tap.


## Requirements

<img align="right" width="320" src="ReadmeFile/cad.png" alt="3D model of the Stream Deck">

### Hardware and software

1. [Arduino IDE 2.3.2](https://www.arduino.cc/en/software/) (or compatible version).
2. Arduino GIGA R1 WiFi board.
3. Arduino GIGA Display Shield.
4. Python 3 installed on your PC.
5. [OBS Studio](https://obsproject.com/) (required for OBS-related features).

### Arduino board package

1. Open Arduino IDE.
2. Go to **Tools → Board → Boards Manager**.
3. Search for `Arduino Mbed OS GIGA Boards`.
4. Install the package.

The project was tested with version **4.1.5**.

The required display and touchscreen libraries are already included in the repository's local `libraries` folder:
- `Arduino_H7_Video` (V1.0.0)
- `Arduino_GigaDisplayTouch` (V1.0.1)

## Installation and Setup

### 1. Configure Arduino IDE

Set the Arduino IDE Sketchbook location to the root folder of this repository:

**File → Preferences → Sketchbook location**

This allows Arduino IDE to find the libraries included in the project.

### 2. Upload the Arduino firmware

1. Connect the GIGA R1 WiFi to your PC via USB.
2. Open the Arduino `.ino` sketch.
3. Select **Arduino GIGA R1 WiFi** as the board.
4. Select the correct COM port.
5. Upload the firmware.

Once uploaded, close Arduino IDE.

### 3. Set up Python

Open PowerShell in the project directory and run:

```powershell
cd .\PYTHON
py -m venv .venv
.\.venv\Scripts\Activate.ps1
pip install -r requirements.txt
```

### 4. Configure OBS Studio

If you want to use OBS-related features:

1. Open OBS Studio.
2. Go to **Tools → WebSocket Server Settings**.
3. Enable the WebSocket server.
4. Set your connection password in the `OBS_PASSWORD` configuration in `monitor.py`.
5. If you want to use the webcam preview, enable **Start Virtual Camera** in OBS.

### 5. Run the Python application

In the same PowerShell window, run:

```powershell
python monitor.py
```

If you opened a new window, first go to the project directory and run:

```powershell
cd .\PYTHON
.\.venv\Scripts\Activate.ps1
```

Keep `monitor.py` running in the background while using the Stream Deck.

## Additional Notes

- Upload the Arduino firmware before starting the Python application, and keep the Arduino IDE closed.
- OBS must be open for OBS-related shortcuts and features to work.
- To use Focus Mode, provide the desired `.png` image.
- Use `camera.py` to identify your camera index. The OBS Virtual Camera is recommended.

## Connect

<img align="right" width="140" src="ReadmeFile/pfp.jpeg" alt="Emma">

Want to get in touch or see more?

- [Instagram](https://www.instagram.com/_emma.borghi_/)
- [Website](https://emmaborghi.tech)
- [YouTube](https://www.youtube.com/@Ametista0_0)
- [Linkedin](https://www.linkedin.com/in/emma-borghi/)

## Useful Resources

- [Arduino GIGA R1 WiFi Documentation](https://docs.arduino.cc/hardware/giga-r1-wifi)
- [GIGA Display Shield Documentation](https://docs.arduino.cc/hardware/giga-display-shield)
- [Arduino LVGL Guide](https://docs.arduino.cc/tutorials/giga-display-shield/lvgl-guide/)
- [OBS Studio](https://obsproject.com/)

- [Arduino GIGA R1 WiFi](https://store.arduino.cc/products/giga-r1-wifi)
- [Arduino GIGA Display Shield](https://store.arduino.cc/products/giga-display-shield)
- [7 physical buttons (Amazon.eu)](https://amzn.eu/d/03wdEWz1)
- [3 potentiometers (Amazon.eu)](https://amzn.eu/d/0aVAD851)
- [LEDs (Amazon.eu)](https://amzn.eu/d/0i7b0O7D)
- additional electronic components

## License

See the [LICENSE](LICENSE) file for details.
