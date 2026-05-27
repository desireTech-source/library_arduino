#include<LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27,16,2);
#include<Servo.h>
#include <Keypad.h>

Servo door;
int buzzer=11;
const byte ROWS = 4; 
const byte COLS = 4;
String password="1234";
String input="";

char hexaKeys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};
byte rowPins[ROWS] = {2, 3, 4, 5}; 
byte colPins[COLS] = {6, 7, 8, 9}; 


Keypad customKeypad = Keypad( makeKeymap(hexaKeys), rowPins, colPins, ROWS, COLS); 

void setup(){

pinMode(buzzer,OUTPUT);
door.write(0);
lcd.init();
door.attach(12);
lcd.backlight();
lcd.setCursor(0,0);
   lcd.print("ENTER PASSWORD");
   delay(2000);
lcd.clear();

  

}
  
void loop(){
 
   
char customKey = customKeypad.getKey();
  
  if (customKey){
    
    Serial.print(customKey);
    lcd.setCursor(0,0);
    lcd.print("PASSWORD:****");
    
    //lcd.print(customKey);
  
// lcd.setCursor(0,0);
    //lcd.print("PASSWORD:");
    input+=customKey;
  }
    if(input.length()==4){
if(input==password){
  
  door.write(120);
  digitalWrite(buzzer,LOW);
  lcd.setCursor(0,1);
    lcd.print("access granted           ");
    delay(3000);
    //lcd.clear();
    door.write(20);
    //lcd.setCursor(0,1);
    // lcd.print("access denied          ");
     

}
else{

   lcd.setCursor(0,0);
    lcd.print("PASSWORD:****");
  digitalWrite(buzzer,HIGH);
  delay(1000);
  digitalWrite(buzzer,LOW);
  lcd.setCursor(0,1);
  lcd.print("access denied             ");
}

input="";

delay(2000);


  }
}
