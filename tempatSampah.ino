#include "Arduino.h"
#include "DFRobotDFPlayerMini.h"
#include <SoftwareSerial.h>
SoftwareSerial softSerial(/*rx =*/D4, /*tx =*/D3);
DFRobotDFPlayerMini myDFPlayer;

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27,16,2);  // alamat I2C LCD 16x2

#include <Servo.h>
Servo servo_motor;
int pos;            // variabel posisi servo

#include <NewPing.h>
#define SONAR_NUM 2      // banyaknya sensor ultrasonic. sensor[0]=sensor depan. sensor[1]=sensor di tutup
#define MAX_DISTANCE 200 // jarak maksimum (cm) untuk melakukan ping.
int sensorDepan;    // variabel untuk sensor jarak tangan di depan tempat sampah
int sensorAtas;    //variabel untuk sensor jarak sampah dengan tutup tempat sampah
int kapasitas;    //variabel untuk menyimpan kapasitas sampah
int tempKapasitas = 1;    //variabel untuk menyimpan kapasitas sampah

NewPing sonar[SONAR_NUM] = {   // Sensor array.
  NewPing(D5, D6, MAX_DISTANCE), // trigger pin, echo pin, dan jarak maksimum sensor
  NewPing(D7, D8, MAX_DISTANCE)
};

#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>

#define WIFI_SSID "ghee"         //wifi ssid
#define WIFI_PASSWORD "123454321"  //password wifi

// Telegram BOT Token
#define BOT_TOKEN "7322220381:AAG_dWAYrd_VU1_BwN6TkxjD4kXfb0DZZF0" //token didapat dari Bot Father Telegram

//const unsigned long BOT_MTBS = 1000; // mean time between scan messages
WiFiClientSecure secured_client;
X509List cert(TELEGRAM_CERTIFICATE_ROOT);
UniversalTelegramBot bot(BOT_TOKEN, secured_client);
//unsigned long bot_lasttime;
String chat_id = "1357301041";
bool kirimTele = false;

void setup() {
  Serial.begin(115200);   //inisialisasi komunikasi serial dgn laptop dgn baud rate 115200
  softSerial.begin(9600); //inisialisasi komunikasi serial dgn mp3 player dgn baud rate 9600

  servo_motor.attach(D0); //pin data servo terhubung ke pin D0 esp8266
  servo_motor.write(180); //set servo di posisi 180 derajat untuk kondisi awal


  while (!myDFPlayer.begin(softSerial, true, true)) {  //memulai komunikasi serial dgn mp3 player.
    Serial.println(F("gagal untuk memulai:"));
    Serial.println(F("1.Cek koneksi kabel!"));
    Serial.println(F("2.Cek SD card!"));
    delay(100);
  }
  Serial.println(F("DFPlayer Mini online.")); // tampilkan di serial monitor jika mp3 player sdh siap.
  
  myDFPlayer.volume(30);  //Set volume. dari 0 sampai 30 maksimal
  lcd.begin ();       //inisialisasi lcd
  lcd.backlight();  //hidupkan backlight lcd
  lcd.print("Connecting to");  // tampilkan tulisan di lcd
  lcd.setCursor(0,1);
  lcd.print(WIFI_SSID);  // tampilkan tulisan di lcd

  configTime(0, 0, "pool.ntp.org");      // get UTC time via NTP
  secured_client.setTrustAnchors(&cert); // Add root certificate for api.telegram.org
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int connectcount = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(200);
    Serial.print(".");
    connectcount++;
    if (connectcount > 50)
      {
        Serial.println("Failed to Connect to WiFi...");
        break;
      }
  }
  if (WiFi.status() == WL_CONNECTED){
    lcd.clear();
    lcd.print("Connected !");
    Serial.print("\n Connected. IP adress: ");
    Serial.println(WiFi.localIP());
    delay(2000);
  }
  else {
    lcd.clear();
    lcd.print("Wifi failed");
    delay(2000);
  }

  lcd.clear();
  lcd.print("kapasitas: ");

    for (int i = 0; i < 6; i++){
      sensorAtas= sonar[1].ping_cm();
      Serial.print("1: ");
      Serial.print(sensorAtas);
      Serial.println();
      Serial.print("kapasitas: ");
      kapasitas = map(sensorAtas, 28, 6, 0, 100);
      Serial.print(kapasitas);
      Serial.println();
      lcd.setCursor(0,1); //set cursor lcd di kolom 0 baris ke 1
      if(kapasitas<10)
        lcd.print('0');
      lcd.print(kapasitas);
      lcd.print(" %       ");
      delay(500);
    }
    if (WiFi.status() == WL_CONNECTED)
      bot.sendMessage(chat_id, "Kapasitas Sampah: "+String(kapasitas)+ " %", "");
    else Serial.println("no wifi");
  
}

void loop() {
  sensorDepan = sonar[0].ping_cm();
  if(sensorDepan<=10&&sensorDepan>2){   //jika sensor 0 (yg di depan) mendeteksi benda di jarak 2-10cm
    for (pos = 180; pos >= 90; pos -= 1) { 
      servo_motor.write(pos); //buka tutup tempat sampah
      delay(15);                       
    }
    delay(5000);  //tunda 5 detik sebelum menutup
    while(pos<180){
    for (pos = 90; pos <= 180; pos += 3) {  //tutup tempat sampah
      servo_motor.write(pos);              
      delay(15);                       
    }
    myDFPlayer.play(1); //mainkan file mp3 pertama
    }
    
    for (int i = 0; i < 6; i++){
      Serial.print("0: ");
      Serial.print(sensorDepan);
      sensorAtas= sonar[1].ping_cm();
      Serial.print('\t');
      Serial.print("1: ");
      Serial.print(sensorAtas);
      Serial.println();
      Serial.print("kapasitas: ");
      kapasitas = map(sensorAtas, 28, 6, 0, 100);
      Serial.print(kapasitas);
      Serial.println();
      lcd.setCursor(0,1); //set cursor lcd di kolom 0 baris ke 1
      if(kapasitas<10)
        lcd.print('0');
      lcd.print(kapasitas);
      lcd.print(" %       ");
      delay(1000);
    }
    if (WiFi.status() == WL_CONNECTED)
      bot.sendMessage(chat_id, "Kapasitas Sampah: "+String(kapasitas)+ " %", "");
      else Serial.println("no wifi");
  }

  delay(100);             //tunda 100ms
  
}
