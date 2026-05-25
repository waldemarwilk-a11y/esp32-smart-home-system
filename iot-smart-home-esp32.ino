// ======================================================
//  SMART HOME / IOT MONITORING SYSTEM (ARDUINO PROJECT)
//  Features: WiFi, TCP Server, OLED Display, Sensors,
//            Alarm System, Night Light, Time Sync (NTP)
// ======================================================

#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <TimeLib.h>
#include <ArduinoJson.h>  // JSON parsing for IoT commands


// ================= WIFI & NETWORK CONFIG =================

// WiFi credentials
const char* ssid     = "Wokwi-GUEST";
const char* password = "";

// TCP server on port 6668 for remote commands
WiFiServer server(6668);

// NTP configuration
#define NTP_SERVER     "pool.ntp.org"
#define UTC_OFFSET     3600 // UTC+1 for Poland
#define UTC_OFFSET_DST 3600 // Additional 1 hour for daylight saving

// OLED display configuration
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define SCREEN_ADDRESS 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);


// ================= SENSORS CONFIGURATION =================

// DHT22 sensor configuration
#define DHTPIN 13 // Pin connected to DHT22
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// OneWire bus for DS18B20
#define ONE_WIRE_BUS 4
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);
float indoorTemperature = 0.0;


// ================= ALARM & INPUT CONTROLS =================

// Alarm configuration
int alarmHour = 7;
int alarmMinute = 0;
bool alarmEnabled = false;
bool alarmActive = false;
unsigned long alarmStartMillis = 0;
const unsigned long alarmDuration = 30000; // 30 seconds

// Pins for buzzer and buttons
#define BUZZER_PIN       26
#define BTN_SET_PIN      14
#define BTN_INCREASE_PIN 27
#define BTN_DECREASE_PIN 33
#define BTN_PAGE_PIN     25

// Pins for PIR sensor and LED
#define PIR_SENSOR_PIN 5
#define LED_PIN        32

// Debounce
unsigned long lastDebounceTimeHour   = 0;
unsigned long lastDebounceTimeMinute = 0;
unsigned long lastDebounceTimePage   = 0;
const unsigned long debounceDelay       = 200;
const unsigned long debounceDelayPage   = 200;

// Sensor read timing
unsigned long lastSensorReadTime      = 0;
const unsigned long sensorReadInterval = 2000; // 2 seconds
float temperature = 0.0;
float humidity    = 0.0;
float lastValidTemp = 0.0;
float lastValidHum  = 0.0;

// Timer for LED auto-off
unsigned long ledTurnOffTime         = 0;
const unsigned long LED_ON_DURATION  = 5000; // 5 seconds

// Buzzer timing
const unsigned long buzzerOnDuration  = 500;
const unsigned long buzzerOffDuration = 500;
bool buzzerState = false;
unsigned long lastBuzzerToggleTime    = 0;

// Manual mode time
bool manualMode = false;
int manualHour = 12, manualMinute = 0, manualSecond = 0;
int manualDay  = 1, manualMonth = 1, manualYear = 2025;
bool inSettingsMode = false;
unsigned long decreasePressStartTime = 0;


// ================= TIME MANAGEMENT (NTP + MANUAL MODE) =================

// Time sync
unsigned long lastTimeSync         = 0;
const unsigned long timeSyncInterval = 1800000; // 30 minutes

// Night light config
int nightStartHour    = 22;
int nightEndHour      = 6;
bool nightLightActive = false;
unsigned long lightTurnOffMillis   = 0;
const unsigned long lightDuration  = 10000; // 10 seconds


// ================= DISPLAY & UI STATE MANAGEMENT =================

// Display and edit mode
int currentPage = 0;
bool editMode = false;
int editStage = 0;
unsigned long flashTimerStart = 0;
bool flashFlag = false;

// JSON document buffer
StaticJsonDocument<200> jsonDoc;


// ================= SETUP =================

