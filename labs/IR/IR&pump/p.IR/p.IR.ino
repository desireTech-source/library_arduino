#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27,16,2); 

int IR=2;
int pump=8;

void setup(){

pinMode(pump,OUTPUT);
pinMode(IR,INPUT);
digitalWrite(pump,HIGH); 


lcd.init();
lcd.backlight();

}
void loop(){

int value=digitalRead(IR);
if(value==LOW){
digitalWrite(pump,LOW);//couse relay is activery low
lcd.setCursor(0,0);
lcd.print("HANDWASH: ON    ");

}
else{
  digitalWrite(pump,HIGH);
lcd.setCursor(0,0);
lcd.print("HANDWASH: OFF    ");


}
delay(300);
}