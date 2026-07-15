#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <SPI.h>
#include <MFRC522.h>
#include <HTTPSRedirect.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2); //Enter Your LCD Address

//---------------- Google Sheets Setup ----------------
const char* GScriptId = "Google Sheet id";
const char* ssid = "Your Wifi Name";
const char* password = "Password";
String payload_base = "{\"command\": \"insert_row\", \"sheet_name\": \"Sheet1\", \"values\": ";
String payload = "";
const char* host = "script.google.com";
const int httpsPort = 443;
const char* fingerprint = "";
String url = String("/macros/s/") + GScriptId + "/exec";
HTTPSRedirect* client = nullptr;

//---------------- RFID Setup ----------------
String student_id;
int blocks[] = { 4, 5, 6, 8, 9 };
#define total_blocks (sizeof(blocks) / sizeof(blocks[0]))
#define RST_PIN 0   // D3
#define SS_PIN 2    // D4
#define BUZZER_PIN 16  // D0

MFRC522 mfrc522(SS_PIN, RST_PIN);
MFRC522::MIFARE_Key key;
MFRC522::StatusCode status;

int blockNum = 2;
byte bufferLen = 18;
byte readBlockData[18];

//---------------- Buzzer Functions ----------------
void beepOnce(int duration = 100) {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(duration);
  digitalWrite(BUZZER_PIN, LOW);
}

void beepTwice() {
  for (int i = 0; i < 2; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(100);
    digitalWrite(BUZZER_PIN, LOW);
    delay(100);
  }
}

void beepAlert() {
  for (int i = 0; i < 3; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(100);
    digitalWrite(BUZZER_PIN, LOW);
    delay(100);
  }
}

//---------------- Setup Function ----------------
void setup() {
  Serial.begin(9600);
  delay(10);
  SPI.begin();

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Connecting to");
  lcd.setCursor(0, 1);
  lcd.print("WiFi...");

  WiFi.begin(ssid, password);
  Serial.print("Connecting to ");
  Serial.print(ssid);

  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }

  Serial.println("\nConnected to WiFi!");
  Serial.println(WiFi.localIP());
  beepOnce(); // ✅ Beep after successful Wi-Fi connection

  client = new HTTPSRedirect(httpsPort);
  client->setInsecure();
  client->setPrintResponseBody(true);
  client->setContentTypeHeader("application/json");

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Connecting to");
  lcd.setCursor(0, 1);
  lcd.print("Google");
  delay(3000);

  Serial.print("Connecting to ");
  Serial.println(host);

  bool flag = false;
  for (int i = 0; i < 5; i++) {
    int retval = client->connect(host, httpsPort);
    if (retval == 1) {
      flag = true;
      Serial.println("Connected. OK");
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Google Connected");
      beepOnce();  // ✅ Beep after successful Google Sheets connection
      delay(2000);
      break;
    } else {
      Serial.println("Connection failed. Retrying...");
    }
  }

  if (!flag) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Connection fail");
    Serial.println("Could not connect to server.");
    delay(5000);
    return;
  }

  delete client;
  client = nullptr;
}

//---------------- Loop Function ----------------
void loop() {
  static bool flag = false;
  if (!flag) {
    client = new HTTPSRedirect(httpsPort);
    client->setInsecure();
    flag = true;
    client->setPrintResponseBody(true);
    client->setContentTypeHeader("application/json");
  }

  if (client != nullptr && !client->connected()) {
    client->connect(host, httpsPort);
  }

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Scan your Card");

  mfrc522.PCD_Init();

  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial()) {
    beepAlert();  // Authentication failed
    return;
  }

  beepOnce();  // Card detected

  String values = "", data;

  for (byte i = 0; i < total_blocks; i++) {
    ReadDataFromBlock(blocks[i], readBlockData);
    data = String((char*)readBlockData);
    data.trim();

    if (i == 0) {
      student_id = data;
      values = "\"" + data + ",";
    } else if (i == total_blocks - 1) {
      values += data + "\"}";
    } else {
      values += data + ",";
    }
  }

  payload = payload_base + values;

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Publishing Data");
  lcd.setCursor(0, 1);
  lcd.print("Please Wait...");

  Serial.println("Publishing data...");
  Serial.println(payload);

  if (client->POST(url, host, payload)) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Student ID: " + student_id);
    lcd.setCursor(0, 1);
    lcd.print("Present");
    beepTwice();  // Success
  } else {
    Serial.println("Error while connecting");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Failed.");
    lcd.setCursor(0, 1);
    lcd.print("Try Again");
    beepAlert();  // Error
  }

  delay(5000);  // Wait before next scan
}

//---------------- Read Data from Block ----------------
void ReadDataFromBlock(int blockNum, byte readBlockData[]) {
  for (byte i = 0; i < 6; i++) key.keyByte[i] = 0xFF;

  status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, blockNum, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK) {
    Serial.print("Authentication failed: ");
    Serial.println(mfrc522.GetStatusCodeName(status));
    beepAlert();
    return;
  }

  status = mfrc522.MIFARE_Read(blockNum, readBlockData, &bufferLen);
  if (status != MFRC522::STATUS_OK) {
    Serial.print("Reading failed: ");
    Serial.println(mfrc522.GetStatusCodeName(status));
    beepAlert();
    return;
  }

  readBlockData[16] = ' ';
  readBlockData[17] = ' ';
  Serial.println("Block read successfully");
}