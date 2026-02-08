#include <Servo.h>

// --- PIN AYARLARI ---
#define trigPin 7
#define echoPin 8
#define yesilLed 12
#define kirmiziLed 13
#define buzzer 10

// Servolar
Servo alt;
Servo omuz;
Servo ileri;
Servo kiskac;

// --- DEĞİŞKENLER ---
bool calisti = false;
bool mesajGonderildi = false; 

long mesafeOlc() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long sure = pulseIn(echoPin, HIGH, 30000);
  if (sure == 0) return 100;
  return sure * 0.034 / 2;
}

void setup() {
  Serial.begin(9600); 

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(yesilLed, OUTPUT);
  pinMode(kirmiziLed, OUTPUT);
  pinMode(buzzer, OUTPUT);

  // Servo Pinleri
  alt.attach(3);
  omuz.attach(5);
  ileri.attach(9);
  kiskac.attach(11);

  robotuSifirla();
  delay(1000);
}

void robotuSifirla() {
  alt.write(90);
  omuz.write(110);
  ileri.write(110);
  kiskac.write(180);
  
  digitalWrite(yesilLed, HIGH);
  digitalWrite(kirmiziLed, LOW);
  digitalWrite(buzzer, LOW);
}

void hareketiBaslat() {
    calisti = true;

    // Uyarı sesleri
    digitalWrite(yesilLed, LOW);
    digitalWrite(kirmiziLed, HIGH);
    for (int i = 0; i < 3; i++) {    
      digitalWrite(buzzer, HIGH); delay(100); 
      digitalWrite(buzzer, LOW); delay(100);
    }

    // --- ROBOT HAREKETLERİ ---
    
    // 1. İleri Git
    for (int aci = 110; aci <= 150; aci++) {
      omuz.write(aci); ileri.write(aci); delay(30);
    }
    delay(500); 

    // 2. Yakala
    kiskac.write(180); delay(500);
    kiskac.write(90);  delay(500);

    // 3. Kaldır
    omuz.write(170); delay(500);

    // 4. Çek
    ileri.write(110); delay(500);

    // 5. Dön
    alt.write(180); delay(1000);

    // 6. Bırak
    kiskac.write(180); delay(500);

    // 7. Başlangıca Dön
    robotuSifirla();
    
    // İşlem bitti, değişkenleri sıfırla
    calisti = false;
    mesajGonderildi = false; 
}

void loop() {
  long mesafe = mesafeOlc();

  // --- SENARYO 1: Cisim Yaklaştı ---
  if (mesafe > 0 && mesafe < 20) {
    
    // Eğer daha önce mesaj atmadıysak ve robot boşta ise:
    if (!calisti && !mesajGonderildi) {
       
       // BURASI YENİ: Hemen haber verme, 3 saniye bekle!
       delay(3000); 
       
       // 3 Saniye sonra TEKRAR ölç. Cisim hala orada mı?
       mesafe = mesafeOlc();
       
       if (mesafe > 0 && mesafe < 20) {
           // Evet, cisim 3 saniyedir orada duruyor. Şimdi haber ver.
           Serial.println("GORDU");   
           mesajGonderildi = true;    // Kilitle
       }
    }
  }

  // --- SENARYO 2: Cisim Gitti ---
  else if (mesafe > 20) {
      // Cisim gittiğine göre kilidi açabiliriz
      mesajGonderildi = false; 
  }

  // --- SENARYO 3: Bilgisayardan Emir Geldi mi? ---
  if (Serial.available() > 0) {
    char gelen = Serial.read();
    if (gelen == '1') {
        hareketiBaslat(); 
    }
  }
  
  delay(50); 
}