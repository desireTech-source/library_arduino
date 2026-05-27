#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27,16,2);
int ir1=8;
int ir2=9;
int buzzer=10;
int cars=0;
int maxcount=5;

void setup() {
  pinMode(ir1,INPUT);
  pinMode(ir2,INPUT);
  pinMode(buzzer,OUTPUT);
  lcd.init();
  lcd.backlight();
  lcd.print("SMART PARKING..");
  delay(2000);
  lcd.clear();

  

}

void loop() {
  int entry=digitalRead(ir1);
  int exit=digitalRead(ir2);


  if(entry == LOW && cars< maxcount ){
    cars++;

  }
  if(exit == LOW && cars>0 ){
    cars--;
   
  }
lcd.setCursor(0,1);
lcd.print("COUNT:");
lcd.print(cars);


 lcd.setCursor(0,0);
lcd.print("AVAILABLE SPOT:");
lcd.print(maxcount-cars);

  if(cars>=maxcount){
    lcd.clear();
    
    digitalWrite(buzzer,HIGH);
    lcd.setCursor(0,0);
    lcd.print("SPOT FULL");
    

  }
  else{
    
    digitalWrite(buzzer,LOW);

  }
  delay(300);
  lcd.clear();
}
