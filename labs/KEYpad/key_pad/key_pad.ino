#include <LiquidCrystal_I2C.h>
#include <Servo.h>
#include <Keypad.h>

LiquidCrystal_I2C lcd(0x27,16,2);

Servo door;

int buzzer = 11;

const byte ROWS = 4;
const byte COLS = 4;

String password = "1234";
String input = "";

char hexaKeys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};


byte rowPins[ROWS] = {2,3,4,5};
byte colPins[COLS] = {6,7,8,9};


Keypad customKeypad = Keypad(makeKeymap(hexaKeys), rowPins, colPins, ROWS, COLS);

void setup() {

  Serial.begin(9600);

  pinMode(buzzer, OUTPUT);

  lcd.init();
  lcd.backlight();

  
  door.attach(12);
  door.write(20);   

  lcd.setCursor(0,0);
  lcd.print("ENTER PASSWORD");

  delay(2000);

  lcd.clear();
}

void loop() {

  char customKey = customKeypad.getKey();

  if(customKey){

  
    input += customKey;

    lcd.clear();

    lcd.setCursor(0,0);
    lcd.print("PASSWORD:");

    lcd.setCursor(9,0);
    lcd.print(input);

    Serial.println(input);
  }

  if(input.length() == 4){


    if(input == password){

      lcd.clear();

      lcd.setCursor(0,0);
      lcd.print("ACCESS GRANTED");

      digitalWrite(buzzer, LOW);

      
      door.write(120);

      delay(3000);

      door.write(20);
    }

  
    else{

      lcd.clear();

      lcd.setCursor(0,0);
      lcd.print("ACCESS DENIED");

      // 
      digitalWrite(buzzer, HIGH);

      delay(1000);

      digitalWrite(buzzer, LOW);
    }

    input = "";

    delay(2000);


    lcd.clear();

    lcd.setCursor(0,0);
    lcd.print("ENTER PASSWORD");
  }
}