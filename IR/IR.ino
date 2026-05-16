#include <LiquidCrystal_I2C.h>


#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

int entrySensor = 2;
int exitSensor = 3;
int buzzer = 8;

int totalSpot = 5;
int cars = 0;

void setup() {

  pinMode(entrySensor, INPUT);
  pinMode(exitSensor, INPUT);
  pinMode(buzzer, OUTPUT);

  lcd.init();
  lcd.backlight();

}

void loop() {

  if (digitalRead(entrySensor) == LOW) {

    if (cars < totalSpot) {

      cars++;

      lcd.setCursor(0,1);
      lcd.print("Car Entered");

    } 
    else {

      lcd.setCursor(0,1);
      lcd.print("PARKING FULL");

      digitalWrite(buzzer, HIGH);
      delay(2000);
      digitalWrite(buzzer, LOW);
    }

    delay(1000);
  }

  
  if (digitalRead(exitSensor) == LOW) {

    if (cars > 0) {

      cars--;

      lcd.setCursor(0,1);
      lcd.print("Car Exited");
    }

    delay(1000);
  }


  lcd.setCursor(0,0);
  lcd.print("avail spot:");
  lcd.print(totalSpot - cars);
  lcd.print(" ");
}