void setup() {
  Serial.begin(115200);

  // Initialize OLED display
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    for (;;);
  }
  display.clearDisplay();
  display.display();
  delay(1000);

  // Initialize sensors
  dht.begin();
  sensors.begin();

  // Connect to Wi-Fi
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Connecting to WiFi...");
  display.display();

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(100);
  }
  display.clearDisplay();
  display.println("WiFi Connected!");
  display.display();
  delay(1000);
  Serial.println("IP: " + WiFi.localIP().toString());

  // Start TCP server
  server.begin();
  Serial.println("TCP server started on port 6668");

  // Configure NTP
  configTime(UTC_OFFSET, UTC_OFFSET_DST, NTP_SERVER);
  synchronizeTime();

  // Configure pins
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  pinMode(BTN_SET_PIN, INPUT_PULLUP);
  pinMode(BTN_INCREASE_PIN, INPUT_PULLUP);
  pinMode(BTN_DECREASE_PIN, INPUT_PULLUP);
  pinMode(BTN_PAGE_PIN, INPUT_PULLUP);
  pinMode(PIR_SENSOR_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
}


// ================= MAIN LOOP =================

void loop() {
  unsigned long currentMillis = millis();

  // Handle incoming TCP commands
  WiFiClient client = server.available();
  if (client && client.connected()) {
    String line = client.readStringUntil('\n');
    DeserializationError err = deserializeJson(jsonDoc, line);
    if (!err) {
      const char* cmd = jsonDoc["power"];
      if (cmd) {
        if (strcmp(cmd, "on") == 0) {
          digitalWrite(LED_PIN, HIGH);
          client.println("{ \"status\": \"on\" }");
        } else if (strcmp(cmd, "off") == 0) {
          digitalWrite(LED_PIN, LOW);
          client.println("{ \"status\": \"off\" }");
        } else {
          client.println("{ \"error\": \"unknown command\" }");
        }
      } else {
        client.println("{ \"error\": \"missing command\" }");
      }
    } else {
      client.println("{ \"error\": \"invalid JSON\" }");
    }
    client.stop();
  }

  // Synchronize time every 30 minutes
  if (!manualMode && currentMillis - lastTimeSync >= timeSyncInterval) {
    synchronizeTime();
    lastTimeSync = currentMillis;
    Serial.println("Time synchronized with NTP server.");
  }

  // Enter settings on long press
  if (digitalRead(BTN_DECREASE_PIN) == LOW && !editMode) {
    if (!decreasePressStartTime) decreasePressStartTime = currentMillis;
    else if (currentMillis - decreasePressStartTime > 2000) {
      inSettingsMode = true;
      decreasePressStartTime = 0;
    }
  } else {
    decreasePressStartTime = 0;
  }

  if (inSettingsMode) {
    handleSettings();
    return;
  }

  // Manual mode simulation
  static unsigned long lastManualUpdate = 0;
  if (manualMode && currentMillis - lastManualUpdate >= 60000) {
    manualMinute = (manualMinute + 1) % 60;
    if (manualMinute == 0) manualHour = (manualHour + 1) % 24;
    lastManualUpdate = currentMillis;
  }

  // Regular tasks
  updateSensorData(currentMillis);
  updateIndoorTemperature();
  handleButtons(currentMillis);
  checkAlarm(currentMillis);
  handleNightLight(currentMillis);

  // Update display
  display.clearDisplay();
  if (currentPage == 0) displayPage1(); else displayPage2();
  display.display();

  // Handle buzzer if alarm active
  handleBuzzer(currentMillis);
}


// ================= SENSOR LOGIC =================

void updateSensorData(unsigned long currentMillis) {
  if (currentMillis - lastSensorReadTime >= sensorReadInterval) {
    float temp = dht.readTemperature();
    float hum = dht.readHumidity();

    if (!isnan(temp) && !isnan(hum)) {
      temperature = temp;
      humidity = hum;
      lastValidTemp = temp;
      lastValidHum = hum;
    } else {
      temperature = lastValidTemp;
      humidity = lastValidHum;
    }

    lastSensorReadTime = currentMillis;
  }
}

