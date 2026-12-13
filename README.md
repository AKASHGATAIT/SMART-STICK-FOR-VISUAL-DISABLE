# Overview
We have built an Assitive Smart Stick which can be used by visually impaired people to navigate independently. Our stick contains Microcontroller Esp-32 Devkit V1, 2 HCSR04 ultrasonic sensors namely top and bottom sensor,SG90 Micro servo motor, Esp 32 CAM module, Speaker with LM386 audio amplifier module.When we provide power to the Esp 32 microcontroller the servo motor and ultrasonic sensors start working.The top ultrasonic sensor which has been mounted on top of the servo motor starts scanning for objects from 0 degree to 180 degree of the user.Simultaneously the bottom ultrasonic sensor begins to search for depths which crosses a particular threshold value.Different auditary alerts are provided to user when diffrent conditions regarding obstacles are met. The Esp 32 cam when turned on starts to connect with the wifi of the user using the user's ssid and password.It clicks a pictures every few seconds notifying the user about the content of the picture.

---
### Code editor used: Arduino IDE

---
### Table of Contents 
- Key Functional Areas
  - 1. Obstacle / Depth Detection & Speed Calculation
  - 2. Object Recognition
- Code Files & Their Roles.



# Key Functional Areas in our project
## 1. Obstacle / Depth Detection and speed calculation
Obstacle detection and speed calculation of the approaching object has been achieved by using the top ultrasonic sensor and detecting any kind of depth like potholes ,staircases etc using the bottom sensor. 
#### FreeRTOS-Based Dual Tasking:
- **Top Sensor Task (Core 0):** Sweeps a servo from 0° to 180°, detects fast-approaching obstacles, and plays a tone based on direction.
- **Bottom Sensor Task (Core 1):** Monitors downward-facing distance for drop-offs and plays a different tone when threshold is breached.

### 📂 `SmartBlindStick.ino` - ESP32 microcontroller code
This section explains each part of the Arduino code used to implement the Smart Blind Stick. The project uses FreeRTOS to run two tasks concurrently on separate cores: one for obstacle detection and another for depth detection. Let’s go step-by-step through the code.

#### Code Walkthrough

##### 1. **Library Imports and Pin Definitions**

```cpp
#include <Arduino.h>
#include <ESP32Servo.h>

```
- `Arduino.h`: Provides core Arduino functions.
- `ESP32Servo.h`: Required to control the SG90 servo with the ESP32, which has more complex PWM channels than Arduino Uno.

```cpp
const int trigPinTop = 25;
const int echoPinTop = 32;
const int servoPin = 33;
const int speakerPin = 26;

const int trigPinBottom = 27;
const int echoPinBottom = 14;
```
- These constants define which GPIO pins are connected to the top and bottom ultrasonic sensors, servo motor, and speaker.

```cpp
const float speedOfSound = 0.0343;
const long timeout = 23300;
const int stepAngle = 30;
const int delayTime = 500;
const float speedThreshold = 20;
const float bottomThreshold = 50;

```
Defines constants used throughout the program:
- `speedOfSound`: in cm/μs.
- `timeout`: max duration to wait for echo.
- `stepAngle`: degrees to move the servo at each step.
- `delayTime`: time between two measurements to compute speed.
- `speedThreshold`: if an object approaches faster than this, trigger an alert.
- `bottomThreshold`: depth value for drop detection alert.

```cpp
Servo myServo;
TaskHandle_t topSensorTaskHandle = NULL;
TaskHandle_t bottomSensorTaskHandle = NULL;

```
- `Servo myServo`: creates a servo object.
- Two `TaskHandle_t` handles are defined for managing FreeRTOS tasks.

##### **2. Setup Function**

```cpp
void setup() {
  Serial.begin(115200);
  ...
  myServo.attach(servoPin, 500, 2500);
  ...
  xTaskCreatePinnedToCore(topSensorTask, ...);
  xTaskCreatePinnedToCore(bottomSensorTask, ...);
}

```
- Initializes Serial Monitor for debugging.
- Attaches the servo motor to servoPin with calibrated pulse width for SG90.
- Sets up pin modes for input/output.
- Creates two FreeRTOS tasks pinned to Core 0 and Core 1.

##### **3. Main Loop**

```cpp
void loop() {
  // FreeRTOS handles tasks; nothing to do here
}

```
- The `loop()` is empty since all logic runs in parallel tasks.

##### **4. Top Sensor Task**

