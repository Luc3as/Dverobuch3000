#include <Arduino.h>
#include <DFRobot_BMI160.h>
#include <Wire.h>
#include <avr/wdt.h>  // Include watchdog timer library

// Debugging mode
#define DEBUG true  

// Pin configurations
const int knockSensorPin = A0;
const int knockOutputPin = 7;
const int doorOpenPin = 8;
const int doorClosePin = 9;
const int errorIndicatorPin = 10;

// Timing configurations
const int debounceInterval = 150;
const int pauseInterval = 1000;
const int ledBlinkDuration = 100;
const int patternTimeout = 3000;
const int outputDuration = 1000;
const unsigned long calibrationInterval = 60000;
const unsigned long knockDisableTime = 3000;
const unsigned long errorResetTimeout = 5000;

// Door movement detection thresholds and confidence settings
const float doorOpenThreshold = 1.5;
const float doorCloseThreshold = -1.5;
const int confidenceThreshold = 25;
int doorOpenConfidence = 0;
int doorCloseConfidence = 0;
bool doorStateDetected = false;

// Auto-calibration configurations
const float knockThresholdFactor = 1.5;
const int calibrationSamples = 100;
float baselineVoltage = 0.0;
float filteredVoltage = 0.0;  // Declare filteredVoltage globally

unsigned long lastCalibrationTime = 0;
unsigned long knockDisableStartTime = 0;
bool knockDetectionEnabled = true;

// Error handling
bool errorState = false;
bool lastErrorState = false;
unsigned long errorStartTime = 0;

// Knock detection variables
int knockCounter = 0;
unsigned long lastKnockTime = 0;
unsigned long patternStartTime = 0;
unsigned long ledTurnOffTime = 0;
unsigned long outputTurnOffTime = 0;
unsigned long doorOpenTurnOffTime = 0;
unsigned long doorCloseTurnOffTime = 0;
bool knockOutputOn = false;
bool pauseDetected = false;
String knockPattern = "";
String lastDetectedPattern = "";

// LED control variables
bool isLedOn = false;
bool doorOpenOutputOn = false;
bool doorCloseOutputOn = false;

// IMU sensor setup
DFRobot_BMI160 bmi160;
const int8_t imuI2CAddress = 0x69;
const int imuMaxRetries = 5;

// Function to apply moving average filter
float applyMovingAverage(float newValue) {
    static float knockVoltageBuffer[7] = { 0 };
    static int bufferIndex = 0;

    knockVoltageBuffer[bufferIndex] = newValue;
    bufferIndex = (bufferIndex + 1) % 7;

    float sum = 0;
    for (int i = 0; i < 7; i++) {
        sum += knockVoltageBuffer[i];
    }
    return sum / 7;
}

// Function to calibrate baseline voltage
void calibrateKnockSensor() {
    float sum = 0;
    for (int i = 0; i < calibrationSamples; i++) {
        sum += analogRead(knockSensorPin) * (5.0 / 1023.0);
        delay(10);
    }
    baselineVoltage = sum / calibrationSamples;
    if (DEBUG) {
        Serial.print("Baseline voltage recalibrated: ");
        Serial.println(baselineVoltage, 2);
    }
}

// Function to set error state
void setErrorState(bool state) {
    if (state != lastErrorState) {
        errorState = state;
        lastErrorState = state;

        if (errorState) {
            digitalWrite(errorIndicatorPin, HIGH);
            if (errorStartTime == 0) {
                errorStartTime = millis();
            }
            if (DEBUG) Serial.println("ERROR detected! Setting error pin HIGH.");
        }
        else {
            digitalWrite(errorIndicatorPin, LOW);
            errorStartTime = 0;
            if (DEBUG) Serial.println("System OK. Resetting error pin LOW.");
        }
    }
}

// Function to reset the Arduino Nano properly
void resetArduino() {
    if (DEBUG) Serial.println("System error persisted too long. Resetting...");
    wdt_disable();  // Disable watchdog before resetting to prevent boot loops
    delay(100);
    asm volatile ("jmp 0");  // Software reset
}

// Function to initialize IMU with limited retries
bool initializeIMU() {

    if (bmi160.softReset() == BMI160_OK && bmi160.I2cInit(imuI2CAddress) == BMI160_OK) {
        return true;  // IMU initialized successfully
    }
    Serial.println("IMU initialization failed.");

    delay(1000);

    return false;  // IMU initialization failed after max retries
}

void setup() {
    Serial.begin(115200);
    pinMode(LED_BUILTIN, OUTPUT);
    pinMode(knockOutputPin, OUTPUT);
    pinMode(doorOpenPin, OUTPUT);
    pinMode(doorClosePin, OUTPUT);
    pinMode(errorIndicatorPin, OUTPUT);

    if (DEBUG) {
        Serial.println("Initializing Knock Sensor and IMU...");
    }


    if (!initializeIMU()) {
        setErrorState(true);
        Serial.println("IMU initialization failed.");
        return;  // Stop setup here if initialization fails
    }
    if (!errorState) {
        setErrorState(false);
        if (DEBUG) Serial.println("IMU successfully initialized.");
        calibrateKnockSensor();
        lastCalibrationTime = millis();
    }
}

