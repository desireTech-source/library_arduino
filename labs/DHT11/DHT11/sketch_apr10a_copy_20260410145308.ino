#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// ===== LCD =====
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ===== DHT11 =====
#define DHTPIN 7        // Data pin connected to Arduino
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// ===== Other Components =====
int redLed = 8;
int buzzer = 9;



// ===== Temperature Limits =====
const float HIGH_TEMP = 28;
const float LOW_TEMP = 26;

void setup() {
  pinMode(redLed, OUTPUT);
  pinMode(buzzer, OUTPUT);

  lcd.init();
  lcd.backlight();

  dht.begin();

  lcd.setCursor(0, 0);
  lcd.print("TEMP SYSTEM");

  Serial.begin(9600);
  delay(2000);
}

void loop() {
  float tempC = dht.readTemperature();

  // Check if reading failed
  if (isnan(tempC)) {
    lcd.setCursor(0, 0);
    lcd.print("Sensor Error   ");
    lcd.setCursor(0, 1);
    lcd.print("Check DHT11!   ");
    return;
  }

  Serial.print("Temperature: ");
  Serial.println(tempC);

  // ===== Display =====
  lcd.setCursor(0, 0);
  lcd.print("Temp: ");
  lcd.print(tempC);
  lcd.print((char)223);
  lcd.print("C   ");

  lcd.setCursor(0, 1);

  // ===== Conditions =====
  if (tempC > HIGH_TEMP) {
    digitalWrite(redLed, HIGH);

    // Fast beep
    
    digitalWrite(buzzer, LOW);
    

    lcd.print("HIGH TEMP!     ");
  }
  else if (tempC < LOW_TEMP) {
    digitalWrite(redLed, LOW);

    digitalWrite(buzzer, HIGH);

    lcd.print("LOW TEMP!      ");
  }
  else {
    digitalWrite(redLed, LOW);
    digitalWrite(buzzer, LOW);

    lcd.print("NORMAL         ");
  }

  delay(1000);
}