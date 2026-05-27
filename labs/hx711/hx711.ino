#include <LiquidCrystal_I2C.h>
#include <HX711.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);
HX711 myscale;

int dt = 7;
int sck = 8;
int buzzer = 9;

float calibration_factor = 750.0;

void setup() {

  lcd.init();
  lcd.backlight();

  Serial.begin(9600);

  pinMode(buzzer, OUTPUT);

  myscale.begin(dt, sck);
  myscale.set_scale(calibration_factor);
  myscale.tare();

  lcd.setCursor(0, 0);
  lcd.print("WEIGHT SYSTEM");

  Serial.println("WEIGHT SYSTEM");

  delay(2000);
  lcd.clear();
}

void loop() {

  float weight = myscale.get_units();
  float kg = weight / 1000.0;//for change in kilogram

  lcd.setCursor(0, 0);
  lcd.print("Weight: ");
  lcd.print(kg, 2);
  lcd.print("kg   ");

  Serial.print("Weight: ");
  Serial.print(kg, 2);
  Serial.println(" kg");

  if (kg > 10) {

    digitalWrite(buzzer, HIGH);

    lcd.setCursor(0, 1);
    lcd.print("ACCESS DENIED ");

    Serial.println("ACCESS DENIED");
  }
  else {

    digitalWrite(buzzer, LOW);

    lcd.setCursor(0, 1);
    lcd.print("ACCESS GRANTED");

    Serial.println("ACCESS GRANTED");
  }

  delay(500);
}