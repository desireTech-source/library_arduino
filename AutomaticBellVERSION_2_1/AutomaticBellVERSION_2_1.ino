    #define BLYNK_TEMPLATE_ID "TMPL2mWnp7V_Y"
#define BLYNK_TEMPLATE_NAME "topdv"

#include <WiFi.h>
#include <WiFiManager.h>          // For WiFi configuration - requires installation
#include <BlynkSimpleEsp32.h>
#include <time.h>
#include <Preferences.h>          // Better than EEPROM for ESP32 - built-in
#include <esp_task_wdt.h>         // Hardware watchdog - built-in

// LED PWM Configuration
#define LED_BUILTIN 2
#define LEDC_CHANNEL 0
#define LEDC_RESOLUTION 8      // 8-bit resolution (0-255)
#define LEDC_FREQUENCY 5000    // 5 kHz

// NTP Configuration
#define NTP_SERVER     "pool.ntp.org"
#define UTC_OFFSET     7200    // Rwanda UTC+2
#define UTC_OFFSET_DST 0

// Hardware pins
const int lamp = 5;
const int bell = 4;
const int lampButton = 12;
const int bellButton = 14;
const int configButton = 13;    // Button to enter config mode

// State variables
bool lampState = false;
bool manualLampOverride = false;
bool lastLampButtonState = HIGH;
bool lastBellButtonState = HIGH;
int currentDayOfWeek = -1;
int lastKnownDayOfWeek = -1;

// Bell schedules with tolerance support (±3 minutes)
String WeekdayRingTime[] = {"8:45", "9:25", "10:05", "10:45", "11:00", "11:40", "12:20",
                            "13:25", "14:05", "14:45", "15:00", "15:40", "16:20", "17:00"};
String WeekendRingTime[] = {"07:30", "8:00", "10:00", "12:20", "18:30", "19:20", "21:30"};

// Lighting schedule
struct LightingSchedule {
    int startHour;
    int startMinute;
    int endHour;
    int endMinute;
    bool active;
};

LightingSchedule WeekdayLights[] = {
    {18, 0, 18, 40, true},
    {19, 20, 22, 30, true},
};

LightingSchedule WeekendLights[] = {
    {6, 0, 20, 0, true},
};

LightingSchedule CustomLights[5] = {};
int customLightCount = 0;

bool hasRungWeekday[sizeof(WeekdayRingTime) / sizeof(WeekdayRingTime[0])] = {false};
bool hasRungWeekend[sizeof(WeekendRingTime) / sizeof(WeekendRingTime[0])] = {false};

// Network status
bool wasDisconnected = false;
String lastKnownTime = "";
unsigned long lastSuccessfulConnection = 0;
int connectionAttempts = 0;

// Error tracking
unsigned long errorCounters[10] = {0};
#define ERROR_WIFI_FAIL 0
#define ERROR_BLYNK_FAIL 1
#define ERROR_TIME_FAIL 2
#define ERROR_MEMORY_FAIL 3
#define ERROR_BUTTON_FAIL 4
#define ERROR_CONFIG_FAIL 5

// Timer variables
unsigned long lastButtonCheckTime = 0;
unsigned long lastWifiStatusCheckTime = 0;
unsigned long lastBlynkRunTime = 0;
unsigned long lastTimeUpdateTime = 0;
unsigned long lastLEDUpdateTime = 0;
unsigned long lastErrorReportTime = 0;
unsigned long lastConfigSaveTime = 0;

// Bell state machine
enum BellState { BELL_IDLE, BELL_ON, BELL_OFF, BELL_COMPLETE };
BellState bellState = BELL_IDLE;
int bellCycleCount = 0;
unsigned long bellStateStartTime = 0;

// LED state machine
enum LEDState { LED_OFF, LED_SOLID, LED_FADING, LED_ERROR_BLINK, LED_CONFIG_MODE };
LEDState ledState = LED_OFF;
int ledBrightness = 0;
int ledFadeDirection = 1;
unsigned long lastLEDFadeTime = 0;
int errorBlinkCount = 0;
unsigned long lastErrorBlinkTime = 0;