void updateIndoorTemperature() {
  unsigned long currentMillis = millis();

  // Sprawdź, czy minął odpowiedni czas od ostatniego odczytu
  if (currentMillis - lastTempReadTime < tempReadInterval) {
    return;
  }

  lastTempReadTime = currentMillis; // Aktualizacja czasu ostatniego odczytu

  // Poproś o temperatury z DS18B20
  sensors.requestTemperatures();
  float temp = sensors.getTempCByIndex(0); // Odczytaj temperaturę z czujnika (pierwszy na magistrali)

  // Walidacja temperatury
  if (temp == DEVICE_DISCONNECTED_C || isnan(temp)) {
    Serial.println("Błąd: DS18B20 nie zwrócił prawidłowych danych.");
    return; // Zatrzymaj odczyt
  }

  if (temp > -55.0 && temp < 125.0) {
    indoorTemperature = temp; // Zaktualizuj temperaturę, jeśli mieści się w prawidłowym zakresie
  } else {
    Serial.println("Błąd: Odczyt temperatury poza zakresem.");
  }
}

void synchronizeTime() {
  if (manualMode) {
    setTime(manualHour, manualMinute, manualSecond, manualDay, manualMonth, manualYear);
  } else {
    struct tm timeinfo;
    if (getLocalTime(&timeinfo)) {
      setTime(timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec,
              timeinfo.tm_mday, timeinfo.tm_mon + 1, timeinfo.tm_year + 1900);
    }
  }
}


void handleButtons(unsigned long currentMillis) {
  // Obsługa BTN_SET_PIN (jednorazowe wciśnięcie)
  if (digitalRead(BTN_SET_PIN) == LOW && currentMillis - lastDebounceTimeHour > debounceDelay) {
    if (alarmActive) {
      deactivateAlarm(); // Wyłącz alarm, jeśli jest aktywny
    } else if (!editMode) {
      editMode = true; // Wejście w tryb edycji
      editStage = 1;   // Rozpocznij edycję od godzin
    } else {
      editStage = (editStage % 3) + 1; // Przejście do następnego etapu edycji
      if (editStage == 1) editMode = false; // Wyjście z trybu edycji
    }
    lastDebounceTimeHour = currentMillis;

    // Poczekaj, aż przycisk zostanie puszczony, aby zapobiec wielokrotnym wciśnięciom
    while (digitalRead(BTN_SET_PIN) == LOW);
  }

  // Obsługa BTN_PAGE_PIN (jednorazowe wciśnięcie)
  if (digitalRead(BTN_PAGE_PIN) == LOW && currentMillis - lastDebounceTimePage > debounceDelayPage) {
    currentPage = (currentPage + 1) % 2; // Przełącz między stronami 0 i 1
    lastDebounceTimePage = currentMillis;

    // Poczekaj, aż przycisk zostanie puszczony
    while (digitalRead(BTN_PAGE_PIN) == LOW);
  }

  // Obsługa BTN_INCREASE_PIN (pozostaje bez zmian)
  if (digitalRead(BTN_INCREASE_PIN) == LOW && currentMillis - lastDebounceTimeMinute > debounceDelay) {
    if (editMode) {
      if (editStage == 1) {
        alarmHour = (alarmHour + 1) % 24; // Zwiększ godzinę
      } else if (editStage == 2) {
        alarmMinute = (alarmMinute + 1) % 60; // Zwiększ minutę
      } else if (editStage == 3) {
        alarmEnabled = !alarmEnabled; // Przełącz status alarmu
      }
    }
    lastDebounceTimeMinute = currentMillis;
  }

  // Obsługa BTN_DECREASE_PIN (pozostaje bez zmian)
  if (digitalRead(BTN_DECREASE_PIN) == LOW) {
    if (!editMode) {
      // Obsługa długiego przytrzymania w trybie nie-edycji
      if (decreasePressStartTime == 0) {
        decreasePressStartTime = currentMillis;
      } else if (currentMillis - decreasePressStartTime > 2000) {
        inSettingsMode = true; // Wejście w tryb ustawień
        decreasePressStartTime = 0; // Zresetuj timer
      }
    } else {
      // Obsługa krótkich wciśnięć w trybie edycji
      if (currentMillis - lastDebounceTimeDecrease > debounceDelay) {
        if (editStage == 1) {
          alarmHour = (alarmHour == 0) ? 23 : alarmHour - 1; // Zmniejsz godzinę
        } else if (editStage == 2) {
          alarmMinute = (alarmMinute == 0) ? 59 : alarmMinute - 1; // Zmniejsz minutę
        }
        lastDebounceTimeDecrease = currentMillis;
      }
    }
  } else {
    decreasePressStartTime = 0; // Reset, jeśli przycisk nie jest wciśnięty
  }

  // Obsługa migania w trybie edycji
  if (editMode && currentMillis - flashTimerStart >= 500) {
    flashFlag = !flashFlag;
    flashTimerStart = currentMillis;
  }
}


