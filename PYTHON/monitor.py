import time
import os
import struct
import psutil
import serial
import ctypes
import pyautogui
import cv2
import obsws_python as obs
import webbrowser
import threading
import tkinter as tk

from PIL import Image, ImageTk
from datetime import datetime
from pycaw.pycaw import AudioUtilities


# ============= CONFIGURATION ZONE ======================

# Important settings:
OBS_PASSWORD = "INSERT_PASSWORD"
SCREENSHOT_DIRECTORY = r"INSERT_PATH"
FOCUS_IMAGE_PATH = r"INSERT_FILE_PASSWORD"
CAMERA_INDEX = 2
SERIAL_PORT = "COM5"

# Other settings:
BAUD_RATE = 921600
OBS_HOST = "localhost"
OBS_PORT = 4455
CAMERA_WIDTH = 320
CAMERA_HEIGHT = 240
CAMERA_FPS = 8
JPEG_QUALITY = 40
MAX_JPEG_SIZE = 60000
MONITOR_UPDATE_INTERVAL = 1.0
SERIAL_TIMEOUT = 0.05
SERIAL_WRITE_TIMEOUT = 3

# ==================================================


FRAME_MAGIC = b"\xFA\xCE\xFE\xED"

print("Connecting to Arduino...")

arduino = serial.Serial(
    SERIAL_PORT,
    BAUD_RATE,
    timeout=SERIAL_TIMEOUT,
    write_timeout=SERIAL_WRITE_TIMEOUT
)

time.sleep(2)

microphone = AudioUtilities.CreateDevice(
    AudioUtilities.GetMicrophone()
)

speakers = AudioUtilities.GetSpeakers()

mic_volume = microphone.EndpointVolume
speaker_volume = speakers.EndpointVolume

obs_client = None
camera = None
webcam_active = False
last_frame_sent = 0


def connect_obs():
    global obs_client

    try:
        obs_client = obs.ReqClient(
            host=OBS_HOST,
            port=OBS_PORT,
            password=OBS_PASSWORD,
            timeout=3
        )

        obs_client.get_version()

        print("Connected to OBS.")
        return True

    except Exception as error:
        obs_client = None
        print("OBS connection failed:", error)
        return False


connect_obs()


def open_discord():
    try:
        os.startfile("discord://")

    except Exception:
        discord_update = os.path.join(
            os.environ.get("LOCALAPPDATA", ""),
            "Discord",
            "Update.exe"
        )

        if os.path.exists(discord_update):
            os.startfile(discord_update)
        else:
            print("Discord was not found.")


def open_obs():
    possible_paths = [
        r"C:\Program Files\obs-studio\bin\64bit\obs64.exe",
        r"C:\Program Files (x86)\obs-studio\bin\64bit\obs64.exe"
    ]

    for path in possible_paths:
        if os.path.exists(path):
            os.startfile(path)
            return

    try:
        os.startfile("obs64.exe")

    except Exception:
        print("OBS was not found.")


def open_steam():
    try:
        os.startfile("steam://open/main")

    except Exception:
        print("Unable to open Steam.")


def open_google():
    webbrowser.open("https://www.google.com")


def open_settings():
    try:
        os.startfile("ms-settings:")

    except Exception:
        print("Unable to open Windows Settings.")


def show_focus_image():
    if not os.path.isfile(FOCUS_IMAGE_PATH):
        print("Focus image not found:", FOCUS_IMAGE_PATH)
        return

    def display():
        try:
            root = tk.Tk()

            root.title("FOCUS")
            root.attributes("-fullscreen", True)
            root.configure(bg="black")

            screen_width = root.winfo_screenwidth()
            screen_height = root.winfo_screenheight()

            image = Image.open(FOCUS_IMAGE_PATH)

            image.thumbnail(
                (screen_width, screen_height),
                Image.Resampling.LANCZOS
            )

            photo = ImageTk.PhotoImage(image)

            label = tk.Label(
                root,
                image=photo,
                bg="black"
            )

            label.image = photo
            label.pack(expand=True)

            root.bind(
                "<Escape>",
                lambda event: root.destroy()
            )

            root.mainloop()

        except Exception as error:
            print("Unable to display focus image:", error)

    threading.Thread(
        target=display,
        daemon=True
    ).start()


def start_webcam():
    global camera
    global webcam_active
    global last_frame_sent

    if webcam_active:
        return

    camera = cv2.VideoCapture(
        CAMERA_INDEX,
        cv2.CAP_DSHOW
    )

    if not camera.isOpened():
        print("Unable to open webcam.")
        camera.release()
        camera = None
        return

    camera.set(cv2.CAP_PROP_FRAME_WIDTH, CAMERA_WIDTH)
    camera.set(cv2.CAP_PROP_FRAME_HEIGHT, CAMERA_HEIGHT)
    camera.set(cv2.CAP_PROP_BUFFERSIZE, 1)

    webcam_active = True
    last_frame_sent = 0

    print("Webcam enabled.")


def stop_webcam():
    global camera
    global webcam_active

    webcam_active = False

    if camera is not None:
        camera.release()
        camera = None

    print("Webcam disabled.")


