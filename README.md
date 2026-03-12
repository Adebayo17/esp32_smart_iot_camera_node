# Smart IoT Surveillance Node (ESP32-S3 & Edge AI)

![System Diagram](assets/diagram.png) 

## 📝 Project Overview
This project implements a **Distributed Edge Computing** architecture for a smart surveillance system. It consists of an **ESP32-S3** microcontroller acting as the "Sensor Edge" (capturing and streaming video) and a **Python-based PC client** acting as the "Compute Edge" (performing real-time AI face detection). 

The firmware is built on top of **FreeRTOS** to ensure real-time multitasking, separating hardware heartbeat monitoring from the heavy network/camera tasks.

## ✨ Key Features
* **Real-Time Operating System (FreeRTOS):** Multitasking architecture utilizing independent tasks for system monitoring and HTTP serving.
* **Hardware-Accelerated Camera Stream:** Uses the ESP32-S3's external PSRAM and DMA Double Buffering to stream MJPEG video smoothly over Wi-Fi without crashing the MCU.
* **Embedded Web Server:** Hosts a lightweight HTTP server serving both raw JPEG snapshots and a continuous MJPEG live stream.
* **AI Computer Vision (OpenCV):** A decoupled Python node that consumes the HTTP stream and processes it using a Haar Cascade classifier for real-time face detection.

## 🛠️ Hardware & Software Stack
* **Microcontroller:** Freenove ESP32-S3 CAM (Dual-Core 240MHz, 8MB PSRAM)
* **Firmware Environment:** VSCode + PlatformIO (C++ / Arduino Framework)
* **AI Environment:** Anaconda (Python 3.10) + OpenCV (`cv2`)

## 📂 Project Structure
```text
📦 ESP32_SMART_IOT
 ┣ 📂 include
 ┃ ┗ 📜 camera_pins.h     # Freenove ESP32-S3 CAM Pinout
 ┣ 📂 src
 ┃ ┗ 📜 main.cpp          # FreeRTOS firmware, Web Server, and Camera init
 ┣ 📂 python_ai_node
 ┃ ┗ 📜 main.py           # OpenCV face detection script
 ┣ 📜 platformio.ini      # Build configuration (PSRAM flags, Memory mapping)
 ┗ 📜 README.md
```

## How to RUn
1. **ESP32 Firmware**
    - Open the project in **PlatformIO**
    - In `src/main.cpp`, update your Wi-Fi credentials: 
        ```cpp
        #define WIFI_SSID     "YOUR_WIFI_SSID"
        #define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
        ```
    - Connect the ESP32-S3 via the **USB OTG** port
    - Build and Upload the firmware
    - Open the Serial Monitor at `115200` baud to find the assigned IP address (e.g., `192.168.1.40`)

2. **Python AI Node**
    - Ensure the ESP32 is powered on and streaming
    - Open an Anaconda prompt and install OpenCV if you haven't already:
        ```bash
        pip install opencv-python
        ```
    - In `python_ai_node/main.py`, update the `STREAM_URL` with your ESP32's IP address:
        ```python
        STREAM_URL = "[http://192.168.1.40/stream](http://192.168.1.40/stream)"
        ```
    - Run th script: 
         ```bash
        python main.py
        ```
    - Press `q` in the video window to cleanly stop the stream.

## Demo 

![Demo of Face Detection](assets/ai_face_detection.png) 