// ================= DISPLAY RENDERING =================

void displayPage1() {
  display.clearDisplay();
  
  // Wyświetlanie czasu (duży tekst na środku)
  display.setTextSize(2);
  display.setCursor(10, 5); // Wyśrodkowanie godziny
  display.printf("%02d:%02d:%02d", hour(), minute(), second());

  // Wyświetlanie daty (pod godziną)
  display.setTextSize(1);
  display.setCursor(10, 24);
  display.printf("Date: %02d/%02d/%04d", day(), month(), year());

  // Informacje o alarmie (na dole)
  display.setCursor(10, 50);
  display.print("Alarm: ");

  // Wyświetlanie godziny alarmu z miganiem
  if (!(editMode && editStage == 1 && flashFlag)) {
    display.print(alarmHour < 10 ? "0" : "");
    display.print(alarmHour);
  } else {
    display.print("  "); // Miganie godziny
  }
  display.print(":");
  if (!(editMode && editStage == 2 && flashFlag)) {
    display.print(alarmMinute < 10 ? "0" : "");
    display.print(alarmMinute);
  } else {
    display.print("  "); // Miganie minut
  }

  // Wyświetlanie statusu ON/OFF z miganiem
  display.print(" ");
  if (!(editMode && editStage == 3 && flashFlag)) {
    display.print(alarmEnabled ? "ON" : "OFF");
  } else {
    display.print("  "); // Miganie ON/OFF
  }
  
  display.display();
}

void displayPage2() {
  display.clearDisplay();
  display.setTextSize(1); // Mniejszy rozmiar czcionki dla lepszego rozmieszczenia
  display.setCursor(0, 0);
  display.print("Temp: ");
  display.print(temperature, 1); // Aktualna temperatura z czujnika DHT22
  display.println(" C");

  display.setCursor(0, 15); // Druga linia dla wilgotności
  display.print("Humidity: ");
  display.print(humidity, 1);
  display.println(" %");

  display.setCursor(0, 30);
  display.print("Temp inside: ");
  display.print(indoorTemperature, 1); // Wyświetlanie temperatury z DS18B20
  display.println(" C");

  display.drawLine(0, 45, 128, 45, SSD1306_WHITE); // Dekoracyjna linia pozioma

  display.setCursor(0, 50); // Dolna linia, opcjonalny podpis lub inne dane
  display.print("Screen 2: Sensor Data");
}

void handleNightLight(unsigned long currentMillis) {
  int currentHour = manualMode ? manualHour : hour();
  bool withinNightTime = (currentHour >= nightStartHour || currentHour < nightEndHour);

  if (withinNightTime && digitalRead(PIR_SENSOR_PIN) == HIGH) {
    // Jeśli ruch jest wykryty, włącz światło na określony czas
    digitalWrite(LED_PIN, HIGH);
    nightLightActive = true;
    lightTurnOffMillis = currentMillis + lightDuration; // Ustaw czas wyłączenia
  }

  // Wyłącz światło, jeśli minął czas świecenia
  if (nightLightActive && currentMillis >= lightTurnOffMillis) {
    digitalWrite(LED_PIN, LOW);
    nightLightActive = false;
  }
}


// ================= ALARM SYSTEM LOGIC =================

void activateAlarm(unsigned long currentMillis) {
  alarmActive = true;
  alarmStartMillis = currentMillis;
  buzzerState = true; // Start buzzer
  lastBuzzerToggleTime = currentMillis;
  Serial.println("Alarm Activated!"); // Debug output
}

void deactivateAlarm() {
  alarmActive = false;
  digitalWrite(BUZZER_PIN, LOW); // Ensure buzzer is off
  buzzerState = false;
  Serial.println("Alarm Deactivated!"); // Debug output
}


