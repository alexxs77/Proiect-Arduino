#include <LiquidCrystal.h>
#include <IRremote.h>
#include <Stepper.h>
#include <DHT.h>
#include <Wire.h>

LiquidCrystal lcd(7, 8, 9, 10, 6, 12);
const int stepsPerRevolution = 500;
int receiver = 11, x = 24, ok = 0, i, h;
Stepper myStepper(stepsPerRevolution, 13, A1, A0, A2);

#define DHT11PIN 2
#define DHTTYPE DHT22
DHT dht(DHT11PIN, DHTTYPE);

IRrecv irrecv(receiver);    
decode_results results;
unsigned long timpDisplay = 0;

// Pinii 3, 4, 5 apartin de PORTD (PD3, PD4, PD5)
#define ENABLE 5
#define DIRA 3
#define DIRB 4
int directieMotor = 0;
double kp = 40.0;

void telecomanda() {
  if (irrecv.decode(&results)) {
    switch(results.value) {
      case 0xFFE01F: jos(); directieMotor = 0;        break;                                  
      case 0xFF906F: sus(); directieMotor = 0;        break; 
      case 0xFF30CF: modmanual(); directieMotor = 0;  break; 
      case 0xFF18E7: modautomat(); directieMotor = 0; break; 
      case 0xFF22DD: 
        if(ok == 0) {
          directieMotor = -1; 
          myStepper.step(-30); 
        }
        break;
      case 0xFFC23D:
        if(ok == 0) {
          directieMotor = 1; 
          myStepper.step(30); 
        }
        break;
      case 0xFFFFFFFF: 
        if(ok == 0) {
          if(directieMotor == 1) myStepper.step(30);
          else if(directieMotor == -1) myStepper.step(-30);
        }
        break;
      default: 
        Serial.println(" other button   ");
    }
    delay(10);
    irrecv.resume();
  }
}

void verificaretemperatura() { 
  float citireT = dht.readTemperature();
  
  if (!isnan(citireT)) {
    double eroare = citireT - (float)x; 

    if (eroare > 0) {
      double output = 100 + (kp * eroare);
      int vitezaPWM = (int)output;
      if (vitezaPWM > 255) vitezaPWM = 255; 
      porniremotor(vitezaPWM); 
    } else {
      opriremotor();
    }
  } 
}

void jos() {
  x--; 
  lcd.clear();                                          
  lcd.print("Temperatura set:");
  lcd.setCursor(4, 1);
  lcd.print(x);
  lcd.setCursor(6, 1);
  lcd.print("*C");
  delay(1500);
  lcd.clear();
}

void sus() {
  x++; 
  lcd.clear();                                              
  lcd.setCursor(0, 0);
  lcd.print("Temperatura set:");
  lcd.setCursor(4, 1);
  lcd.print(x);
  lcd.setCursor(6, 1);
  lcd.print("*C");
  delay(1500);
  lcd.clear();
}

void modmanual() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Modul selectat:");
  lcd.setCursor(3, 1);
  lcd.print("manual");
  delay(1500);  
  lcd.clear();
  ok = 0;
}    

void modautomat() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Modul selectat:");
  lcd.setCursor(3, 1);
  lcd.print("automat");  
  delay(1500);
  lcd.clear();
  ok = 1;  
}

void afisaretemperatura() {
  float citireH = dht.readHumidity();
  float citireT = dht.readTemperature();

  if (!isnan(citireH)) {
    h = (int)citireH; 
    Wire.beginTransmission(9);
    Wire.write(h);
    Wire.endTransmission();
  }

  lcd.setCursor(0, 0);
  lcd.print("Temperatura este");
  
  if (!isnan(citireT)) {
    lcd.setCursor(4, 1);
    lcd.print(citireT, 2); 
  }
  
  lcd.setCursor(9, 1);
  lcd.print("*C");                          
}

void porniremotor(int viteza) {
  analogWrite(ENABLE, viteza); 
  PORTD |= (1 << PD3);   
  PORTD &= ~(1 << PD4);  
}

void opriremotor() {
  analogWrite(ENABLE, 0); 
  PORTD &= ~(1 << PD3);  
  PORTD &= ~(1 << PD4);  
}

void setup() {
  Serial.begin(9600);
  dht.begin();
  DDRD |= (1 << DDD5) | (1 << DDD3) | (1 << DDD4);
  myStepper.setSpeed(30);
  lcd.begin(16, 2);
  irrecv.enableIRIn();
  Wire.begin(); 
}

void loop() {
  telecomanda(); 

  if (millis() - timpDisplay >= 2000) {
    afisaretemperatura();
    timpDisplay = millis();
  }

  if(ok == 1) { // Mod automat
    verificaretemperatura();
    
    if(ok == 1) {
      myStepper.step(stepsPerRevolution);
    }
    
    telecomanda();
    verificaretemperatura();
    
    if(ok == 1) {
      myStepper.step(-stepsPerRevolution);
    }
  } 

  verificaretemperatura();
  delay(10);
}