// Timing constants
const unsigned long BELL_ON_DURATION = 3000;
const unsigned long BELL_OFF_DURATION = 500;
const unsigned long BELL_CYCLES = 2;
const unsigned long BUTTON_CHECK_INTERVAL = 50;
const unsigned long WIFI_CHECK_INTERVAL = 30000;
const unsigned long BLYNK_RUN_INTERVAL = 100;
const unsigned long TIME_UPDATE_INTERVAL = 1000;
const unsigned long LED_UPDATE_INTERVAL = 20;
const unsigned long DEBOUNCE_DELAY = 300;
const unsigned long ERROR_REPORT_INTERVAL = 60000;
const unsigned long CONFIG_SAVE_INTERVAL = 3600000; // 1 hour
const unsigned long MAX_WIFI_ATTEMPTS = 5;
const unsigned long WIFI_RECONNECT_INTERVAL = 60000;

// ===================== SIMPLIFIED CONFIGURATION =====================
// Using Preferences for storage (not encrypted, but better than EEPROM)
Preferences preferences;

// Configuration structure stored in NVS
struct ConfigData {
    char blynkToken[40];
    char schoolID[20];
    bool lampState;
    bool overrideState;
};

ConfigData config;

// ===================== FUNCTION DECLARATIONS =====================
void startBellRing();
void updateBellRing();
void updateLED();
void setLEDMode(LEDState mode);
void checkButtons();
void updateTime();
void checkBellSchedule();
void checkMissedRings(String currentTime);
String getFormattedTime();
void AutoLightControl(int hour, int minute);
bool isLightingTime(int hour, int minute);
void resetDailyStates();
void manageWiFiConnection();
void logError(int errorType);
void recoverFromFailure();
void safeDigitalWrite(int pin, bool state);
bool isWiFiCritical();
void setupLEDC();
bool loadConfig();
bool saveConfig();
void enterConfigMode();
bool checkConfigButton();

// ===================== CONFIGURATION MANAGEMENT =====================
bool loadConfig() {
    preferences.begin("bell-config", true); // Read-only mode
    
    // Try to read config
    size_t configSize = preferences.getBytes("config", &config, sizeof(ConfigData));
    
    if (configSize != sizeof(ConfigData)) {
        // First time or corrupted config
        Serial.println("No valid config found, using defaults");
        memset(&config, 0, sizeof(ConfigData));
        strcpy(config.schoolID, "SCHOOL_001");
        config.lampState = false;
        config.overrideState = false;
        
        preferences.end();
        return false;
    }
    
    preferences.end();
    
    // Apply loaded config
    lampState = config.lampState;
    manualLampOverride = config.overrideState;
    
    Serial.println("Config loaded:");
    Serial.println("School ID: " + String(config.schoolID));
    Serial.println("Blynk token length: " + String(strlen(config.blynkToken)));
    
    return true;
}

bool saveConfig() {
    // Update config structure with current state
    config.lampState = lampState;
    config.overrideState = manualLampOverride;
    
    preferences.begin("bell-config", false); // Read-write mode
    
    bool success = preferences.putBytes("config", &config, sizeof(ConfigData));
    
    preferences.end();
    
    if (success) {
        Serial.println("Config saved successfully");
    } else {
        logError(ERROR_CONFIG_FAIL);
        Serial.println("Failed to save config");
    }
    
    return success;
}

