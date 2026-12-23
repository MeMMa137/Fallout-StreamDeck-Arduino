#include "Arduino_H7_Video.h"
#include "Arduino_GigaDisplayTouch.h"
#include "lvgl.h"
#include "ui.h"
#include <JPEGDEC.h>
#include <string.h>

Arduino_H7_Video Display(800, 480, GigaDisplayShield);
Arduino_GigaDisplayTouch TouchDetector;

const int MIC_VOLUME_POT = A0;
const int SPEAKER_VOLUME_POT = A1;

const int SCREEN_SWITCH_PIN = 53;
const int BACKLIGHT_PIN = 74;

const int LED_BUTTON_PIN = 49;
const int WEBCAM_BUTTON_PIN = 47;

const int LED_PIN_1 = 13;
const int LED_PIN_2 = 12;

bool screenOn = true;

bool lastSwitchReading = HIGH;
unsigned long switchChangeTime = 0;

bool ledsOn = true;

bool webcamActive = false;

#define WEBCAM_WIDTH 320
#define WEBCAM_HEIGHT 240
#define MAX_JPEG_SIZE 60000

uint8_t jpegBuffer[MAX_JPEG_SIZE];

uint32_t jpegLength = 0;
uint32_t jpegIndex = 0;

uint16_t webcamPixels[WEBCAM_WIDTH * WEBCAM_HEIGHT];

JPEGDEC jpegDecoder;
lv_img_dsc_t webcamImage;

const uint8_t FRAME_MAGIC[4] = {
  0xFA, 0xCE, 0xFE, 0xED
};

enum RxMode {
  RX_TEXT,
  RX_MAGIC_1,
  RX_MAGIC_2,
  RX_MAGIC_3,
  RX_LENGTH,
  RX_FRAME
};

RxMode rxMode = RX_TEXT;

uint8_t lengthBytes[4];
uint8_t lengthIndex = 0;

String serialBuffer = "";

struct Button {
  int pin;
  const char* command;
  bool lastReading;
  bool stableState;
  unsigned long lastChange;
};

Button buttons[] = {
  {51, "OBS_TOGGLE_RECORD", HIGH, HIGH, 0},
  {49, "LED_TOGGLE", HIGH, HIGH, 0},
  {47, "WEBCAM_TOGGLE", HIGH, HIGH, 0},
  {8, "SPEAKER_MUTE_TOGGLE", HIGH, HIGH, 0},
  {9, "SCREENSHOT", HIGH, HIGH, 0},
  {10, "MIC_TOGGLE", HIGH, HIGH, 0},
  {11, "MEDIA_PLAY_PAUSE", HIGH, HIGH, 0}
};

const int BUTTON_COUNT =
  sizeof(buttons) / sizeof(buttons[0]);

int lastSpeakerVolumeSent = -1;
int lastMicVolumeSent = -1;

unsigned long lastPotUpdate = 0;

int jpegDrawCallback(JPEGDRAW *pDraw) {

  int drawWidth = pDraw->iWidth;

  if (pDraw->x < 0 || pDraw->y < 0) return 1;

  if (pDraw->x >= WEBCAM_WIDTH ||
      pDraw->y >= WEBCAM_HEIGHT) return 1;

  if (drawWidth > WEBCAM_WIDTH - pDraw->x) {
    drawWidth = WEBCAM_WIDTH - pDraw->x;
  }

  for (int row = 0; row < pDraw->iHeight; row++) {

    int destinationY = pDraw->y + row;

    if (destinationY >= WEBCAM_HEIGHT) break;

    uint16_t *destination =
      &webcamPixels[
        destinationY * WEBCAM_WIDTH + pDraw->x
      ];

    uint16_t *source =
      pDraw->pPixels + row * pDraw->iWidth;

    memcpy(
      destination,
      source,
      drawWidth * sizeof(uint16_t)
    );
  }

  return 1;
}

