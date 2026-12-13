# ESP32-CAM to Google Drive Uploader

This folder contains the ESP32-CAM code used for capturing an image and uploading it to Google Drive.

## Purpose

The purpose of this code in our project is to enable cloud-based image recognition by capturing images using the ESP32-CAM and uploading them to Google Drive for further processing.

## Credit

The code is adapted from publicly available sources, primarily based on:

- [gsampallo/esp32cam-gdrive](https://github.com/gsampallo/esp32cam-gdrive)
- [Electronic Clinic tutorials](https://www.electroniclinic.com/)

All essential license notices and attributions are preserved in the code comments.

## Files Included

- 📂 `main.ino`: Core logic to initialize the camera, connect to Wi-Fi, capture an image, convert it to Base64, and upload it via HTTP.
- 📂 `Base64.cpp`: Implements Base64 encoding functionality needed to upload binary image data over HTTP.
- 📂 `Base64.h`: Header file for the Base64 encoding class used in the main logic.

## License

Please refer to the license information embedded in the individual files (e.g., `main.ino`, `Base64.cpp`) for usage rights and distribution terms.