// ===================== CONFIGURATION MODE =====================
void enterConfigMode() {
    Serial.println("Entering WiFi configuration mode...");
    setLEDMode(LED_CONFIG_MODE);
    
    // Create WiFiManager
    WiFiManager wifiManager;
    
    // Set timeout (3 minutes)
    wifiManager.setConfigPortalTimeout(180);
    
    // Add custom parameters for Blynk and School ID
    WiFiManagerParameter custom_blynk_token("blynk", "Blynk Auth Token", 
                                           config.blynkToken, 40);
    WiFiManagerParameter custom_school_id("school", "School ID", 
                                         config.schoolID, 20);
    
    wifiManager.addParameter(&custom_blynk_token);
    wifiManager.addParameter(&custom_school_id);
    
    // Start configuration portal
    Serial.println("Starting configuration portal...");
    Serial.println("Connect to WiFi 'SchoolBell-AP' then go to 192.168.4.1");
    
    if (!wifiManager.startConfigPortal("SchoolBell-AP")) {
        Serial.println("Failed to configure or timeout");
        delay(3000);
        ESP.restart();
    }
    
    // Save the new configuration
    strncpy(config.blynkToken, custom_blynk_token.getValue(), sizeof(config.blynkToken)-1);
    strncpy(config.schoolID, custom_school_id.getValue(), sizeof(config.schoolID)-1);
    
    // WiFi credentials are automatically saved by WiFiManager
    
    if (saveConfig()) {
        Serial.println("Configuration saved successfully!");
        Serial.println("School ID: " + String(config.schoolID));
        Serial.println("WiFi: " + WiFi.SSID());
    }
    
    delay(2000);
    ESP.restart(); // Restart with new configuration
}

bool checkConfigButton() {
    static unsigned long lastCheck = 0;
    static bool lastState = HIGH;
    static unsigned long pressStart = 0;
    
    if (millis() - lastCheck < 50) return false;
    lastCheck = millis();
    
    bool currentState = digitalRead(configButton);
    
    if (currentState == LOW && lastState == HIGH) {
        pressStart = millis(); // Button just pressed
    }
    
    // Check if button held for 5+ seconds
    if (currentState == LOW && (millis() - pressStart > 5000)) {
        return true;
    }
    
    lastState = currentState;
    return false;
}

// ===================== ERROR HANDLING =====================
void logError(int errorType) {
    if (errorType >= 0 && errorType < 10) {
        errorCounters[errorType]++;
    }
}

void recoverFromFailure() {
    Serial.println("System recovery - restarting...");
    
    // Safe state
    safeDigitalWrite(lamp, HIGH);
    safeDigitalWrite(bell, HIGH);
    
    setLEDMode(LED_ERROR_BLINK);
    delay(1000);
    ESP.restart();
}

void safeDigitalWrite(int pin, bool state) {
    digitalWrite(pin, state ? HIGH : LOW);
}

// ===================== LED CONTROL =====================
void setupLEDC() {
    ledcSetup(LEDC_CHANNEL, LEDC_FREQUENCY, LEDC_RESOLUTION);
    ledcAttachPin(LED_BUILTIN, LEDC_CHANNEL);
    ledcWrite(LEDC_CHANNEL, 0);
    Serial.println("LEDC PWM initialized");
}

void updateLED() {
    unsigned long currentTime = millis();
    
    switch(ledState) {
        case LED_OFF:
            ledcWrite(LEDC_CHANNEL, 0);
            break;
            
        case LED_SOLID:
            ledcWrite(LEDC_CHANNEL, 255);
            break;
            
        case LED_FADING:
            if (currentTime - lastLEDFadeTime >= LED_UPDATE_INTERVAL) {
                lastLEDFadeTime = currentTime;
                
                ledBrightness += ledFadeDirection * 10;
                
                if (ledBrightness >= 255) {
                    ledBrightness = 255;
                    ledFadeDirection = -1;
                } else if (ledBrightness <= 0) {
                    ledBrightness = 0;
                    ledFadeDirection = 1;
                }
                
                ledcWrite(LEDC_CHANNEL, ledBrightness);
            }
            break;
            
        case LED_ERROR_BLINK:
            if (currentTime - lastErrorBlinkTime >= 200) {
                lastErrorBlinkTime = currentTime;
                errorBlinkCount++;
                
                ledcWrite(LEDC_CHANNEL, (errorBlinkCount % 2 == 0) ? 255 : 0);
                
                if (errorBlinkCount >= 20) {
                    setLEDMode(LED_SOLID);
                }
            }
            break;
            
        case LED_CONFIG_MODE:
            // Fast blinking (100ms) for config mode
            if (currentTime - lastErrorBlinkTime >= 100) {
                lastErrorBlinkTime = currentTime;
                ledcWrite(LEDC_CHANNEL, (millis() % 200 < 100) ? 255 : 0);
            }
            break;
    }
}