void displayJpegFrame() {

  if (!jpegDecoder.openRAM(
    jpegBuffer,
    jpegLength,
    jpegDrawCallback
  )) {
    return;
  }

  jpegDecoder.setPixelType(RGB565_LITTLE_ENDIAN);

  if (jpegDecoder.getWidth() != WEBCAM_WIDTH ||
      jpegDecoder.getHeight() != WEBCAM_HEIGHT) {

    jpegDecoder.close();
    return;
  }

  bool decoded = jpegDecoder.decode(0, 0, 0);

  jpegDecoder.close();

  if (decoded && webcamActive && screenOn) {

    lv_img_cache_invalidate_src(&webcamImage);
    lv_obj_invalidate(ui_WEBCAMimg);
  }
}

void toggleWebcam() {

  webcamActive = !webcamActive;

  if (webcamActive) {

    lv_obj_clear_flag(ui_WEBCAMimg, LV_OBJ_FLAG_HIDDEN);

    Serial.println("WEBCAM_ON");

  } else {

    lv_obj_add_flag(ui_WEBCAMimg, LV_OBJ_FLAG_HIDDEN);

    Serial.println("WEBCAM_OFF");
  }
}

static void screenButtonEvent(lv_event_t *event) {

  if (lv_event_get_code(event) != LV_EVENT_CLICKED) {
    return;
  }

  const char *command =
    (const char *)lv_event_get_user_data(event);

  if (command != nullptr) {
    Serial.println(command);
  }
}

void checkScreenSwitch() {

  bool reading = digitalRead(SCREEN_SWITCH_PIN);

  if (reading != lastSwitchReading) {

    lastSwitchReading = reading;
    switchChangeTime = millis();
  }

  if (millis() - switchChangeTime >= 50) {

    bool requestedScreenState = (reading == LOW);

    if (requestedScreenState != screenOn) {

      screenOn = requestedScreenState;

      digitalWrite(
        BACKLIGHT_PIN,
        screenOn ? HIGH : LOW
      );

      Serial.println(
        screenOn ? "SCREEN ON" : "SCREEN OFF"
      );

      if (screenOn) {
        lv_obj_invalidate(lv_scr_act());
      }
    }
  }
}

void checkButtons() {

  for (int i = 0; i < BUTTON_COUNT; i++) {

    Button &button = buttons[i];

    bool reading = digitalRead(button.pin);

    if (reading != button.lastReading) {

      button.lastChange = millis();
      button.lastReading = reading;
    }

    if (millis() - button.lastChange > 40) {

      if (reading != button.stableState) {

        button.stableState = reading;

        if (button.stableState == LOW) {

          if (button.pin == WEBCAM_BUTTON_PIN) {

            toggleWebcam();

          } else if (button.pin == LED_BUTTON_PIN) {

            ledsOn = !ledsOn;

            digitalWrite(LED_PIN_1, ledsOn ? HIGH : LOW);
            digitalWrite(LED_PIN_2, ledsOn ? HIGH : LOW);

          } else {

            Serial.println(button.command);
          }
        }
      }
    }
  }
}

void checkPotentiometers() {

  if (millis() - lastPotUpdate < 50) return;

  lastPotUpdate = millis();

  int micRawValue = analogRead(MIC_VOLUME_POT);

  int micVolume;

  if (micRawValue <= 20) {
    micVolume = 0;
  } else {
    micVolume = map(micRawValue, 20, 1023, 0, 100);
  }

  micVolume = constrain(micVolume, 0, 100);

  if (lastMicVolumeSent == -1 ||
      abs(micVolume - lastMicVolumeSent) >= 2) {

    Serial.print("MIC_VOLUME:");
    Serial.println(micVolume);

    lastMicVolumeSent = micVolume;
  }

  int speakerRawValue = analogRead(SPEAKER_VOLUME_POT);

  int speakerVolume;

  if (speakerRawValue <= 20) {
    speakerVolume = 0;
  } else {
    speakerVolume = map(speakerRawValue, 20, 1023, 0, 100);
  }

  speakerVolume = constrain(speakerVolume, 0, 100);

  if (lastSpeakerVolumeSent == -1 ||
      abs(speakerVolume - lastSpeakerVolumeSent) >= 2) {

    Serial.print("SPEAKER_VOLUME:");
    Serial.println(speakerVolume);

    lastSpeakerVolumeSent = speakerVolume;
  }
}

