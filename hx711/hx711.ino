#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "HX711.h"

LiquidCrystal_I2C lcd(0x27,16,2);

HX711 scale;

#define DT 3
#define SCK 2
int buzzer=8;

void setup() {
pinMode(buzzer,OUTPUT);
  lcd.init();
  lcd.backlight();
Serial.begin(9600);
  scale.begin(DT, SCK);

  
  scale.set_scale(2280.f);

  scale.tare();

  lcd.setCursor(0,0);
  lcd.print("WEIGHT SYSTEM");
  delay(2000);
  lcd.clear();
}

void loop() {

  float weight = scale.get_units();
Serial.println(weight);
  lcd.setCursor(0,0);
  lcd.print("Weight: ");
  lcd.print(weight);
  lcd.print("kg ");

  lcd.setCursor(0,1);

  if(weight >5) {
    digitalWrite(buzzer,HIGH);
    lcd.print("EXIST");
  }
  else {
    digitalWrite(buzzer,LOW);
    lcd.print("NOT EXIST  ");
  }

  delay(1000);
}