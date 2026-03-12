/**
 * @file main.cpp
 * @brief Smart IoT Surveillance Camera Node 
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <esp_camera.h>
#include "camera_pins.h"

#define STATUS_LED_PIN 2  

// --- MJPEG Stream Constants ---
#define PART_BOUNDARY "123456789000000000000987654321"
static const char* _STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char* _STREAM_BOUNDARY = "\r\n--" PART_BOUNDARY "\r\n";
static const char* _STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

// --- Wi-Fi Credentials ---
#define WIFI_SSID       "Your_WiFi_SSID"
#define WIFI_PASSWORD   "Your_WiFi_Password"


// Instantiate the Web Server on standard HTTP port 80
WebServer server(80);


// --- Task Handles ---
// These allow us to control the tasks later (e.g., suspend, resume, delete)
TaskHandle_t TaskBlink_Handle;
TaskHandle_t TaskWeb_Handle;


/**
 * @brief Initializes the Camera Hardware
 * @retval true if successful, false otherwise
 */
bool InitCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0       = Y2_GPIO_NUM;
  config.pin_d1       = Y3_GPIO_NUM;
  config.pin_d2       = Y4_GPIO_NUM;
  config.pin_d3       = Y5_GPIO_NUM;
  config.pin_d4       = Y6_GPIO_NUM;
  config.pin_d5       = Y7_GPIO_NUM;
  config.pin_d6       = Y8_GPIO_NUM;
  config.pin_d7       = Y9_GPIO_NUM;
  config.pin_xclk     = XCLK_GPIO_NUM;
  config.pin_pclk     = PCLK_GPIO_NUM;
  config.pin_vsync    = VSYNC_GPIO_NUM;
  config.pin_href     = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;             // 20 MHz

  // We'll use JPEG format for simplicity (save RAM and transmit easily)
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size   = FRAMESIZE_VGA;        // 640x480 resolution
  config.jpeg_quality = 15;                   // Quality from 0-63 (lower is better)
  config.fb_count     = 2;                    // Number of frame buffers
  
  esp_err_t err = esp_camera_init(&config);
  return (err == ESP_OK);
}


/**
 * @brief HTTP GET Handler for the root path "/".
 * Serves a simple HTML page to the client.
 */
void handleRoot() {
  String html = "<html><body>";
  html += "<h1>ESP32-S3 Smart IoT Node</h1>";
  html += "<p>System is online. PSRAM active.</p>";
  html += "<p><a href='/cam.jpg'>1. View Snapshot (JPEG)</a></p>";
  html += "<p><a href='/stream'>2. View Live Stream (MJPEG)</a></p>"; // <-- NOUVEAU
  html += "</body></html>";
  server.send(200, "text/html", html);
}


/**
 * @brief HTTP GET Handler for "/cam.jpg".
 * Wakes up the camera, captures a frame, and serves it as a JPEG image.
 */
void handleCamera() {
  Serial.println("[SERVER] Client requested an image...");

  // 1. Capture the image into PSRAM
  camera_fb_t * fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("[CAMERA][ERROR] Capture Failed.");
    server.send(500, "text/plain", "Camera capture failed");
    return;
  }

  // 2. Send the HTTP headers indicating we are sending an image
  server.setContentLength(fb->len);
  server.send(200, "image/jpeg", "");

  // 3. Send the actual binary image data
  WiFiClient client = server.client();
  client.write(fb->buf, fb->len);

  // 4. Free the memry buffer back to the system
  esp_camera_fb_return(fb);
  
  Serial.printf("[SERVER] Image sent successfully! Size: %u bytes\r\n", fb->len);
}


/**
 * @brief HTTP GET Handler for "/stream".
 * Initiates an infinite MJPEG stream to the connected client.
 */