void setLEDMode(LEDState mode) {
    if (ledState != mode) {
        ledState = mode;
        ledBrightness = 0;
        ledFadeDirection = 1;
        errorBlinkCount = 0;
        
        switch(mode) {
            case LED_OFF:
                ledcWrite(LEDC_CHANNEL, 0);
                break;
            case LED_SOLID:
                ledcWrite(LEDC_CHANNEL, 255);
                break;
            case LED_FADING:
                ledBrightness = 0;
                ledFadeDirection = 1;
                break;
            case LED_ERROR_BLINK:
            case LED_CONFIG_MODE:
                errorBlinkCount = 0;
                break;
        }
    }
}

// ===================== BELL FUNCTIONS =====================
void startBellRing() {
    if (bellState == BELL_IDLE) {
        bellState = BELL_ON;
        bellCycleCount = 0;
        bellStateStartTime = millis();
        safeDigitalWrite(bell, LOW);
        Serial.println("Bell ringing started");
    }
}

void updateBellRing() {
    if (bellState == BELL_IDLE) return;
    
    unsigned long currentTime = millis();
    unsigned long elapsed = currentTime - bellStateStartTime;
    
    switch(bellState) {
        case BELL_ON:
            if (elapsed >= BELL_ON_DURATION) {
                bellState = BELL_OFF;
                bellStateStartTime = currentTime;
                safeDigitalWrite(bell, HIGH);
            }
            break;
            
        case BELL_OFF:
            if (elapsed >= BELL_OFF_DURATION) {
                bellCycleCount++;
                if (bellCycleCount >= BELL_CYCLES) {
                    bellState = BELL_COMPLETE;
                } else {
                    bellState = BELL_ON;
                    bellStateStartTime = currentTime;
                    safeDigitalWrite(bell, LOW);
                }
            }
            break;
            
        case BELL_COMPLETE:
            bellState = BELL_IDLE;
            safeDigitalWrite(bell, HIGH);
            Serial.println("Bell ringing completed");
            break;
    }
}

// ===================== WIFI MANAGEMENT =====================
void manageWiFiConnection() {
    static unsigned long lastWifiAttempt = 0;
    unsigned long currentTime = millis();
    
    if (currentTime - lastWifiAttempt < WIFI_RECONNECT_INTERVAL) {
        return;
    }
    
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi disconnected, attempting reconnect...");
        
        // WiFiManager automatically reconnects using saved credentials
        // We just need to trigger reconnection
        WiFi.reconnect();
        
        unsigned long connectStart = millis();
        while (millis() - connectStart < 10000) {
            if (WiFi.status() == WL_CONNECTED) {
                Serial.println("WiFi reconnected!");
                Serial.println("IP: " + WiFi.localIP().toString());
                connectionAttempts = 0;
                lastSuccessfulConnection = currentTime;
                
                // Reconfigure time
                configTime(UTC_OFFSET, UTC_OFFSET_DST, NTP_SERVER);
                break;
            }
            delay(100);
        }
        
        if (WiFi.status() != WL_CONNECTED) {
            connectionAttempts++;
            Serial.println("WiFi reconnect failed. Attempt: " + String(connectionAttempts));
            logError(ERROR_WIFI_FAIL);
        }
        
        lastWifiAttempt = currentTime;
    }
}

bool isWiFiCritical() {
    if (lastSuccessfulConnection == 0) return false;
    return (millis() - lastSuccessfulConnection > 300000); // 5 minutes
}