void loop() {
    unsigned long currentMillis = millis();

    // If error state is set, allow recovery time before resetting the board
    if (errorState) {
        if (currentMillis - errorStartTime > errorResetTimeout) {
            Serial.println("Error persisted too long. Resetting...");
            resetArduino();
        }
        return;  // Skip the rest of the loop until error is resolved

        if (currentMillis - lastCalibrationTime >= calibrationInterval) {
            calibrateKnockSensor();
            lastCalibrationTime = currentMillis;
        }
    }

    // Disable knock detection for a period after detecting door movement
    if (!knockDetectionEnabled && currentMillis - knockDisableStartTime > knockDisableTime) {
        knockDetectionEnabled = true;
        if (DEBUG) Serial.println("Knock detection re-enabled.");
    }

    float knockVoltage = analogRead(knockSensorPin) * (5.0 / 1023.0);
    filteredVoltage = applyMovingAverage(knockVoltage);

    // Knock detection logic (only if enabled)
    if (knockDetectionEnabled && filteredVoltage > (baselineVoltage * knockThresholdFactor)) {
        if (currentMillis - lastKnockTime > debounceInterval) {
            knockCounter++;
            knockPattern += "S";
            lastKnockTime = currentMillis;
            digitalWrite(LED_BUILTIN, HIGH);
            isLedOn = true;
            ledTurnOffTime = currentMillis + ledBlinkDuration;

            if (DEBUG) Serial.println("Knock detected!");
        }
    }

    // Turn off LED after blink duration
    if (isLedOn && currentMillis >= ledTurnOffTime) {
        digitalWrite(LED_BUILTIN, LOW);
        isLedOn = false;
    }

    if (knockCounter > 0 && currentMillis - lastKnockTime > pauseInterval && !pauseDetected) {
        knockPattern += "P";
        pauseDetected = true;
        if (DEBUG) Serial.println("Pause detected!");
    }

    // Check for pattern completion after max pattern time
    if (patternStartTime == 0) {
        patternStartTime = currentMillis;
    }
    else if (currentMillis - patternStartTime > patternTimeout) {
        if (knockPattern.indexOf("SS") != -1) {
            digitalWrite(knockOutputPin, HIGH);
            knockOutputOn = true;
            outputTurnOffTime = currentMillis + outputDuration;
            Serial.print("Pattern Matched:");
            Serial.println(knockPattern); // Output the knock pattern here
        }

        knockPattern = "";
        knockCounter = 0;
        patternStartTime = 0;
    }

    int16_t imuData[6] = { 0 };
    if (bmi160.getAccelGyroData(imuData) == BMI160_OK) {
        setErrorState(false);
        float gyroY = imuData[1] * 3.14 / 180.0;

        if (gyroY > doorOpenThreshold) {
            doorOpenConfidence++;
            if (doorOpenConfidence >= confidenceThreshold && !doorStateDetected) {
                digitalWrite(doorOpenPin, HIGH);
                doorOpenOutputOn = true;
                doorOpenTurnOffTime = currentMillis + outputDuration;
                Serial.println("Door OPENING detected!");
                doorStateDetected = true;
                knockDetectionEnabled = false;
                knockDisableStartTime = currentMillis;
            }
        }
        else if (gyroY < doorCloseThreshold) {
            doorCloseConfidence++;
            if (doorCloseConfidence >= confidenceThreshold && !doorStateDetected) {
                digitalWrite(doorClosePin, HIGH);
                doorCloseOutputOn = true;
                doorCloseTurnOffTime = currentMillis + outputDuration;
                Serial.println("Door CLOSING detected!");
                doorStateDetected = true;
                knockDetectionEnabled = false;
                knockDisableStartTime = currentMillis;
            }
        }
        else {
            doorOpenConfidence = 0;
            doorCloseConfidence = 0;
        }

        // Output data to Teleplot
        Serial.print(">v:");
        Serial.print(filteredVoltage);
        // Serial.print(",gX:");
        // Serial.print(imuData[0] * 3.14 / 180.0);
        Serial.print(",gY:");
        Serial.print(gyroY);
        // Serial.print(",gZ:");
        // Serial.print(imuData[2] * 3.14 / 180.0);
        // Serial.print(",aX:");
        // Serial.print(imuData[3] / 16384.0);
        // Serial.print(",aY:");
        // Serial.print(imuData[4] / 16384.0);
        // Serial.print(",aZ:");
        // Serial.print(imuData[5] / 16384.0);
        Serial.println();
    }

    static int16_t lastImuData[6] = { 0 };
    static unsigned long stableTime = 0;
    const unsigned long stabilityThreshold = 1000; // 1 second

    if (memcmp(imuData, lastImuData, sizeof(lastImuData)) == 0) {
        stableTime += millis() - stableTime;
    }
    else {
        stableTime = 0;
    }

    memcpy(lastImuData, imuData, sizeof(lastImuData));

    if (stableTime >= stabilityThreshold) {
        setErrorState(true);
        Serial.println("IMU data read failed.");
    }


    if (knockOutputOn && currentMillis >= outputTurnOffTime) {
        digitalWrite(knockOutputPin, LOW);
        knockOutputOn = false;
    }

    if (doorOpenOutputOn && currentMillis >= doorOpenTurnOffTime) {
        digitalWrite(doorOpenPin, LOW);
        doorOpenOutputOn = false;
        doorStateDetected = false; // Reset door state detected flag
    }

    if (doorCloseOutputOn && currentMillis >= doorCloseTurnOffTime) {
        digitalWrite(doorClosePin, LOW);
        doorCloseOutputOn = false;
        doorStateDetected = false; // Reset door state detected flag
    }

}