void handleStream() {
    WiFiClient client = server.client();
    
    // 1. Send the initial multipart HTTP header
    client.write("HTTP/1.1 200 OK\r\n");
    client.print("Content-Type: ");
    client.print(_STREAM_CONTENT_TYPE);
    client.print("\r\n\r\n");

    camera_fb_t * fb = NULL;
    char part_buf[64];
    
    Serial.println("[SERVER] Video stream started.");

    // 2. Infinite loop: Send frames as long as the client is connected
    while (client.connected()) {
        fb = esp_camera_fb_get();
        if (!fb) {
            Serial.println("[CAMERA] Frame capture failed");
            continue; // Skip this frame
        }

        // 3. Send the boundary marker
        client.print(_STREAM_BOUNDARY);
        
        // 4. Send the frame length header
        size_t hlen = snprintf(part_buf, 64, _STREAM_PART, fb->len);
        client.write(part_buf, hlen);
        
        // 5. Send the actual JPEG binary data
        client.write(fb->buf, fb->len);
        
        // 6. Return the buffer to the camera driver
        esp_camera_fb_return(fb);
        
        // Give some breathing room to the RTOS watchdog (limits framerate slightly)
        vTaskDelay(pdMS_TO_TICKS(30)); 
    }
    
    // 3. Clean up when client closes the browser tab
    client.stop();
    Serial.println("[SERVER] Video stream stopped. Client disconnected.");
}


/**
 * @brief Task 1: Hardware Heartbeat
 * This task does only one thing: blink a LED to prove the OS hasn't crashed.
 */
void TaskBlink(void* pvParameters) {
  pinMode(STATUS_LED_PIN, OUTPUT); // Set the LED pin as output
  for (;;)
  {
    // Serial.println("[BLINK] Toggling LED...");
    digitalWrite(STATUS_LED_PIN, !digitalRead(STATUS_LED_PIN)); // Toggle the LED state
    vTaskDelay(pdMS_TO_TICKS(500)); // Wait for 500 ms
  }
}

/**
 * @brief Task 2: Manages Wi-Fi connection and Web Server client requests.
 */
void TaskWeb(void* pvParameters) {
  // 1. Connect to Wi-Fi
  Serial.printf("[WIFI] Connecting to %s...\r\n", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    vTaskDelay(pdMS_TO_TICKS(500));
    Serial.print(".");
  }
  Serial.println("[WIFI] Connected to Wi-Fi!");
  Serial.print("[WIFI] IP Address: ");
  Serial.println(WiFi.localIP());

  // 2. Configure HTTP Server Routes
  server.on("/", handleRoot);
  server.on("/cam.jpg", handleCamera);
  server.on("/stream", handleStream);

  // 3. Start the HTTP Server
  server.begin();
  Serial.println("[SERVER] HTTP Server Started.");

  // 4. Infinite Loop: Listen for incoming clients
  for (;;) {
    server.handleClient();          // Handle incoming client requests
    vTaskDelay(pdMS_TO_TICKS(10));  // Critical in FreeRTOS: Give idle time back to the scheduler to allow other tasks to run
  }
}

void setup() {
  Serial.begin(115200);
  delay(10000);

  Serial.println("=================================");
  Serial.println("  ESP32-S3 Smart IoT Node        ");
  Serial.println("=================================");

  // Verify  PSRAM is successfully initialized
  if (psramInit()) {
    Serial.printf("[SYSTEM] PSRAM OK: %d bytes\r\n", ESP.getPsramSize());
  } else {
    Serial.println("[SYSTEM][ERROR] PSRAM initialization failed!");
  }

  // Initialize the Camera
  if (InitCamera()) {
    Serial.println("[SYSTEM] Camera initialized successfully!");
  } else {
    Serial.println("[SYSTEM][ERROR] Camera initialization failed!");
  }

  // --- Create Tasks ---
  xTaskCreate(TaskBlink,  "Blink_Task", 2048, NULL, 1, &TaskBlink_Handle);
  xTaskCreate(TaskWeb,    "Web_Task",   8192, NULL, 2, &TaskWeb_Handle);
}

void loop() {
  // In a pure FreeRTOS application, the loop() function is typically left empty, 
  // as all the work is done in tasks.
  vTaskDelete(NULL); // Delete the loop task to free up resources, since it's not needed.
}
