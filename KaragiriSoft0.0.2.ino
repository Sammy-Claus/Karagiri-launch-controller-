#include <Ticker.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <SoftwareSerial.h>
#include <SPI.h>
#include <Wire.h>
#include <XBee.h>
#include <Adafruit_Fingerprint.h>


#define SCREEN_WIDTH 128  // OLED display width, in pixels
#define SCREEN_HEIGHT 128 // OLED display height, in pixels
#define OLED_RESET -1     // can set an oled reset pin if desired

#if (defined(__AVR__) || defined(ESP8266)) && !defined(__AVR_ATmega2560__)
SoftwareSerial mySerial(7, 8);
#else
#define mySerial Serial2

#endif


Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);
Adafruit_SH1107 display = Adafruit_SH1107(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET, 1000000, 100000);


#define NUMFLAKES 10
#define XPOS 0
#define YPOS 1
#define DELTAY 2

const int pwm1 = 14;
const int blkbtn = 15;
const int redbtn = 22;
const int grnbtn = 23;

bool started = false;               // True when start marker is detected --> create a new 1  of these for every time the xbee receives data
bool ended = false;                 // True when end marker is detected --> create a new 1 of these for every time the xbee receives data 
bool started1 = false;
bool ended1 = false;
char incomingByte;                  // Storage for each byte read
char msg[4];                        // Array to assemble the incoming message

bool timerActive = false;           // prep condition for timed ignition condition
unsigned long startTime = 0;        // prep startTime
unsigned int ignitionInterval = 20000;  // interval for launch countdown
bool armed = false;                     // use as a condition for rst btn so rst sequence and new ignition can't be triggered w/o power cycling
bool launched = false;                  // same as above, but prevents new ignition w/o power cycling
bool connectionTest1 = false;            // marker for blk btn so that pressing it has no effect after launch
bool connectionTest2 = false;

bool scanner = false;

SoftwareSerial Xbee(0,1); //rx,tx

void setup()   {
  Serial.begin(9600);
  Xbee.begin(9600);
  finger.begin(57600);
  delay(1000); // wait for the oled & xbee to power up

  display.begin(0x3D, true); // Address 0x3D default
 //display.setContrast (0); // dim display

  pinMode(22, INPUT_PULLUP);
  pinMode(23, INPUT_PULLUP);
  pinMode(15, INPUT_PULLUP);

  digitalWrite(22, HIGH);
  digitalWrite(23, HIGH);
  digitalWrite(15, HIGH);

  if (finger.verifyPassword()) {

  display.clearDisplay();

  display.setTextSize(2);                    // 2:1 pixel scale
  display.setTextColor(SH110X_WHITE);        // Draw white text
  display.setCursor(3,55);                   // Start at left middle
  display.println(F("Welcome to"));
 
  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(10,75);
  display.println(F("Karagiri!"));

  display.display();
  delay(2000);

  display.clearDisplay();

  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(20,30);
  display.println(F("ANTENNA"));

  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(27,50);
  display.println(F("POINTS"));

  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(27,70);
  display.println(F("TOWARD"));
  
  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(23,90);
  display.println(F("URAGIRI"));

  display.display();
  delay(2000);

  display.clearDisplay();

  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(8,45);
  display.println(F("BLACK BTN"));

  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(20,65);
  display.println(F("TO TEST"));

  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(2,85);
  display.println(F("CONNECTION"));

  display.display();
  delay(2000);

  display.clearDisplay();

  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(8,45);
  display.println(F("GREEN BTN"));

  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(15,65);
  display.println(F("TO START"));

  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(27,85);
  display.println(F("LAUNCH"));

  display.display();
  delay(2000);

  display.clearDisplay();

  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(20,45);
  display.println(F("RED BTN"));

  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(15,65);
  display.println(F("TO RESET"));

  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(27,85);
  display.println(F("LAUNCH"));

  display.display();
  delay(2000);
  }
  else {
    Serial.println("Did not find fingerprint sensor :(");
    while (1) { delay(1); }
  }
}

