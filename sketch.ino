#include <Wire.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>

// ==========================================
// PIN CONFIGURATION
// ==========================================

#define TEMP_PIN 2

#define RED_PIN 5
#define GREEN_PIN 6
#define BLUE_PIN 7

#define BUZZER_PIN 8

#define MPU6050_ADDR 0x68

// ==========================================
// SENSOR OBJECTS
// ==========================================

OneWire oneWire(TEMP_PIN);

DallasTemperature temperatureSensor(&oneWire);

LiquidCrystal_I2C lcd(0x27, 16, 2);

// ==========================================
// THRESHOLDS
// ==========================================

#define TEMP_WARNING 40.0
#define TEMP_CRITICAL 55.0

#define VIB_WARNING 0.15
#define VIB_CRITICAL 0.35

#define SAMPLE_COUNT 50

#define MAINTENANCE_LIMIT 3
#define HISTORY_SIZE 5

// ==========================================
// MACHINE STATUS
// ==========================================

enum MachineStatus {
  NORMAL,
  WARNING,
  CRITICAL,
  SENSOR_FAULT
};

MachineStatus machineStatus = NORMAL;
MachineStatus previousStatus = NORMAL;

// ==========================================
// VARIABLES
// ==========================================

float temperatureC = 0.0;
float vibration = 0.0;

bool maintenanceRequired = false;

unsigned long startTime = 0;
unsigned long runtimeSeconds = 0;

unsigned int faultCount = 0;

// Fault history
char faultHistory[HISTORY_SIZE][20];

unsigned long faultTimes[HISTORY_SIZE];

int historyIndex = 0;
int historyCount = 0;

// ==========================================
// MPU6050 INITIALIZATION
// ==========================================

bool initializeMPU6050() {

  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(0x6B);
  Wire.write(0);

  if (Wire.endTransmission() != 0) {
    return false;
  }

  // Set accelerometer range to +/- 2g

  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(0x1C);
  Wire.write(0x00);
  Wire.endTransmission();

  return true;
}

// ==========================================
// READ MPU6050 ACCELERATION
// ==========================================

bool readAcceleration(float &x, float &y, float &z) {

  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(0x3B);

  if (Wire.endTransmission(false) != 0) {
    return false;
  }

  Wire.requestFrom(MPU6050_ADDR, 6, true);

  if (Wire.available() < 6) {
    return false;
  }

  int16_t rawX = Wire.read() << 8 | Wire.read();
  int16_t rawY = Wire.read() << 8 | Wire.read();
  int16_t rawZ = Wire.read() << 8 | Wire.read();

  x = rawX / 16384.0;
  y = rawY / 16384.0;
  z = rawZ / 16384.0;

  return true;
}

// ==========================================
// CALCULATE RMS VIBRATION
// ==========================================

bool calculateVibration(float &rms) {

  float sumX = 0;
  float sumY = 0;
  float sumZ = 0;

  float samplesX[SAMPLE_COUNT];
  float samplesY[SAMPLE_COUNT];
  float samplesZ[SAMPLE_COUNT];

  for (int i = 0; i < SAMPLE_COUNT; i++) {

    if (!readAcceleration(
          samplesX[i],
          samplesY[i],
          samplesZ[i])) {
      return false;
    }

    sumX += samplesX[i];
    sumY += samplesY[i];
    sumZ += samplesZ[i];

    delay(10);
  }

  float meanX = sumX / SAMPLE_COUNT;
  float meanY = sumY / SAMPLE_COUNT;
  float meanZ = sumZ / SAMPLE_COUNT;

  float total = 0;

  for (int i = 0; i < SAMPLE_COUNT; i++) {

    float dx = samplesX[i] - meanX;
    float dy = samplesY[i] - meanY;
    float dz = samplesZ[i] - meanZ;

    total += dx * dx + dy * dy + dz * dz;
  }

  rms = sqrt(total / SAMPLE_COUNT);

  return true;
}

// ==========================================
// MACHINE CONDITION CHECK
// ==========================================

void checkMachineCondition(bool tempOK, bool vibrationOK) {

  if (!tempOK || !vibrationOK) {

    machineStatus = SENSOR_FAULT;
  }

  else if (temperatureC >= TEMP_CRITICAL ||
           vibration >= VIB_CRITICAL) {

    machineStatus = CRITICAL;
  }

  else if (temperatureC >= TEMP_WARNING ||
           vibration >= VIB_WARNING) {

    machineStatus = WARNING;
  }

  else {

    machineStatus = NORMAL;
  }
}

// ==========================================
// RECORD FAULT EVENT
// ==========================================

void recordFault(const char *eventName) {

  faultCount++;

  int i = historyIndex;

  strncpy(faultHistory[i], eventName, 19);
  faultHistory[i][19] = '\0';

  faultTimes[i] = runtimeSeconds;

  historyIndex = (historyIndex + 1) % HISTORY_SIZE;

  if (historyCount < HISTORY_SIZE) {
    historyCount++;
  }

  Serial.println("\n*** FAULT EVENT RECORDED ***");

  Serial.print("Event: ");
  Serial.println(eventName);

  Serial.print("Runtime: ");
  Serial.print(runtimeSeconds);
  Serial.println(" seconds");

  Serial.print("Total Faults: ");
  Serial.println(faultCount);

  if (faultCount >= MAINTENANCE_LIMIT) {
    maintenanceRequired = true;
  }
}

