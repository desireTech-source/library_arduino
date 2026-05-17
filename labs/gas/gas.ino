#include<LiquidCrystal_I2C.h>
#include<Servo.h>
LiquidCrystal_I2C lcd(0X27,16,2);

int threshold=50;
int gassensor=A0;
int buzzer=8;
//added something for git

void setup(){

pinMode(gassensor,INPUT);
pinMode(buzzer,OUTPUT);

lcd.init();
lcd.backlight();
Serial.begin(9600);

}

void loop(){

  int value=analogRead(gassensor);
  int value_level=map(value,0,1023,100,0);
Serial.println(value_level);

  if(value_level>threshold){

    digitalWrite(buzzer,HIGH);
    lcd.setCursor(0,0);
    lcd.print("HIGH FUME:");
    lcd.print(value_level);
    lcd.print("%");
    
    
  }

  else{
digitalWrite(buzzer,LOW);
    digitalWrite(gassensor,LOW);
    lcd.setCursor(0,0);
    lcd.print("Fume Level sf:");
    lcd.print(value_level);
    lcd.print("%");
    delay(1000);
    lcd.clear();
  
  

  }
  delay(500);
}