def send_webcam_frame(frame):
    global last_frame_sent

    current_time = time.monotonic()

    if current_time - last_frame_sent < 1.0 / CAMERA_FPS:
        return

    last_frame_sent = current_time

    frame = cv2.resize(
        frame,
        (CAMERA_WIDTH, CAMERA_HEIGHT)
    )

    success, encoded = cv2.imencode(
        ".jpg",
        frame,
        [cv2.IMWRITE_JPEG_QUALITY, JPEG_QUALITY]
    )

    if not success:
        return

    jpeg_data = encoded.tobytes()

    if len(jpeg_data) > MAX_JPEG_SIZE:
        return

    header = (
        FRAME_MAGIC +
        struct.pack("<I", len(jpeg_data))
    )

    arduino.write(header + jpeg_data)


def media_play_pause():
    virtual_key = 0xB3
    key_up = 0x0002

    user32 = ctypes.windll.user32

    user32.keybd_event(virtual_key, 0, 0, 0)
    user32.keybd_event(virtual_key, 0, key_up, 0)

    print("Media play/pause toggled.")


def set_speaker_volume(value):
    value = max(0, min(100, int(value)))

    speaker_volume.SetMasterVolumeLevelScalar(
        value / 100.0,
        None
    )


def set_microphone_volume(value):
    value = max(0, min(100, int(value)))

    mic_volume.SetMasterVolumeLevelScalar(
        value / 100.0,
        None
    )


def toggle_speaker_mute():
    speaker_volume.SetMute(
        not speaker_volume.GetMute(),
        None
    )


def toggle_microphone():
    mic_volume.SetMute(
        not mic_volume.GetMute(),
        None
    )


def toggle_obs_recording():
    global obs_client

    if obs_client is None and not connect_obs():
        return

    try:
        status = obs_client.get_record_status()

        if status.output_active:
            obs_client.stop_record()
            print("Recording stopped.")

        else:
            obs_client.start_record()
            print("Recording started.")

    except Exception as error:
        print("OBS error:", error)
        obs_client = None


def take_screenshot():
    os.makedirs(
        SCREENSHOT_DIRECTORY,
        exist_ok=True
    )

    filename = datetime.now().strftime(
        "Screenshot_%Y-%m-%d_%H-%M-%S.png"
    )

    filepath = os.path.join(
        SCREENSHOT_DIRECTORY,
        filename
    )

    pyautogui.screenshot().save(filepath)

    print("Screenshot saved:", filepath)


def handle_command(command):
    if command == "MIC_TOGGLE":
        toggle_microphone()

    elif command == "MEDIA_PLAY_PAUSE":
        media_play_pause()

    elif command == "OBS_TOGGLE_RECORD":
        toggle_obs_recording()

    elif command == "SCREENSHOT":
        take_screenshot()

    elif command == "SPEAKER_MUTE_TOGGLE":
        toggle_speaker_mute()

    elif command.startswith("SPEAKER_VOLUME:"):
        try:
            value = int(command.split(":")[1])
            set_speaker_volume(value)

        except ValueError:
            pass

    elif command.startswith("MIC_VOLUME:"):
        try:
            value = int(command.split(":")[1])
            set_microphone_volume(value)

        except ValueError:
            pass

    elif command == "WEBCAM_ON":
        start_webcam()

    elif command == "WEBCAM_OFF":
        stop_webcam()

    elif command == "OPEN_DISCORD":
        open_discord()

    elif command == "OPEN_OBS":
        open_obs()

    elif command == "OPEN_STEAM":
        open_steam()

    elif command == "OPEN_GOOGLE":
        open_google()

    elif command == "OPEN_SETTINGS":
        open_settings()

    elif command == "FOCUS_SHOW":
        show_focus_image()


psutil.cpu_percent(interval=None)

last_update = 0

print("Monitor started!")


try:
    while True:

        if arduino.in_waiting:
            command = arduino.readline().decode(
                errors="ignore"
            ).strip()

            if command:
                handle_command(command)

        if webcam_active and camera is not None:
            success, frame = camera.read()

            if success:
                send_webcam_frame(frame)

        current_time = time.time()

        if current_time - last_update >= MONITOR_UPDATE_INTERVAL:
            cpu_usage = int(
                psutil.cpu_percent(interval=None)
            )

            ram_usage = int(
                psutil.virtual_memory().percent
            )

            clock = datetime.now().strftime("%H:%M")

            microphone_muted = int(
                mic_volume.GetMute()
            )

            speaker_muted = int(
                speaker_volume.GetMute() or
                speaker_volume.GetMasterVolumeLevelScalar() <= 0.02
            )

            message = (
                f"{cpu_usage},{ram_usage},{clock},"
                f"{microphone_muted},{speaker_muted}\n"
            )

            arduino.write(message.encode())

            last_update = current_time

        time.sleep(0.005)


except KeyboardInterrupt:
    print("\nMonitor stopped.")

except Exception as error:
    print("\nError:", error)

finally:
    stop_webcam()
    arduino.close()
    print("Connection closed.")