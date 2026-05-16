bool anticlockwise=false;
bool clockwise=false;
bool blink=false;

int button1=6;
int button2=7;
int button3=8;

int led1=3;
int led2=4;
int led3=5;


void setup() {
  pinMode (button1,INPUT_PULLUP);
  pinMode (button2,INPUT_PULLUP);
  pinMode (button3,INPUT_PULLUP);

  pinMode (led1,OUTPUT);
  pinMode (led1,OUTPUT);
  pinMode (led1,OUTPUT);

}

void loop() {
  if (digitalRead(button1)==0||clockwise){
clockwise=true;
anticlockwise=false;
blink=false;


if(clockwise){
digitalWrite(led1,HIGH);
delay(500);
digitalWrite(led1,LOW);
digitalWrite(led2,HIGH);
delay(500);
digitalWrite(led2,LOW);
digitalWrite(led3,HIGH);
delay(500);
digitalWrite(led3,LOW);
}
}

if(digitalRead(button2)==0||anticlockwise){
  clockwise=false;
  anticlockwise=true;
  blink=false;


  if(anticlockwise){
    digitalWrite(led3,HIGH);
    delay(500);
    digitalWrite(led3,LOW);
     digitalWrite(led2,HIGH);
    delay(500);
    digitalWrite(led2,LOW);
     digitalWrite(led1,HIGH);
    delay(500);
    digitalWrite(led1,LOW);
  }
}

if(digitalRead(button3)==0||blink){
  clockwise=false;
  anticlockwise =false;
  blink=true;

if(blink){
digitalWrite(led1, HIGH);
digitalWrite(led2, HIGH);
digitalWrite(led3, HIGH);
delay(500);
digitalWrite(led1, LOW);
digitalWrite(led2, LOW);
digitalWrite(led3, LOW);
delay(500);


}

}

  

}
