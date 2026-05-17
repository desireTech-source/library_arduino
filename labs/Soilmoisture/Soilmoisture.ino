#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C  lcd(0x27,16,2);

int soilmosture=A0;
int relay=2;


void setup() {
  pinMode(relay,OUTPUT);
  pinMode(A0,INPUT);
  lcd.init();
  lcd.backlight();
  Serial.begin(9600);


}

void loop() {
  int value=analogRead(A0);
int valu=map(value,0,1023,0,100);

 lcd.setCursor(0,0);
  lcd.print("value:");
  lcd.print(valu);

  lcd.setCursor(0,1);
  if(valu>40){
    digitalWrite(relay,HIGH);
    lcd.setCursor(0,1);
    lcd.print("Soil Dry");

    delay(300);
  } else {
    digitalWrite(relay,LOW);
    lcd.setCursor(0,1);
    lcd.print("Soil Wet");
    delay(300);
  }
delay(300);

}
