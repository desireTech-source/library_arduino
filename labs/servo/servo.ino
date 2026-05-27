#include <Servo.h>
#include <LiquidCrystal_I2C.h>

Servo gate;

LiquidCrystal_I2C lcd(0x27,16,2);

int irSensor =10;

void setup()
{
  pinMode(irSensor, INPUT);

  gate.attach(9);

  lcd.init();
  lcd.backlight();

  gate.write(0);

  lcd.setCursor(0,0);
  lcd.print("GATE OFF");
}

void loop()
{
  int sensorValue = digitalRead(irSensor);

  if(sensorValue == LOW)
  {
    gate.write(90);

    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("GATE ON");
  }
  else
  {
    gate.write(60);

    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("GATE OFF");
  }

  delay(500);
}