void updateMonitor(String data) {

  if (!screenOn) return;

  int cpuUsage, ramUsage;
  int micMuted, speakerMuted;

  char timeText[6];

  int parsed = sscanf(
    data.c_str(),
    "%d,%d,%5[^,],%d,%d",
    &cpuUsage,
    &ramUsage,
    timeText,
    &micMuted,
    &speakerMuted
  );

  if (parsed != 5) return;

  cpuUsage = constrain(cpuUsage, 0, 100);
  ramUsage = constrain(ramUsage, 0, 100);

  lv_bar_set_value(ui_CPUbar, cpuUsage, LV_ANIM_OFF);
  lv_bar_set_value(ui_RAMbar, ramUsage, LV_ANIM_OFF);

  char cpuText[16];

  snprintf(cpuText, sizeof(cpuText), "%d%%", cpuUsage);

  lv_label_set_text(ui_CPUlabel, cpuText);
  lv_label_set_text(ui_CPUlabel2, cpuText);

  lv_label_set_text(ui_TIMElabel, timeText);
  lv_label_set_text(ui_TIMElabel2, timeText);

  if (micMuted) {

    lv_obj_clear_flag(ui_MIClabel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(ui_MIClabel2, LV_OBJ_FLAG_HIDDEN);

  } else {

    lv_obj_add_flag(ui_MIClabel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui_MIClabel2, LV_OBJ_FLAG_HIDDEN);
  }

  if (speakerMuted) {

    lv_obj_clear_flag(ui_SPKlabel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(ui_SPKlabel2, LV_OBJ_FLAG_HIDDEN);

  } else {

    lv_obj_add_flag(ui_SPKlabel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui_SPKlabel2, LV_OBJ_FLAG_HIDDEN);
  }
}

void processTextLine() {

  serialBuffer.trim();

  if (serialBuffer.length() > 0) {
    updateMonitor(serialBuffer);
  }

  serialBuffer = "";
}

void checkSerial() {

  while (Serial.available()) {

    uint8_t receivedByte = Serial.read();

    switch (rxMode) {

      case RX_TEXT:

        if (receivedByte == FRAME_MAGIC[0]) {

          rxMode = RX_MAGIC_1;

        } else if (receivedByte == '\n') {

          processTextLine();

        } else if (receivedByte != '\r') {

          if (serialBuffer.length() < 100) {
            serialBuffer += (char)receivedByte;
          } else {
            serialBuffer = "";
          }
        }

        break;

      case RX_MAGIC_1:

        if (receivedByte == FRAME_MAGIC[1]) {
          rxMode = RX_MAGIC_2;
        } else {
          rxMode = RX_TEXT;
        }

        break;

      case RX_MAGIC_2:

        if (receivedByte == FRAME_MAGIC[2]) {
          rxMode = RX_MAGIC_3;
        } else {
          rxMode = RX_TEXT;
        }

        break;

      case RX_MAGIC_3:

        if (receivedByte == FRAME_MAGIC[3]) {

          rxMode = RX_LENGTH;
          lengthIndex = 0;
          jpegLength = 0;

        } else {

          rxMode = RX_TEXT;
        }

        break;

      case RX_LENGTH:

        lengthBytes[lengthIndex++] = receivedByte;

        if (lengthIndex >= 4) {

          jpegLength =
            (uint32_t)lengthBytes[0] |
            ((uint32_t)lengthBytes[1] << 8) |
            ((uint32_t)lengthBytes[2] << 16) |
            ((uint32_t)lengthBytes[3] << 24);

          if (jpegLength > 0 &&
              jpegLength <= MAX_JPEG_SIZE) {

            jpegIndex = 0;
            rxMode = RX_FRAME;

          } else {

            rxMode = RX_TEXT;
          }
        }

        break;

      case RX_FRAME:

        jpegBuffer[jpegIndex++] = receivedByte;

        if (jpegIndex >= jpegLength) {

          if (webcamActive && screenOn) {
            displayJpegFrame();
          }

          rxMode = RX_TEXT;

          jpegIndex = 0;
          jpegLength = 0;
        }

        break;
    }
  }
}

void setup() {

  Serial.begin(921600);

  pinMode(SCREEN_SWITCH_PIN, INPUT_PULLUP);

  lastSwitchReading = digitalRead(SCREEN_SWITCH_PIN);
  switchChangeTime = millis();

  pinMode(LED_PIN_1, OUTPUT);
  pinMode(LED_PIN_2, OUTPUT);

  digitalWrite(LED_PIN_1, HIGH);
  digitalWrite(LED_PIN_2, HIGH);

  for (int i = 0; i < BUTTON_COUNT; i++) {

    pinMode(buttons[i].pin, INPUT_PULLUP);

    buttons[i].lastReading = digitalRead(buttons[i].pin);
    buttons[i].stableState = buttons[i].lastReading;
    buttons[i].lastChange = millis();
  }

  analogReadResolution(10);

  Display.begin();
  TouchDetector.begin();

  ui_init();

  lv_obj_add_event_cb(
    ui_DISCORDbtn,
    screenButtonEvent,
    LV_EVENT_CLICKED,
    (void *)"OPEN_DISCORD"
  );

  lv_obj_add_event_cb(
    ui_OBSbtn,
    screenButtonEvent,
    LV_EVENT_CLICKED,
    (void *)"OPEN_OBS"
  );

  lv_obj_add_event_cb(
    ui_STEAMbtn,
    screenButtonEvent,
    LV_EVENT_CLICKED,
    (void *)"OPEN_STEAM"
  );

  lv_obj_add_event_cb(
    ui_GOOGLEbtn,
    screenButtonEvent,
    LV_EVENT_CLICKED,
    (void *)"OPEN_GOOGLE"
  );

  lv_obj_add_event_cb(
    ui_SETTINGSbtn,
    screenButtonEvent,
    LV_EVENT_CLICKED,
    (void *)"OPEN_SETTINGS"
  );

  lv_obj_add_event_cb(
    ui_FOCUSbtn,
    screenButtonEvent,
    LV_EVENT_CLICKED,
    (void *)"FOCUS_SHOW"
  );

  webcamImage.header.always_zero = 0;
  webcamImage.header.w = WEBCAM_WIDTH;
  webcamImage.header.h = WEBCAM_HEIGHT;
  webcamImage.header.cf = LV_IMG_CF_TRUE_COLOR;

  webcamImage.data_size = sizeof(webcamPixels);
  webcamImage.data = (const uint8_t*)webcamPixels;

  lv_img_set_src(ui_WEBCAMimg, &webcamImage);

  lv_obj_add_flag(ui_WEBCAMimg, LV_OBJ_FLAG_HIDDEN);

  lv_obj_add_flag(ui_MIClabel, LV_OBJ_FLAG_HIDDEN);
  lv_obj_add_flag(ui_MIClabel2, LV_OBJ_FLAG_HIDDEN);

  lv_obj_add_flag(ui_SPKlabel, LV_OBJ_FLAG_HIDDEN);
  lv_obj_add_flag(ui_SPKlabel2, LV_OBJ_FLAG_HIDDEN);

  pinMode(BACKLIGHT_PIN, OUTPUT);

  screenOn = (digitalRead(SCREEN_SWITCH_PIN) == LOW);

  digitalWrite(
    BACKLIGHT_PIN,
    screenOn ? HIGH : LOW
  );
}

void loop() {

  checkScreenSwitch();

  checkButtons();

  checkPotentiometers();

  checkSerial();

  if (screenOn) {
    lv_timer_handler();
  }

  delay(2);
}