// ===================== TIME AND SCHEDULE FUNCTIONS =====================
String getFormattedTime() {
    struct tm timeinfo;
    if (getLocalTime(&timeinfo, 5000)) {
        char timeStr[6];
        strftime(timeStr, sizeof(timeStr), "%H:%M", &timeinfo);
        String currentTime = String(timeStr);
        currentDayOfWeek = timeinfo.tm_wday;
        lastKnownDayOfWeek = currentDayOfWeek;
        
        if (wasDisconnected) {
            checkMissedRings(currentTime);
        }
        
        lastKnownTime = currentTime;
        return currentTime;
    } else {
        logError(ERROR_TIME_FAIL);
        wasDisconnected = true;
        currentDayOfWeek = lastKnownDayOfWeek;
        return lastKnownTime;
    }
}

void updateTime() {
    String currentTime = getFormattedTime();
    int hour = currentTime.substring(0, 2).toInt();
    int minute = currentTime.substring(3, 5).toInt();
    
    // Automatic light control
    if (!manualLampOverride) {
        bool lightOn = isLightingTime(hour, minute);
        safeDigitalWrite(lamp, lightOn ? LOW : HIGH);
    }
    
    // Check bell schedule
    checkBellSchedule();
    
    // Daily reset at midnight
    if (currentTime == "00:00") {
        resetDailyStates();
    }
}

bool isWithinTolerance(String ringTime, String currentTime, int toleranceMinutes = 3) {
    int ringHour = ringTime.substring(0, 2).toInt();
    int ringMinute = ringTime.substring(3, 5).toInt();
    int currentHour = currentTime.substring(0, 2).toInt();
    int currentMinute = currentTime.substring(3, 5).toInt();
    
    int ringTotalMinutes = ringHour * 60 + ringMinute;
    int currentTotalMinutes = currentHour * 60 + currentMinute;
    
    return abs(currentTotalMinutes - ringTotalMinutes) <= toleranceMinutes;
}

bool isLightingTime(int hour, int minute) {
    int totalMinutes = hour * 60 + minute;
    LightingSchedule* schedule;
    int scheduleCount;
    
    if (currentDayOfWeek >= 1 && currentDayOfWeek <= 5) { // Weekdays
        schedule = WeekdayLights;
        scheduleCount = sizeof(WeekdayLights) / sizeof(WeekdayLights[0]);
    } else { // Weekends
        schedule = WeekendLights;
        scheduleCount = sizeof(WeekendLights) / sizeof(WeekendLights[0]);
    }
    
    for (int i = 0; i < scheduleCount; i++) {
        if (!schedule[i].active) continue;
        
        int startMinutes = schedule[i].startHour * 60 + schedule[i].startMinute;
        int endMinutes = schedule[i].endHour * 60 + schedule[i].endMinute;
        
        if (totalMinutes >= startMinutes && totalMinutes <= endMinutes) {
            return true;
        }
    }
    
    return false;
}

void checkBellSchedule() {
    String currentTime = getFormattedTime();
    
    // Weekday schedule
    if (currentDayOfWeek >= 1 && currentDayOfWeek <= 5) {
        for (int i = 0; i < sizeof(WeekdayRingTime) / sizeof(WeekdayRingTime[0]); i++) {
            if (isWithinTolerance(WeekdayRingTime[i], currentTime, 3) && !hasRungWeekday[i]) {
                Serial.println("Weekday ring: " + WeekdayRingTime[i]);
                startBellRing();
                hasRungWeekday[i] = true;
                if (strlen(config.blynkToken) > 0 && Blynk.connected()) {
                    Blynk.virtualWrite(V2, "Weekday bell: " + WeekdayRingTime[i]);
                }
            }
        }
    }
    // Weekend schedule
    else if (currentDayOfWeek == 0 || currentDayOfWeek == 6) {
        for (int i = 0; i < sizeof(WeekendRingTime) / sizeof(WeekendRingTime[0]); i++) {
            if (isWithinTolerance(WeekendRingTime[i], currentTime, 3) && !hasRungWeekend[i]) {
                Serial.println("Weekend ring: " + WeekendRingTime[i]);
                startBellRing();
                hasRungWeekend[i] = true;
                if (strlen(config.blynkToken) > 0 && Blynk.connected()) {
                    Blynk.virtualWrite(V2, "Weekend bell: " + WeekendRingTime[i]);
                }
            }
        }
    }
}

