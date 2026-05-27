#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27,16,2);
#include <DHT.h>
#define DHTPIN 2
#define DHTTYPE DHT22
DHT dht(DHTPIN,DHTTYPE);
int relay=8;
void setup() {
  pinMode(relay,OUTPUT);
  lcd.init();
  lcd.backlight();
  dht.begin();

  

}

void loop() {
  float temp=dht.readTemperature();
  lcd.setCursor(0,0);
  lcd.print("TEMP:");
  lcd.print(temp);
 lcd.print((char)223);
    lcd.print("C");

  if(temp>30){
    lcd.setCursor(0,1);
    digitalWrite(relay,HIGH);
    lcd.print("FAN:ON");
  }
  
else{
  lcd.setCursor(0,1);
    digitalWrite(relay,LOW);
    lcd.print("FAN:OFF");
   

}
delay(2000);
lcd.clear();
}