```cpp
void topSensorTask(void *parameter) {
  for (int angle = 0; angle <= 180; angle += stepAngle) {
    ...
    float distance1 = measureDistance(...);
    vTaskDelay(...);
    float distance2 = measureDistance(...);
    ...
    if (speed > speedThreshold) {
      playTone(...);
    }
  }
}

```
- This task rotates the servo from 0° to 180° in steps.
- At each angle:

Takes two distance readings (`distance1` and `distance2`) 500 ms apart.
Computes the speed of the approaching object using the formula:

**Speed = (distance1 − distance2) / delayTime (s)**

If speed exceeds `speedThreshold`, plays a tone via speaker.
- This helps the user recognize fast-approaching objects from specific directions.

##### **5. Bottom Sensor Task**

```cpp
void bottomSensorTask(void *parameter) {
  float distanceBottom = measureDistance(...);
  if (distanceBottom > bottomThreshold) {
    playTone(4000, 800);
  }
}

```
- Continuously monitors ground distance.
- If depth exceeds `bottomThreshold` (e.g., due to a staircase or pothole), plays a warning tone of 4000 Hz for 800 ms.

##### **6. Distance Measurement Function**

```cpp
float measureDistance(int trigPin, int echoPin) {
  ...
  long duration = pulseIn(echoPin, HIGH, timeout);
  float distance = (duration * speedOfSound) / 2;
  return distance;
}

```
- Triggers a 10 µs pulse on the `trigPin`.
- Measures echo time using `pulseIn`.
- Converts time to distance using: **Distance (cm) = (2 × duration × speedOfSound)**
- Returns -1 if no echo is received in time (indicating no object or out of range).

##### **7. Frequency Mapping Function**

```cpp
int getFrequencyForAngle(int angle) {
  switch (angle) {
    case 0:
    case 30: return 600;
    case 60: return 8000;
    case 90: return 1000;
    case 120: return 1200;
    case 150:
    case 180: return 1400;
    default: return 0;
  }
}

```
- Maps servo angles to specific tone frequencies.
- Allows the user to determine from which direction the object is approaching.

##### **8. Tone Generation Function 🎵**

```cpp
void playTone(int frequency, int duration) {
  int period = 1000000 / frequency;
  int halfPeriod = period / 2;
  long endTime = millis() + duration;
  ...
}

```
- Uses `digitalWrite()` to simulate a square wave at a given frequency.
- Plays a tone for the duration specified.
- Works with passive buzzers or amplified speaker circuits.

## 2. Object Recognition

The Object Recognition component enables the ESP32-CAM to capture an image, encode it in Base64 format, and send it to a web server or cloud service (e.g., Google Apps Script linked to Google Drive) over HTTP. This image is later processed using a Gemini-based Python script for intelligent analysis.

This full workflow involves five key files:
- 📂 `main.ino` - handles image capture, Wi-Fi connection, and HTTP POST requests.
- 📂 `Base64.cpp` - provides logic for Base64 encoding of image bytes.
- 📂 `Base64.h` - header file that declares the functions used for encoding/decoding.
- 📂 `espcam_drive.gs` – deployed as a web app, receives the image via HTTP POST, decodes it, and stores it in a date-wise folder on         Google Drive.
- 📂 `gemini_image_describer.ipynb` – a Python script that retrieves the uploaded image from Google Drive, sends it to Gemini (Google’s generative AI model), and provides textual analysis or object recognition results.

### 1. 📂 `main.ino` - Main Application Logic
This is the core file that initializes the ESP32-CAM, connects to Wi-Fi, captures an image, converts it to Base64, and sends it to a web service.

#### Code Walkthrough

##### Wi-Fi Configuration

```cpp
const char* ssid = "Your_SSID";
const char* password = "Your_PASSWORD";

```
- These lines define your Wi-Fi credentials, which the ESP32-CAM uses to connect to the internet.

##### Script Endpoint

```cpp
String URL = "https://script.google.com/macros/s/AKfycbxxxxxx/exec";

```
- This is the public URL of your Google Apps Script which will handle the image upload (e.g., to Google Drive).

##### Camera Setup

```cpp
camera_config_t config;
config.ledc_channel = LEDC_CHANNEL_0;
config.ledc_timer = LEDC_TIMER_0;
// [other camera pin assignments]
esp_err_t err = esp_camera_init(&config);

```
- The camera is initialized with hardware-specific configurations like data pins, pixel format, and frame size. `esp_camera_init()` must succeed for the camera to work properly.

##### Connecting to Wi-Fi

```cpp
WiFi.begin(ssid, password);
while (WiFi.status() != WL_CONNECTED) {
  delay(500);
  Serial.print(".");
}

```
- The ESP32 attempts to connect to Wi-Fi. It blocks execution until the connection is successful.

#####  Capturing the Image

