/*
 * Arduino MQ-3 Digital Breathalyzer
 * Lodz University of Technology — Electronic Circuits & Data Transmission in Medical Equipment
 * Authors: Alessandro Zambon, Piotr Grzelak
 *
 * Features:
 *  - 100-sample startup clean-air R0 baseline calibration on Analog Pin A0
 *  - Voltage-divider sensor resistance calculation (RL = 10 kOhm, CleanAirFactor = 60.0)
 *  - Power-law BAC conversion in promils (g/L): BAC = 0.2 * (Rs / R0)^(-1.9)
 *  - 4-digit 7-segment display driven via 74HC595 shift register (pins 4, 5, 6)
 *  - Alternating 2-second readout between BAC (x100) and raw ADC counts
 *  - Common-Anode PWM RGB status LED (pins 9, 10, 11): Green -> Orange -> Red
 */

#include <LEDDisplay74HC595.h>

// Intoxication thresholds in promils (g/L)
const float soberLimit = 0.20;
const float drunkLimit = 0.50;

#define MQ3pin A0

// 74HC595 Shift Register pins for 4-digit 7-segment display
const int sclkPin = 4;
const int rclkPin = 5;
const int dioPin  = 6;

// Common Anode RGB LED PWM pins
const int redPin   = 9;
const int greenPin = 10;
const int bluePin  = 11;

LEDDisplay74HC595 ledDisplay(sclkPin, rclkPin, dioPin);

unsigned long previousMillis = 0;
const long interval = 2000;

int bacValueGlobal  = 0;
int rawSensorGlobal = 0;

// MQ-3 Physics & Calibration Parameters
const float loadResistance = 10.0;   // Load resistor RL (kOhm)
const float cleanAirFactor = 60.0;   // Datasheet Rs/R0 ratio in clean air
float r0 = 10.0;

void setColor(int redValue, int greenValue, int blueValue) {
  // Common-anode inversion: 255 = OFF, 0 = full brightness
  analogWrite(redPin, 255 - redValue);
  analogWrite(greenPin, 255 - greenValue);
  analogWrite(bluePin, 255 - blueValue);
}

void setup() {
  pinMode(redPin, OUTPUT);
  pinMode(bluePin, OUTPUT);
  pinMode(greenPin, OUTPUT);

  // Start with RGB LED turned off
  analogWrite(redPin, 255);
  analogWrite(greenPin, 255);
  analogWrite(bluePin, 255);

  Serial.begin(9600);
  Serial.println("MQ3 warming up and calibrating");

  // 100-sample clean-air baseline calibration for R0
  float sensorSum = 0;
  for (int i = 0; i < 100; i++) {
    sensorSum += analogRead(MQ3pin);
    delay(20);
  }
  float sensorAvg = sensorSum / 100.0;
  float voltage = sensorAvg * (5.0 / 1023.0);
  float sensorResistance = ((5.0 * loadResistance) / voltage) - loadResistance;
  r0 = sensorResistance / cleanAirFactor;

  Serial.print("R0 Calibrated: ");
  Serial.println(r0);

  // Brief green ready pulse
  setColor(0, 255, 0);
  delay(500);
  setColor(0, 0, 0);
}

void loop() {
  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;

    int rawValue = analogRead(MQ3pin);
    rawSensorGlobal = rawValue;

    float voltage = rawValue * (5.0 / 1023.0);
    float sensorResistance = ((5.0 * loadResistance) / voltage) - loadResistance;
    float ratio = sensorResistance / r0;

    // Power-law sensitivity approximation (promils, g/L)
    float alcoholContent = 0.2 * pow(ratio, -1.9);
    if (alcoholContent < 0.02) {
      alcoholContent = 0.0;
    }

    // Scale by 100 for integer 4-digit 7-segment display
    bacValueGlobal = (int)(alcoholContent * 100);

    Serial.print("Raw: ");
    Serial.print(rawValue);
    Serial.print(" | BAC: ");
    Serial.println(alcoholContent);

    // Traffic-light PWM feedback
    if (alcoholContent < soberLimit) {
      setColor(0, 255, 0);       // Green: Safe (< 0.20 g/L)
    } else if (alcoholContent >= soberLimit && alcoholContent < drunkLimit) {
      setColor(255, 85, 0);      // Orange: Warning (0.20 - 0.50 g/L)
    } else {
      setColor(255, 0, 0);       // Red: Intoxicated (>= 0.50 g/L)
    }
  }

  // Alternate 7-segment display every 2 seconds between BAC*100 and raw ADC value
  unsigned long timeChunk = currentMillis / 2000;
  if (timeChunk % 2 == 0) {
    ledDisplay.refresh(bacValueGlobal, 0);
  } else {
    ledDisplay.refresh(rawSensorGlobal, 0);
  }
}
