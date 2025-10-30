#include <SPI.h>
#include <MFRC522.h>
#include <SoftwareSerial.h>

// --- GSM Module ---
SoftwareSerial gsm(0, 1); // RX, TX (connect GSM TX→0, RX→1)

// --- RFID Setup ---
#define RST_PIN  9
MFRC522 rfid1(10, RST_PIN);
MFRC522 rfid2(8, RST_PIN);
MFRC522 rfid3(7, RST_PIN);
MFRC522 rfid4(6, RST_PIN);

// --- Traffic LEDs ---
int redPins[4]    = {2, 5, 8, 11};
int yellowPins[4] = {3, 6, 9, 12};
int greenPins[4]  = {4, 7, 10, 13};

// --- IR Sensors ---
int irPins[4] = {A0, A1, A2, A3};

// --- Global Variables ---
int currentLane = 0;
unsigned long greenDuration = 10000; // 10 seconds
bool ambulanceDetected = false;

// --- Function Prototypes ---
void setSignal(int lane);
void allRed();
bool checkAmbulance();
int getHeaviestLane();
void sendChallanSMS(String vehicleID);

void setup() {
  Serial.begin(9600);
  gsm.begin(9600);
  SPI.begin();

  rfid1.PCD_Init();
  rfid2.PCD_Init();
  rfid3.PCD_Init();
  rfid4.PCD_Init();

  for (int i = 0; i < 4; i++) {
    pinMode(redPins[i], OUTPUT);
    pinMode(yellowPins[i], OUTPUT);
    pinMode(greenPins[i], OUTPUT);
    pinMode(irPins[i], INPUT);
  }

  Serial.println("Traffic Ruler System Initialized");
  gsm.println("AT+CMGF=1"); // SMS text mode
}

void loop() {
  ambulanceDetected = checkAmbulance();

  if (ambulanceDetected) {
    Serial.println("🚨 Ambulance detected!");
    // Give immediate green to that lane
    for (int i = 0; i < 4; i++) {
      allRed();
      if (checkAmbulance()) {
        setSignal(i);
        delay(5000); // Keep green till ambulance crosses
      }
    }
  } else {
    int heavyLane = getHeaviestLane();
    Serial.print("Heavy traffic detected on lane ");
    Serial.println(heavyLane + 1);

    setSignal(heavyLane);
    delay(greenDuration);
  }

  allRed();
  delay(2000); // small delay between changes
}

// --- Signal Control ---
void setSignal(int lane) {
  allRed();
  digitalWrite(greenPins[lane], HIGH);
  Serial.print("Lane ");
  Serial.print(lane + 1);
  Serial.println(" → GREEN");
}

// --- All red lights ---
void allRed() {
  for (int i = 0; i < 4; i++) {
    digitalWrite(redPins[i], HIGH);
    digitalWrite(yellowPins[i], LOW);
    digitalWrite(greenPins[i], LOW);
  }
}

// --- Traffic Density Detection ---
int getHeaviestLane() {
  int maxTraffic = -1;
  int lane = 0;
  for (int i = 0; i < 4; i++) {
    int val = analogRead(irPins[i]);
    if (val > maxTraffic) {
      maxTraffic = val;
      lane = i;
    }
  }
  return lane;
}

// --- Ambulance Detection using RFID ---
bool checkAmbulance() {
  MFRC522 *rfids[4] = {&rfid1, &rfid2, &rfid3, &rfid4};

  for (int i = 0; i < 4; i++) {
    if (rfids[i]->PICC_IsNewCardPresent() && rfids[i]->PICC_ReadCardSerial()) {
      String id = "";
      for (byte j = 0; j < rfids[i]->uid.size; j++) {
        id += String(rfids[i]->uid.uidByte[j], HEX);
      }
      Serial.print("RFID Detected on lane ");
      Serial.print(i + 1);
      Serial.print(": ");
      Serial.println(id);

      if (id == "a1b2c3d4") { // ambulance tag ID (change to your own)
        return true;
      }
      else {
        sendChallanSMS(id); // normal car breaking rule
      }
    }
  }
  return false;
}

// --- GSM Challan Message ---
void sendChallanSMS(String vehicleID) {
  Serial.print("Sending Challan to vehicle: ");
  Serial.println(vehicleID);
  gsm.println("AT+CMGS=\"+911234567890\""); // Replace with vehicle owner number
  delay(100);
  gsm.print("Traffic Rule Violation Detected for Vehicle ID: ");
  gsm.print(vehicleID);
  gsm.write(26); // End SMS
  delay(1000);
}