void checkMissedRings(String currentTime) {
    if (!wasDisconnected) return;
    Serial.println("Checking for missed rings...");
    checkBellSchedule();
    wasDisconnected = false;
}

// ===================== BUTTON HANDLING =====================
void checkButtons() {
    static unsigned long lastLampDebounceTime = 0;
    static unsigned long lastBellDebounceTime = 0;
    unsigned long currentTime = millis();
    
    // Check config button first
    if (checkConfigButton()) {
        enterConfigMode();
        return;
    }
    
    // Lamp button
    bool currentLampButton = digitalRead(lampButton);
    if (currentLampButton == LOW && lastLampButtonState == HIGH) {
        if (currentTime - lastLampDebounceTime >= DEBOUNCE_DELAY) {
            lampState = !lampState;
            manualLampOverride = true;
            safeDigitalWrite(lamp, lampState ? LOW : HIGH);
            
            saveConfig(); // Save state
            
            if (strlen(config.blynkToken) > 0 && Blynk.connected()) {
                Blynk.virtualWrite(V0, lampState);
            }
            
            Serial.println("Manual lamp: " + String(lampState ? "ON" : "OFF"));
            lastLampDebounceTime = currentTime;
        }
    }
    lastLampButtonState = currentLampButton;
    
    // Bell button
    bool currentBellButton = digitalRead(bellButton);
    if (currentBellButton == LOW && lastBellButtonState == HIGH) {
        if (currentTime - lastBellDebounceTime >= DEBOUNCE_DELAY) {
            startBellRing();
            
            if (strlen(config.blynkToken) > 0 && Blynk.connected()) {
                Blynk.virtualWrite(V1, 1);
                delay(100);
                Blynk.virtualWrite(V1, 0);
            }
            
            Serial.println("Manual bell trigger");
            lastBellDebounceTime = currentTime;
        }
    }
    lastBellButtonState = currentBellButton;
}

void resetDailyStates() {
    memset(hasRungWeekday, false, sizeof(hasRungWeekday));
    memset(hasRungWeekend, false, sizeof(hasRungWeekend));
    manualLampOverride = false;
    Serial.println("New day: Reset all states");
    saveConfig();
}

// ===================== BLYNK HANDLERS =====================
BLYNK_WRITE(V0) { // Lamp control
    lampState = param.asInt();
    manualLampOverride = true;
    safeDigitalWrite(lamp, lampState ? LOW : HIGH);
    saveConfig();
    Serial.print("Lamp via Blynk: ");
    Serial.println(lampState ? "ON" : "OFF");
}

BLYNK_WRITE(V1) { // Manual bell trigger
    if (param.asInt() == 1) {
        startBellRing();
        Serial.println("Manual bell via Blynk");
    }
}

BLYNK_WRITE(V8) { // Reset manual override
    if (param.asInt() == 1) {
        manualLampOverride = false;
        Blynk.virtualWrite(V8, 0); // Reset button
        saveConfig();
        Serial.println("Manual override reset");
    }
}

BLYNK_WRITE(V9) { // System status report
    if (param.asInt() == 1) {
        String status = "School: " + String(config.schoolID) + "\n";
        status += "WiFi: " + String(WiFi.status() == WL_CONNECTED ? "Connected" : "Disconnected") + "\n";
        if (WiFi.status() == WL_CONNECTED) {
            status += "IP: " + WiFi.localIP().toString() + "\n";
        }
        status += "Lamp: " + String(lampState ? "ON" : "OFF") + "\n";
        status += "Override: " + String(manualLampOverride ? "Yes" : "No") + "\n";
        status += "Time: " + getFormattedTime() + "\n";
        status += "Uptime: " + String(millis() / 1000) + "s";
        
        Blynk.virtualWrite(V9, status);
        Blynk.virtualWrite(V9, 0); // Reset button
    }
}

