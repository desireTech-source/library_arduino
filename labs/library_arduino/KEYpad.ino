#include <LiquidCrystal_I2C.h>
#include<Keypad.h>
LiquidCrystal_I2C lcd(0x27,16,2); 
int lamp=11; 
String password1="1234";
String password2="4321";
String input="";
const byte ROWS=4;
const byte COLS=4;
char key [ROWS][COLS]={
{'1','2','3','A'},
{'4','5','6','B'},
{'7','8','9','C'},
{'*','0','#','D'}

};
byte rowpin[ROWS]={2,3,4,5,};
byte colpin[COLS]={6,7,8,9,};
Keypad eli=Keypad(makeKeymap(key),rowpin,colpin,ROWS,COLS);
void setup()
{ 
   pinMode(lamp,OUTPUT);
   //digitalWrite(lamp, HIGH);
  lcd.init();                   
  lcd.backlight();
  Serial.begin(9600);
    digitalWrite(lamp,HIGH);
  Serial.println("doorcontrol");
}

void loop(){
  
  char keys=eli.getKey();
  if(keys){
    Serial.println(keys);
    lcd.setCursor(0,1);
    lcd.print(keys);
  input+=keys;
  if(input.length()==4){ 
  if(input==password1){
    lcd.setCursor(0,0);
  lcd.print("light on");
  digitalWrite(lamp,LOW);
    
}else if (input==password2) {
  lcd.setCursor(0,0);
  lcd.print("light off");
  digitalWrite(lamp,HIGH);

}else{

    lcd.setCursor(0,0);
  lcd.print("wrong password");
  
}
input="";

delay(2000);

}

  }

} 