```cpp
camera_fb_t * fb = esp_camera_fb_get();

```
- This function grabs the current frame from the camera and stores it in a `camera_fb_t` pointer. This structure contains both image data and metadata.

#####  Base64 Encoding

```cpp
char *input = (char *)fb->buf;
int inputLen = fb->len;
char output[base64_enc_len(inputLen)];
base64_encode(output, input, inputLen);

```
- Converts the raw image bytes to a Base64-encoded string using `base64_encode()`.
- `base64_enc_len()` is used to allocate exact memory size needed for the output.

#####  HTTP POST Upload

```cpp
WiFiClientSecure client;
HTTPClient https;

https.begin(client, URL);
https.addHeader("Content-Type", "application/x-www-form-urlencoded");
String data = "image=" + String(output);
int statusCode = https.POST(data);

```
- Establishes a secure connection using `WiFiClientSecure`.
- Sends a POST request with the encoded image as form data (`image=<base64 string>`).

##### Clean-up

```cpp
esp_camera_fb_return(fb);
https.end();

```
- Releases memory associated with the captured image.
- Ends the HTTP session.

### 2. 📂 `Base64.cpp` - Base64 Encoding Logic
This file contains the actual implementation for Base64 encoding and decoding.

#### Code Walkthrough

##### Alphabet Table

```cpp
const char b64_alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

```
- Lookup table used to convert 6-bit binary chunks to their corresponding Base64 characters.

##### Encoding Function

```cpp
int base64_encode(char *output, char *input, int inputLen) {
    int i = 0, j = 0;
    while (inputLen--) {
        a3[i++] = *input++;
        if (i == 3) {
            a3_to_a4(a4, a3);
            for (i = 0; i < 4; i++) {
                *output++ = b64_alphabet[a4[i]];
            }
            i = 0;
        }
    }
    // padding logic for remaining bytes
}

```
- Converts binary to Base64.
- Uses `a3` as a buffer for 3 bytes and converts to 4 Base64 characters (`a4`).
- Adds padding (`=`) if input isn’t divisible by 3.

##### Conversion Helper

```cpp
void a3_to_a4(unsigned char * a4, unsigned char * a3) {
    a4[0] = (a3[0] & 0xfc) >> 2;
    a4[1] = ((a3[0] & 0x03) << 4) + ((a3[1] & 0xf0) >> 4);
    a4[2] = ((a3[1] & 0x0f) << 2) + ((a3[2] & 0xc0) >> 6);
    a4[3] = a3[2] & 0x3f;
}

```
- Splits 24 bits into four 6-bit chunks for encoding.

##### Length Calculator

```cpp
int base64_enc_len(int inputLen) {
    return (inputLen + 2) / 3 * 4;
}

```
- Determines required output length for a given input, useful for buffer allocation.

### 3. 📂 `Base64.h` - Header File for Base64 Utilities
- This file contains the actual implementation for Base64 encoding and decoding.

#### Code Walkthrough

##### Key Declarations

```cpp
extern const char b64_alphabet[];
int base64_encode(char *output, char *input, int inputLen);
int base64_decode(char *output, char *input, int inputLen);
int base64_enc_len(int inputLen);
int base64_dec_len(char *input, int inputLen);

```

- `extern const char b64_alphabet[]` — Declares the alphabet table.
- Function declarations — Each function includes documentation for purpose, parameters, return value and requirements.
- This modular approach keeps code organized and reusable.

**Note: This code has been outsourced, and the credits have already been specified in the Readme.md file inside the CAM Codes folder.**

### 4. `📂 Google Apps Script`– Cloud Upload Handler
This script receives Base64-encoded image data from the ESP32-CAM via an HTTP POST request and stores the decoded image in a structured folder on Google Drive.
#### Code Walkthrough
##### Function: doPost(e)
##### Receiving and Parsing Image Data

```javascript
const data = Utilities.base64Decode(e.postData.contents)
```

- Decodes the raw image data sent from the ESP32-CAM in Base64 format.

```javascript
const name = Utilities.formatDate(new Date(), 'GMT+5:30', 'yyyyMMdd-HHmmss') + '.jpg'
const subFolderName = Utilities.formatDate(new Date(), 'GMT+5:30', 'yyyyMMdd')
```

- Generates:
A unique image filename based on timestamp (e.g., 20250722-203456.jpg).
A subfolder name (e.g., 20250722) to organize files by day.
GMT+5:30 reflects the India Standard Time timezone (customize for your region).


```javascript
const folderName = e.parameters.folder || 'ESP32-CAM'
```

- Uses an optional query parameter folder to determine the main folder name. Defaults to "ESP32-CAM" if none is provided.