void loop() {

  if (scanner == false) {
   display.clearDisplay();

   display.setTextSize(2);
   display.setTextColor(SH110X_WHITE);
   display.setCursor(0,64);
   display.println(F("Scan Finger"));

   display.display();
    
   getFingerprintID();
   delay(50);
  }

  if (scanner == true) {

  if (digitalRead(blkbtn) == LOW && connectionTest1 == false) {
      Xbee.print('$');                         // send test start marker
      Xbee.print('%');                         // send test end marker

    while (Xbee.available() > 0) {     // Check if there is data available from the XBee
    incomingByte = Xbee.read();      // Read the incoming byte

    if (incomingByte == '+') {      // Detect start of the buzzer command
      started = true;
    }
    else if (incomingByte == '-') { // Detect end of the buzzer command
      ended = true;
      break;
    }
  }
  if (started == true && ended == true) {

    display.clearDisplay();

    display.setTextSize(2);
    display.setTextColor(SH110X_WHITE);
    display.setCursor(7,55);
    display.println(F("CONNECTED"));

    display.setTextSize(2);
    display.setTextColor(SH110X_WHITE);
    display.setCursor(0,75);
    display.println(F("TO URAGIRI"));

    display.display();
    delay(2000);

    display.clearDisplay();

    display.setTextSize(2);
    display.setTextColor(SH110X_WHITE);
    display.setCursor(32,64);
    display.println(F("ARMED"));

    display.display();
  }
}

  if (digitalRead(grnbtn) == LOW && armed == false && !timerActive) {               // if grn btn is pressed, a new timer condition begins that is true... when this is the case, the countdown runs

    startTime = millis();                      // record start time
    timerActive = true;                        // activate timer
    connectionTest1 = true;                     // deactivate blk btn

    display.clearDisplay();

    display.setTextSize(2);
    display.setTextColor(SH110X_WHITE);
    display.setCursor(15,50);
    display.println(F("IGNITION"));
    
    display.setTextSize(2);
    display.setTextColor(SH110X_WHITE);
    display.setCursor(11,75);
    display.println(F("IMMINENT!"));

    display.display();

    Xbee.print('#');                        // buzzer start marker
    Xbee.print('@');                        // buzzer end marker
  }

    if (timerActive) {
    
    unsigned long elapsedTime = millis() - startTime;

      if (elapsedTime >= ignitionInterval) {

    display.clearDisplay();

    display.setTextSize(2);
    display.setTextColor(SH110X_WHITE);
    display.setCursor(15,65);
    display.println(F("IGNITION"));
 
    display.display();

    Xbee.print('^');                     //ignition start marker
    Xbee.print('*');                     //ignition end marker

    launched = true;
    armed = true;
    timerActive = false;
    connectionTest2 = true;
    }
  }

   if (digitalRead(redbtn) == LOW && timerActive == true && launched == false) {           // checks for red btn press AND ignition countdown running, so no effect in any other scenario

  timerActive = false;
  connectionTest1 = false;

  Xbee.print('?');
  Xbee.print('!');

  display.clearDisplay();

  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(30,64);
  display.println(F("RST..."));
 
  display.display();
  delay(2000);

  display.clearDisplay();

  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(10,35);
  display.println(F("Press grn"));
 
  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(10,55);
  display.println(F("button to"));

  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(22,75);
  display.println(F("restart"));

  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(15,95);
  display.println(F("sequence"));

  display.display();
  delay(2000);

  display.clearDisplay();

  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(32,64);
  display.println(F("ARMED"));

  display.display();
}

if (digitalRead(redbtn) == LOW && launched == true) {
 
  display.clearDisplay();

  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(10,45);
  display.println(F("CYCLE PWR"));

  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(22,65);
  display.println(F("FOR NEW"));

  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(15,85);
  display.println(F("IGNITION"));

  display.display();
    }

   if (digitalRead(blkbtn) == LOW && connectionTest2 == true) {

    display.clearDisplay();

    display.setTextSize(2);
    display.setTextColor(SH110X_WHITE);
    display.setCursor(10,45);
    display.println(F("CYCLE PWR"));

    display.setTextSize(2);
    display.setTextColor(SH110X_WHITE);
    display.setCursor(22,65);
    display.println(F("FOR NEW"));

    display.setTextSize(2);
    display.setTextColor(SH110X_WHITE);
    display.setCursor(40,85);
    display.println(F("TEST"));

  display.display();
    }
}
}

uint8_t getFingerprintID() {
  uint8_t p = finger.getImage();
  switch (p) {
    case FINGERPRINT_OK:
      break;
    case FINGERPRINT_NOFINGER:
      return p;
  }

  // OK success!

  p = finger.image2Tz();
  switch (p) {
    case FINGERPRINT_OK:
      break;
    case FINGERPRINT_IMAGEMESS:
      return p;
    case FINGERPRINT_FEATUREFAIL:
      return p;
    case FINGERPRINT_INVALIDIMAGE:
      return p;
  }

  // OK converted!
  p = finger.fingerSearch();
  if (p == FINGERPRINT_OK) {
      display.clearDisplay();

      display.setTextSize(2);
      display.setTextColor(SH110X_WHITE);
      display.setCursor(16,55);
      display.println(F("SUCCESS!"));

      display.display();
      scanner = true;
      delay(1000);

      display.clearDisplay();

      display.setTextSize(2);
      display.setTextColor(SH110X_WHITE);
      display.setCursor(32,64);
      display.println(F("ARMED"));

      display.display();
  }
    else if (p == FINGERPRINT_NOTFOUND) {
    return p;
  }

  return finger.fingerID;
}