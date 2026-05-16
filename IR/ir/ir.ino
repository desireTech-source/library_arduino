#include<LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27,16,2);

int IR1=2;
int IR2=3;
int buzzer=8;

int countMax=5;
int car=0;

void setup(){
pinMode(IR1, INPUT);
pinMode(IR2, INPUT);
pinMode(buzzer,OUTPUT);
 lcd.init();
 lcd.backlight();

}
void loop(){
lcd.setCursor(0,0);
 lcd.print("spots avai:");
 lcd.print(car);
 lcd.print("");

  if(digitalRead(IR1)==LOW){
  if(car<countMax){
    car++;
    
    lcd.setCursor(0,1);
    lcd.print("car entry");

  }
}else if (car==countMax) {


    lcd.setCursor(0,1);
      lcd.print("PARKING FULL");

      digitalWrite(buzzer, HIGH);
      delay(500);
      digitalWrite(buzzer, LOW);
}
delay(500);

if(digitalRead(IR2)==LOW){
if(car>0){
car--;

    lcd.setCursor(0,1);
    lcd.print("car exit");


}

}
delay(500);

}
