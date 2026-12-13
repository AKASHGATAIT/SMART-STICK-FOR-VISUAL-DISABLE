#include <Arduino.h>
#include <ESP32Servo.h>

// Pin definitions for the top ultrasonic sensor and servo
const int trigPinTop = 25;    // Trigger pin of top HC-SR04
const int echoPinTop = 32;    // Echo pin of top HC-SR04
const int servoPin = 33;      // Pin connected to SG90 servo
const int speakerPin = 26;    // Pin connected to speaker

// Pin definitions for the bottom ultrasonic sensor
const int trigPinBottom = 27; // Trigger pin of bottom HC-SR04
const int echoPinBottom = 14; // Echo pin of bottom HC-SR04

// Constants
const float speedOfSound = 0.0343; // Speed of sound in cm/µs
const long timeout = 23300;        // Timeout for echo in µs (based on 400 cm)
const int stepAngle = 30;          // Angle increment for servo sweeping
const int delayTime = 500;         // Delay between distance measurements for speed (in ms)
const float speedThreshold = 20;   // Speed threshold in cm/s
const float bottomThreshold = 50;  // Threshold for bottom sensor in cm

// Servo object
Servo myServo;

// FreeRTOS Task Handles
TaskHandle_t topSensorTaskHandle = NULL;
TaskHandle_t bottomSensorTaskHandle = NULL;

void setup() {
  // Initialize Serial Monitor
  Serial.begin(115200);
  Serial.println("Initializing system...");

  // Initialize the servo
  myServo.attach(servoPin, 500, 2500);
  myServo.write(0);  // Start at 0 degrees
  Serial.println("Servo initialized at 0 degrees.");

  // Initialize ultrasonic sensor pins
  pinMode(trigPinTop, OUTPUT);
  pinMode(echoPinTop, INPUT);
  Serial.println("Top ultrasonic sensor pins initialized.");

  pinMode(trigPinBottom, OUTPUT);
  pinMode(echoPinBottom, INPUT);
  Serial.println("Bottom ultrasonic sensor pins initialized.");

  // Initialize speaker pin
  pinMode(speakerPin, OUTPUT);
  Serial.println("Speaker pin initialized.");

  // Create tasks for top and bottom sensors
  xTaskCreatePinnedToCore(topSensorTask, "Top Sensor Task", 4096, NULL, 1, &topSensorTaskHandle, 0);
  xTaskCreatePinnedToCore(bottomSensorTask, "Bottom Sensor Task", 4096, NULL, 1, &bottomSensorTaskHandle, 1);
  Serial.println("Tasks created.");
}

void loop() {
  // FreeRTOS handles tasks; nothing to do here
}

// Task for top sensor and speaker
void topSensorTask(void *parameter) {
  while (1) {
    // Sweep the servo from 0 to 180 degrees
    for (int angle = 0; angle <= 180; angle += stepAngle) {
      Serial.print("Setting servo to angle: ");
      Serial.println(angle);
      myServo.write(angle);  // Set servo to the current angle
      vTaskDelay(pdMS_TO_TICKS(100));  // Wait for the servo to reach position

      // Measure the first distance at this angle
      float distance1 = measureDistance(trigPinTop, echoPinTop);
      if (distance1 >= 0) {
        Serial.print("Angle: ");
        Serial.print(angle);
        Serial.print(" degrees, First distance: ");
        Serial.print(distance1);
        Serial.println(" cm");

        // Wait before taking the second distance reading
        vTaskDelay(pdMS_TO_TICKS(delayTime));

        // Measure the second distance
        float distance2 = measureDistance(trigPinTop, echoPinTop);
        if (distance2 >= 0) {
          Serial.print("Angle: ");
          Serial.print(angle);
          Serial.print(" degrees, Second distance: ");
          Serial.print(distance2);
          Serial.println(" cm");

          // Calculate speed
          float speed = (distance1 - distance2) / (delayTime / 1000.0);
          Serial.print("Angle: ");
          Serial.print(angle);
          Serial.print(" degrees, Speed: ");
          Serial.print(speed);
          Serial.println(" cm/s");

          // Check if speed exceeds threshold
          if (speed > speedThreshold) {
            Serial.print("Speed exceeded threshold at angle: ");
            Serial.println(angle);
            int frequency = getFrequencyForAngle(angle);
            Serial.print("Playing tone at frequency: ");
            Serial.print(frequency);
            Serial.println(" Hz");
            playTone(frequency, 500);  // Play tone for 500ms
          }
        } else {
          Serial.println("No object detected on second reading.");
        }
      } else {
        Serial.println("No object detected on first reading.");
      }

      vTaskDelay(pdMS_TO_TICKS(500));  // Small delay before next reading
    }

    // Reset servo to 0 degrees for the next scan
    Serial.println("Resetting servo to 0 degrees for the next scan.");
    myServo.write(0);
    vTaskDelay(pdMS_TO_TICKS(1000));  // Wait before starting the next scan
  }
}

// Task for bottom sensor
void bottomSensorTask(void *parameter) {
  while (1) {
    // Measure the distance from the bottom sensor
    float distanceBottom = measureDistance(trigPinBottom, echoPinBottom);

    // Check if an object was detected (valid distance)
    if (distanceBottom >= 0) {
      Serial.print("Bottom Sensor - Distance: ");
      Serial.print(distanceBottom);
      Serial.println(" cm");

      // If the distance exceeds the threshold, play a specific frequency
      if (distanceBottom > bottomThreshold) {
        Serial.println("Bottom sensor exceeded threshold! Playing tone.");
        playTone(4000, 800);  // Play tone for 500ms (frequency 4000 Hz)
      }
    } else {
      Serial.println("Bottom Sensor - No object detected or out of range.");
    }

    // Delay between readings
    vTaskDelay(pdMS_TO_TICKS(1000));  // 1 second delay between measurements
  }
}

// Function to measure distance using HC-SR04
float measureDistance(int trigPin, int echoPin) {
  // Send trigger pulse
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Read echo pulse with timeout
  long duration = pulseIn(echoPin, HIGH, timeout);
  if (duration == 0) {
    return -1;  // No object detected
  }

  // Calculate distance in cm
  float distance = (duration * speedOfSound) / 2;
  return distance;
}

// Function to determine frequency based on servo angle
int getFrequencyForAngle(int angle) {
  switch (angle) {
    case 0:
    case 30:
      return 600;
    case 60:
      return 8000;
    case 90:
      return 1000;
    case 120:
      return 1200;
    case 150:
    case 180:
      return 1400;
    default:
      return 0;  // Default frequency
  }
}

// Function to play tone using software
void playTone(int frequency, int duration) {
  int period = 1000000 / frequency;  // Period in microseconds
  int halfPeriod = period / 2;      // Half period for HIGH and LOW

  long endTime = millis() + duration;
  while (millis() < endTime) {
    digitalWrite(speakerPin, HIGH);
    delayMicroseconds(halfPeriod);
    digitalWrite(speakerPin, LOW);
    delayMicroseconds(halfPeriod);
  }
}