##### 📂 Google Drive Folder Structure

```javascript const folders = DriveApp.getFoldersByName(folderName)
if (folders.hasNext()) {
  folder = folders.next()
} else {
  folder = DriveApp.createFolder(folderName)
}
```
- Checks if the main folder (ESP32-CAM) exists.
If yes, uses it.
If not, creates it.

```javascript const subFolders = folder.getFoldersByName(subFolderName)
if (subFolders.hasNext()) {
  subFolder = subFolders.next()
} else {
  subFolder = folder.createFolder(subFolderName)
}
```
- Within the main folder, it searches for a subfolder named after the current date.
- If the subfolder exists, it’s used.
  Otherwise, it creates the subfolder.

##### 📸 Saving the Image

```javascript const blob = Utilities.newBlob(data, 'image/jpg', name)
const file = subFolder.createFile(blob)
Converts the decoded binary data into a blob of type image/jpg.
```

- Saves the blob as a .jpg file inside the appropriate subfolder.

##### Responding to the ESP32-CAM

```javascript
return ContentService.createTextOutput('Done') 
```

- Sends a simple text response (Done) to confirm successful upload.
- This can be read by the ESP32 to verify the operation.

### 5. 📂` gemini_image_describer.ipynb` – AI-Based Image Description
This Google Colab notebook is the fifth major code file in our project. It connects to Google Drive, retrieves the latest image uploaded by the ESP32-CAM (via the Apps Script), and sends it to Gemini (Google’s Generative AI model) for generating a short, meaningful description.

This enables AI-powered object recognition, allowing the smart stick to provide users with textual descriptions of captured scenes.
#### Workflow 
- Mount Google Drive – Access images uploaded by the ESP32-CAM.
- Find Latest Image – Selects the most recently uploaded image in a target folder.
- Upload to Gemini – Uses google.generativeai to securely upload the image.
- Describe Image – Uses Gemini’s gemini-1.5-flash model to generate a short description.
- Automate the Pipeline – Wraps everything into a single automated function for one-click execution

#### Code Walkthrough
##### Mounting Google Drive
``` python
from google.colab import drive
drive.mount('/content/drive')
```
- Connects Google Colab to Drive to fetch ESP32-CAM uploads.
##### Finding the Most Recent Image
``` python
def get_last_uploaded_image(directory="your_image_directory_path"):
    all_files = []
    for root, dirs, files in os.walk(directory):
        for file in files:
            if file.endswith(('.jpg', '.jpeg', '.png')):
                all_files.append(os.path.join(root, file))
    if not all_files:
        return None
    all_files.sort(key=lambda f: os.path.getmtime(f), reverse=True)
    return all_files[0]
```
- Scans a given folder (and subfolders) for image files.
- Returns the most recently modified image file.
##### Uploading Image to Gemini
``` python
import google.generativeai as genai
genai.configure(api_key=os.environ["GEMINI_API_KEY"])

def upload_to_gemini(path, mime_type=None):
    file = genai.upload_file(path, mime_type=mime_type)
    print(f"Uploaded file '{file.display_name}' as: {file.uri}")
    return file
```
- Configures Gemini API with your API key.
- Uploads the selected image securely.
##### Generating a Description
``` python
def describe_image(image_path):
    file = upload_to_gemini(image_path, mime_type="image/jpeg")
    model = genai.GenerativeModel(
        model_name="models/gemini-1.5-flash",
        generation_config={
            "temperature": 1,
            "top_p": 0.95,
            "top_k": 40,
            "max_output_tokens": 8192,
            "response_mime_type": "text/plain",
        },
        system_instruction="Give a short answer describing the content of the image.",
    )
    chat_session = model.start_chat(
        history=[{"role": "user", "parts": [file, "What is in the image?"]}]
    )
    response = chat_session.send_message("Please describe the image content.")
    return response.text
```
- Uses Gemini 1.5 Flash to generate a short, concise description.
- Provides system instructions for a consistent response format.
##### Automated Execution
``` python
def automate_image_description():
    last_image = get_last_uploaded_image(directory="your_image_directory_path")
    if last_image:
        print(f"Found the most recent image: {last_image}")
        description = describe_image(last_image)
        print("Description of the image: ", description)
    else:
        print("No image found in the specified directory.")

automate_image_description()
```
- Executes the entire workflow: find → upload → describe
##### Integration
- This notebook completes the end-to-end pipeline:
- ESP32-CAM captures and uploads images.
- Google Apps Script organizes them in Drive.
- Gemini AI generates human-readable descriptions for each image.

This allows the assistive stick to provide meaningful contextual feedback to visually impaired users.

