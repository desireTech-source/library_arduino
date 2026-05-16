#include <DHT.h>
#define DHTPIN 2
#define DHTTYPE DHT11
DHT dht (DHTPIN,DHTTYPE);

int ledpin=7;

void setup() {
pinMode(ledpin, OUTPUT);
Serial.begin(9600);
dht.begin();
Serial.print("start...");
Serial.println();

}

void loop() {

  float temp= dht.readTemperature();


  if(temp>30){
    digitalWrite(ledpin,HIGH);
     Serial.print("LED ON");

    Serial.print("TEMP:");
    Serial.print(temp);
    Serial.print("C");
    
  }

  else{
     digitalWrite(ledpin,LOW);
     Serial.print("LED OFF");

    Serial.print("TEMP:");
    Serial.print(temp);
    Serial.print("C");


  }
  delay(2000);
}