// ===================== SETUP =====================
void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("\n=== School Bell System ===");
    Serial.println("Version: 2.1 - Secure Configuration");
    
    // Initialize hardware watchdog (10 second timeout)
    esp_task_wdt_init(10, true);
    esp_task_wdt_add(NULL);
    
    // Initialize pins
    pinMode(lamp, OUTPUT);
    pinMode(bell, OUTPUT);
    pinMode(lampButton, INPUT_PULLUP);
    pinMode(bellButton, INPUT_PULLUP);
    pinMode(configButton, INPUT_PULLUP);
    
    // Initialize LEDC
    setupLEDC();
    
    // Load configuration
    if (!loadConfig()) {
        Serial.println("First boot or invalid config");
        setLEDMode(LED_CONFIG_MODE);
        enterConfigMode(); // Will restart after config
    }
    
    // Set initial hardware states
    safeDigitalWrite(lamp, lampState ? LOW : HIGH);
    safeDigitalWrite(bell, HIGH); // Bell off
    
    // Initial LED state
    setLEDMode(LED_FADING);
    
    // Auto-connect to WiFi (WiFiManager handles credentials)
    WiFi.mode(WIFI_STA);
    
    // Configure time
    configTime(UTC_OFFSET, UTC_OFFSET_DST, NTP_SERVER);
    
    // Configure Blynk if token exists
    if (strlen(config.blynkToken) > 10) { // Token should be > 10 chars
        Blynk.config(config.blynkToken);
        Serial.println("Blynk configured");
    }
    
    Serial.println("Setup complete. Starting main loop...");
}

// ===================== MAIN LOOP =====================
void loop() {
    // Reset watchdog timer
    esp_task_wdt_reset();
    
    unsigned long currentMillis = millis();
    
    // Update LED based on connection state
    if (WiFi.status() == WL_CONNECTED) {
        if (strlen(config.blynkToken) > 10 && Blynk.connected()) {
            setLEDMode(LED_FADING);
        } else {
            setLEDMode(LED_SOLID);
        }
        lastSuccessfulConnection = currentMillis;
    } else {
        if (isWiFiCritical()) {
            setLEDMode(LED_ERROR_BLINK);
        } else {
            setLEDMode(LED_SOLID);
        }
    }
    
    updateLED();
    
    // Manage WiFi connection
    if (currentMillis - lastWifiStatusCheckTime >= WIFI_CHECK_INTERVAL) {
        lastWifiStatusCheckTime = currentMillis;
        manageWiFiConnection();
    }
    
    // Run Blynk if configured and connected
    if (WiFi.status() == WL_CONNECTED && strlen(config.blynkToken) > 10) {
        if (currentMillis - lastBlynkRunTime >= BLYNK_RUN_INTERVAL) {
            lastBlynkRunTime = currentMillis;
            Blynk.run();
        }
    }
    
    // Update time and schedules
    if (currentMillis - lastTimeUpdateTime >= TIME_UPDATE_INTERVAL) {
        lastTimeUpdateTime = currentMillis;
        updateTime();
    }
    
    // Check buttons
    if (currentMillis - lastButtonCheckTime >= BUTTON_CHECK_INTERVAL) {
        lastButtonCheckTime = currentMillis;
        checkButtons();
    }
    
    // Update bell state machine
    updateBellRing();
    
    // Periodic config save
    if (currentMillis - lastConfigSaveTime >= CONFIG_SAVE_INTERVAL) {
        lastConfigSaveTime = currentMillis;
        saveConfig();
    }
    
    // Small delay
    delay(1);
}