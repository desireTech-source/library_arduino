
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27,16,2);

int ldr = A0;
int lamp = 8;
int value = 0;

void setup() {
  lcd.init();
  lcd.backlight();
  pinMode(lamp, OUTPUT);
   digitalWrite(lamp, HIGH);
}

void loop() {
  value = analogRead(ldr);
   //value = digitalRead(ldr);
  int valu=map(value, 0,1023,0,100);
  lcd.setCursor(0,0);
  lcd.print("value:");
  lcd.print(valuE);
  
  if(value<50){
    digitalWrite(lamp, LOW);
    lcd.setCursor(0,1);
    lcd.print("Lamp ON ");
  } else {
    digitalWrite(lamp, HIGH);
    lcd.setCursor(0,1);
    lcd.print("Lamp OFF");
  }

  delay(500);
}

