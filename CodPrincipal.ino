// ok = 0 -> mod manual
// ok = 1 -> mod automat

#include <LiquidCrystal.h>
#include <IRremote.h>
#include <Stepper.h>
#include <DHT.h>
#include <Wire.h>
#include <EEPROM.h>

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

#define ENABLE 5
int directieMotor = 0;
int sistemPornit = 0;

double kp = 40.0;
double ki = 2.0;
double kd = 5.0;
double eroareAnterioara = 0;
double integrala = 0;
unsigned long timpPID = 0;

const int adresaTempEEPROM = 0;

void telecomanda() {
  if (irrecv.decode(&results)) {
    switch(results.value) {
      case 0xFFA25D: 
        sistemPornit = 1 - sistemPornit; 
        if (sistemPornit == 0) {
          opriremotor(); 
          integrala = 0;
          eroareAnterioara = 0;
          lcd.clear();
          lcd.noDisplay();       
          PORTC &= ~(1 << PC3);
          
          Wire.beginTransmission(9);
          Wire.write(255);
          Wire.endTransmission();
        } else {
          lcd.display();         
          PORTC |= (1 << PC3);
          lcd.clear();
          lcd.setCursor(0,0);
          lcd.print("Pornire sistem");
          delay(1500);
          lcd.setCursor(15,0);
          lcd.print(".");
          delay(200);
          lcd.setCursor(1,1);
          lcd.print(".");
          delay(200);
          lcd.setCursor(2,1);
          lcd.print(".");
          delay(200);
          lcd.setCursor(3,1);
          lcd.print(".");
          delay(200);
          lcd.setCursor(4,1);
          lcd.print(".");
          delay(200);
          lcd.setCursor(5,1);
          lcd.print(".");
          delay(200);
          lcd.setCursor(6,1);
          lcd.print(".");
          delay(200);
          lcd.setCursor(7,1);
          lcd.print(".");
          delay(200);
          lcd.setCursor(8,1);
          lcd.print(".");
          delay(200);
          lcd.setCursor(9,1);
          lcd.print(".");
          delay(200);
          lcd.setCursor(10,1);
          lcd.print(".");
          delay(200);
          lcd.setCursor(11,1);
          lcd.print(".");
          delay(200);
          lcd.setCursor(12,1);
          lcd.print(".");
          delay(200);
          lcd.setCursor(13,1);
          lcd.print(".");
          delay(200);
          lcd.setCursor(14,1);
          lcd.print(".");
          delay(200);
          lcd.setCursor(15,1);
          lcd.print(".");
          delay(200);
          lcd.setCursor(16,1);
          lcd.print(".");
          delay(200);
          lcd.clear();
          timpPID = millis();
        }
        break;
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
  unsigned long acum = millis();
  double dt = (acum - timpPID) / 1000.0;

  if (dt < 2.0) return; 
  timpPID = acum;

  float citireT = dht.readTemperature();
  
  if (!isnan(citireT)) {
    double eroare = citireT - (float)x; 

    if (eroare > 0) {
      integrala += eroare * dt;
      if (integrala > 50) integrala = 50;
      if (integrala < 0) integrala = 0;

      double derivata = (eroare - eroareAnterioara) / dt;
      eroareAnterioara = eroare;

      double output = 100 + (kp * eroare) + (ki * integrala) + (kd * derivata);
      
      int vitezaPWM = (int)output;
      if (vitezaPWM > 255) vitezaPWM = 255; 
      if (vitezaPWM < 100) vitezaPWM = 100;
      
      porniremotor(vitezaPWM); 
    } else {
      integrala = 0;
      eroareAnterioara = 0;
      opriremotor();
    }
  } 
}

void jos() {
  x--; 
  EEPROM.update(adresaTempEEPROM, x);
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
  EEPROM.update(adresaTempEEPROM, x);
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
}

void opriremotor() {
  analogWrite(ENABLE, 0); 
}

void setup() {
  Serial.begin(9600);
  dht.begin();
  
  DDRD |= (1 << DDD5);
  myStepper.setSpeed(30);

  int tempSalvata = EEPROM.read(adresaTempEEPROM);
  if (tempSalvata >= 10 && tempSalvata <= 45) {
    x = tempSalvata;
  }
  
  lcd.begin(16, 2);
  DDRC |= (1 << DDC3);
  lcd.noDisplay();
  PORTC &= ~(1 << PC3);
  
  irrecv.enableIRIn();
  Wire.begin(); 
  
  Wire.beginTransmission(9);
  Wire.write(255);
  Wire.endTransmission();
}

void loop() {
  telecomanda(); 

  if (sistemPornit == 1) {
    if (millis() - timpDisplay >= 2000) {
      afisaretemperatura();
      timpDisplay = millis();
    }

    if(ok == 1) {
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
  }
  
  delay(10);
}