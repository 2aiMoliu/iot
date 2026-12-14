#include "Arduino.h"
#include "esp_camera.h"

// ---- Camera pin map: CAMERA_MODEL_ESP32S3_EYE ------------------------------
#define PWDN_GPIO_NUM -1  // not wired on this board
#define RESET_GPIO_NUM -1 // not wired on this board
#define XCLK_GPIO_NUM 15
#define SIOD_GPIO_NUM 4 // SCCB / I2C SDA
#define SIOC_GPIO_NUM 5 // SCCB / I2C SCL

#define Y9_GPIO_NUM 16 // D7
#define Y8_GPIO_NUM 17 // D6
#define Y7_GPIO_NUM 18 // D5
#define Y6_GPIO_NUM 12 // D4
#define Y5_GPIO_NUM 10 // D3
#define Y4_GPIO_NUM 8  // D2
#define Y3_GPIO_NUM 9  // D1
#define Y2_GPIO_NUM 11 // D0

#define VSYNC_GPIO_NUM 6
#define HREF_GPIO_NUM 7
#define PCLK_GPIO_NUM 13
// --------------------------------------------------------------------------

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\nESP32-S3 + OV3660 camera test");
  Serial.printf("Chip rev %d | Flash %u bytes | PSRAM %u bytes\n",
                ESP.getChipRevision(), ESP.getFlashChipSize(),
                ESP.getPsramSize());

  bool hasPSRAM = psramFound();
  Serial.print("PSRAM detected: ");
  Serial.println(hasPSRAM ? "YES" : "NO");
  if (!hasPSRAM) {
    Serial.println("No PSRAM -> using internal RAM with a small frame size.");
    Serial.println("(To use PSRAM: Tools -> PSRAM -> 'OPI PSRAM' or 'Enabled "
                   "(OpI)', then re-upload.)");
  }

  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;

  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;

  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;

  config.xclk_freq_hz =
      10000000; // 10 MHz (slower = more stable on S3 camera boards)
  config.pixel_format = PIXFORMAT_JPEG;
  config.jpeg_quality = 12;                  // 0 (best) .. 63 (worst)
  config.grab_mode = CAMERA_GRAB_WHEN_EMPTY; // avoid FB-OVF with fb_count = 1
  config.fb_count = 1;

  if (hasPSRAM) {
    config.frame_size = FRAMESIZE_VGA; // 640x480 in PSRAM
    config.fb_location = CAMERA_FB_IN_PSRAM;
    Serial.println("Mode: VGA framebuffer in PSRAM");
  } else {
    config.frame_size = FRAMESIZE_QQVGA; // 160x120 - fits in internal RAM
    config.fb_location = CAMERA_FB_IN_DRAM;
    Serial.println("Mode: QQVGA framebuffer in internal RAM");
  }

  Serial.println("Calling esp_camera_init()...");
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init FAILED: 0x%x\n", err);
    Serial.println("Check PSRAM setting and camera FPC seating.");
    return;
  }
  Serial.println("Camera initialized. Capturing every 1 second...");
}

void loop() {
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("ERR capture failed");
    delay(1000);
    return;
  }

  // Binary frame format: "JPEG:<length>\n" followed by exactly <length> raw
  // bytes. The PC script reads the header, then grabs that many bytes as one
  // .jpg file.
  Serial.printf("JPEG:%u\n", fb->len);
  Serial.write(fb->buf, fb->len);
  Serial.flush();

  esp_camera_fb_return(fb); // always return the buffer
  delay(1000);
}