// ==========================================
// UPDATE STATISTICS
// ==========================================

void updateMachineStatistics() {

  runtimeSeconds = (millis() - startTime) / 1000;

  if (machineStatus != previousStatus) {

    if (machineStatus == CRITICAL) {
      recordFault("CRITICAL");
    }

    else if (machineStatus == SENSOR_FAULT) {
      recordFault("SENSOR FAULT");
    }

    previousStatus = machineStatus;
  }
}

// ==========================================
// RGB LED CONTROL
// ==========================================

void setLED(int red, int green, int blue) {

  analogWrite(RED_PIN, red);
  analogWrite(GREEN_PIN, green);
  analogWrite(BLUE_PIN, blue);
}

// ==========================================
// ALERT SYSTEM
// ==========================================

void controlAlerts() {

  switch (machineStatus) {

    case NORMAL:

      if (maintenanceRequired) {
        setLED(0, 0, 255);
      } else {
        setLED(0, 255, 0);
      }

      noTone(BUZZER_PIN);
      break;

    case WARNING:

      setLED(255, 150, 0);
      noTone(BUZZER_PIN);
      break;

    case CRITICAL:

      setLED(255, 0, 0);
      tone(BUZZER_PIN, 2000);
      break;

    case SENSOR_FAULT:

      setLED(150, 0, 255);
      tone(BUZZER_PIN, 1000);
      break;
  }
}

// ==========================================
// LCD DISPLAY
// ==========================================

void updateLCD() {

  lcd.clear();

  lcd.setCursor(0, 0);

  lcd.print("Temp:");
  lcd.print(temperatureC, 1);
  lcd.print((char)223);
  lcd.print("C");

  lcd.setCursor(0, 1);

  switch (machineStatus) {

    case NORMAL:

      if (maintenanceRequired) {
        lcd.print("MAINT REQUIRED");
      } else {
        lcd.print("STATUS: NORMAL");
      }

      break;

    case WARNING:
      lcd.print("STATUS: WARNING");
      break;

    case CRITICAL:
      lcd.print("STATUS: CRITICAL");
      break;

    case SENSOR_FAULT:
      lcd.print("SENSOR ERROR");
      break;
  }
}

// ==========================================
// PRINT FAULT HISTORY
// ==========================================

void printFaultHistory() {

  Serial.println("\n========== FAULT HISTORY ==========");

  if (historyCount == 0) {

    Serial.println("No fault events recorded.");

  } else {

    for (int i = 0; i < historyCount; i++) {

      int index =
        (historyIndex - historyCount + i + HISTORY_SIZE)
        % HISTORY_SIZE;

      Serial.print("Event ");
      Serial.print(i + 1);
      Serial.print(": ");

      Serial.print(faultHistory[index]);

      Serial.print(" | Runtime: ");

      Serial.print(faultTimes[index]);

      Serial.println(" seconds");
    }
  }

  Serial.println("===================================\n");
}

// ==========================================
// SETUP
// ==========================================

void setup() {

  Serial.begin(9600);

  Wire.begin();

  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);

  pinMode(BUZZER_PIN, OUTPUT);

  temperatureSensor.begin();

  lcd.init();
  lcd.backlight();

  startTime = millis();

  Serial.println("INDUSTRIAL EQUIPMENT MONITORING");
  Serial.println("System Initializing...");

  if (!initializeMPU6050()) {

    Serial.println("MPU6050 Initialization Failed!");

    machineStatus = SENSOR_FAULT;

  } else {

    Serial.println("MPU6050 Initialized Successfully.");
  }

  lcd.setCursor(0, 0);
  lcd.print("INDUSTRIAL");
  lcd.setCursor(0, 1);
  lcd.print("MONITORING SYS");

  delay(2000);
}

// ==========================================
// MAIN LOOP
// ==========================================

void loop() {

  // Read temperature

  temperatureSensor.requestTemperatures();

  temperatureC = temperatureSensor.getTempCByIndex(0);

  bool tempOK =
    temperatureC != DEVICE_DISCONNECTED_C &&
    temperatureC >= -55 &&
    temperatureC <= 125;

  // Read vibration

  bool vibrationOK = calculateVibration(vibration);

  // Evaluate machine condition

  checkMachineCondition(tempOK, vibrationOK);

  // Update runtime and fault information

  updateMachineStatistics();

  // Update outputs

  controlAlerts();

  updateLCD();

  // Serial Monitor information

  Serial.println("\n========== MACHINE REPORT ==========");

  Serial.print("Temperature: ");
  Serial.print(temperatureC);
  Serial.println(" C");

  Serial.print("RMS Vibration: ");
  Serial.print(vibration, 4);
  Serial.println(" g");

  Serial.print("Runtime: ");
  Serial.print(runtimeSeconds);
  Serial.println(" seconds");

  Serial.print("Fault Count: ");
  Serial.println(faultCount);

  Serial.print("Maintenance: ");

  if (maintenanceRequired) {
    Serial.println("REQUIRED");
  } else {
    Serial.println("NOT REQUIRED");
  }

  Serial.println("====================================");

  // Print history only when a new event is recorded.
  // recordFault() already prints the new event.

  delay(200);
}