void handleBuzzer(unsigned long currentMillis) {
  if (!alarmActive) {
    digitalWrite(BUZZER_PIN, LOW); // Ensure buzzer is off if alarm is inactive
    return;
  }

  // Check if 30 seconds have passed since the alarm started
  if (currentMillis - alarmStartMillis >= alarmDuration) {
    deactivateAlarm(); // Automatically deactivate the alarm
    return;
  }

  // Toggle buzzer based on timing
  if (buzzerState) { // If buzzer is ON
    if (currentMillis - lastBuzzerToggleTime >= buzzerOnDuration) {
      digitalWrite(BUZZER_PIN, LOW); // Turn OFF buzzer
      buzzerState = false;
      lastBuzzerToggleTime = currentMillis;
    }
  } else { // If buzzer is OFF
    if (currentMillis - lastBuzzerToggleTime >= buzzerOffDuration) {
      digitalWrite(BUZZER_PIN, HIGH); // Turn ON buzzer
      buzzerState = true;
      lastBuzzerToggleTime = currentMillis;
    }
  }
}


// ================= SETTINGS MODE (UI CONFIGURATION) =================

void handleSettings() {
  static int settingsStage = 0; 
  static unsigned long lastButtonPress = 0;
  static bool enteredSettings = false; // Nowa flaga do ignorowania pierwszego odczytu DECREASE_PIN

  if (!enteredSettings) {
    while (digitalRead(BTN_DECREASE_PIN) == LOW); // Czekamy na puszczenie przycisku tylko raz po wejściu
    enteredSettings = true;
  }

  display.clearDisplay();
  display.setTextSize(1);

  switch (settingsStage) {
    case 0: // Wybór trybu
      display.setCursor(0, 0);
      display.println("Mode:");
      display.println(manualMode ? "Manual" : "Automatic");
      if (digitalRead(BTN_INCREASE_PIN) == LOW && millis() - lastButtonPress > debounceDelay) {
        manualMode = true;
        lastButtonPress = millis();
      }
      if (digitalRead(BTN_DECREASE_PIN) == LOW && millis() - lastButtonPress > debounceDelay) {
        manualMode = false;
        lastButtonPress = millis();
      }
      break;

    case 1: // Ustawienie dnia
      display.setCursor(0, 0);
      display.println("Day:");
      display.printf("%02d\n", manualDay);
      if (digitalRead(BTN_INCREASE_PIN) == LOW && millis() - lastButtonPress > debounceDelay) {
        manualDay = (manualDay % 31) + 1;
        lastButtonPress = millis();
      }
      if (digitalRead(BTN_DECREASE_PIN) == LOW && millis() - lastButtonPress > debounceDelay) {
        manualDay = (manualDay == 1) ? 31 : manualDay - 1;
        lastButtonPress = millis();
      }
      break;

    case 2: // Ustawienie miesiąca
      display.setCursor(0, 0);
      display.println("Month:");
      display.printf("%02d\n", manualMonth);
      if (digitalRead(BTN_INCREASE_PIN) == LOW && millis() - lastButtonPress > debounceDelay) {
        manualMonth = (manualMonth % 12) + 1;
        lastButtonPress = millis();
      }
      if (digitalRead(BTN_DECREASE_PIN) == LOW && millis() - lastButtonPress > debounceDelay) {
        manualMonth = (manualMonth == 1) ? 12 : manualMonth - 1;
        lastButtonPress = millis();
      }
      break;

    case 3: // Ustawienie roku
      display.setCursor(0, 0);
      display.println("Year:");
      display.printf("%04d\n", manualYear);
      if (digitalRead(BTN_INCREASE_PIN) == LOW && millis() - lastButtonPress > debounceDelay) {
        manualYear++;
        lastButtonPress = millis();
      }
      if (digitalRead(BTN_DECREASE_PIN) == LOW && millis() - lastButtonPress > debounceDelay) {
        manualYear--;
        lastButtonPress = millis();
      }
      break;

    case 4: // Ustawienie godziny w trybie manualnym
      display.setCursor(0, 0);
      display.println("Hour:");
      display.printf("%02d\n", manualHour);
      if (digitalRead(BTN_INCREASE_PIN) == LOW && millis() - lastButtonPress > debounceDelay) {
        manualHour = (manualHour + 1) % 24;
        lastButtonPress = millis();
      }
      if (digitalRead(BTN_DECREASE_PIN) == LOW && millis() - lastButtonPress > debounceDelay) {
        manualHour = (manualHour == 0) ? 23 : manualHour - 1;
        lastButtonPress = millis();
      }
      break;

    case 5: // Ustawienie minut w trybie manualnym
      display.setCursor(0, 0);
      display.println("Minute:");
      display.printf("%02d\n", manualMinute);
      if (digitalRead(BTN_INCREASE_PIN) == LOW && millis() - lastButtonPress > debounceDelay) {
        manualMinute = (manualMinute + 1) % 60;
        lastButtonPress = millis();
        synchronizeTime();
      }
      if (digitalRead(BTN_DECREASE_PIN) == LOW && millis() - lastButtonPress > debounceDelay) {
        manualMinute = (manualMinute == 0) ? 59 : manualMinute - 1;
        lastButtonPress = millis();
        synchronizeTime();
      }
      break;

    case 6: // Ustawienie godziny rozpoczęcia nocy
      display.setCursor(0, 0);
      display.println("Night Start Hour:");
      display.printf("%02d\n", nightStartHour);
      if (digitalRead(BTN_INCREASE_PIN) == LOW && millis() - lastButtonPress > debounceDelay) {
        nightStartHour = (nightStartHour + 1) % 24;
        lastButtonPress = millis();
      }
      if (digitalRead(BTN_DECREASE_PIN) == LOW && millis() - lastButtonPress > debounceDelay) {
        nightStartHour = (nightStartHour == 0) ? 23 : nightStartHour - 1;
        lastButtonPress = millis();
      }
      break;

    case 7: // Ustawienie godziny zakończenia nocy
      display.setCursor(0, 0);
      display.println("Night End Hour:");
      display.printf("%02d\n", nightEndHour);
      if (digitalRead(BTN_INCREASE_PIN) == LOW && millis() - lastButtonPress > debounceDelay) {
        nightEndHour = (nightEndHour + 1) % 24;
        lastButtonPress = millis();
      }
      if (digitalRead(BTN_DECREASE_PIN) == LOW && millis() - lastButtonPress > debounceDelay) {
        nightEndHour = (nightEndHour == 0) ? 23 : nightEndHour - 1;
        lastButtonPress = millis();
      }
      break;

    case 8: // Zakończenie ustawień
      inSettingsMode = false;
      enteredSettings = false; // Resetujemy flagę przed kolejnym wejściem do ustawień
      settingsStage = 0;
      synchronizeTime();
      break;
  }
  // Dodanie legendy na każdym ekranie
  display.setCursor(0, 30);
  display.println("Page -> Next");
  display.setCursor(0, 40);
  display.println("Set -> Back");
  display.setCursor(28, 56);
  display.println("Settings");

  if (digitalRead(BTN_SET_PIN) == LOW && millis() - lastButtonPress > debounceDelay) {
    if (settingsStage > 0) {
      do {
        settingsStage--;
      } while (!manualMode && (settingsStage > 0 && settingsStage < 6)); // Skok bezpośrednio do trybu nocnego
    }
    lastButtonPress = millis();
  }

  if (digitalRead(BTN_PAGE_PIN) == LOW && millis() - lastButtonPress > debounceDelay) {
    do {
      settingsStage++;
    } while (!manualMode && (settingsStage > 0 && settingsStage < 6)); // Skok bezpośrednio do trybu nocnego
    lastButtonPress = millis();
  }
  display.display();
}

void checkAlarm(unsigned long currentMillis) {
  static bool alarmTriggeredThisMinute = false;

  if (!alarmEnabled || editMode) return; // Skip if alarm is not enabled or in edit mode

  int currentHour, currentMinute;

  if (manualMode) {
    currentHour = manualHour;
    currentMinute = manualMinute;
  } else {
    currentHour = hour();
    currentMinute = minute();
  }

  // Check if the current time matches the alarm time and it's the beginning of the minute
  if (currentHour == alarmHour && currentMinute == alarmMinute && second() == 0) {
    if (!alarmTriggeredThisMinute && !alarmActive) {
      activateAlarm(currentMillis);
      alarmTriggeredThisMinute = true;
    }
  } else {
    alarmTriggeredThisMinute = false;
  }
}

