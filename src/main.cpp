/*
  ESP32_Compass - Programme to demonstrate functionality of HMC5883 triple
  axis magnetic sensor in conjunction with an LCD display.  Graphical code
  adaptation from Volos Projects https://www.youtube.com/@VolosProjects
  for rotating display.
  https://www.youtube.com/c/jordanrubin6502
  2023 Jordan Rubin.
*/

#include <Arduino.h>
#include <stdio.h>
#include <string.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_HMC5883_U.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>


#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h> // Для дескриптора Client Characteristic Configuration

// UUIDs для сервісу та характеристики (МОЖУТЬ БУТИ ДОВІЛЬНИМИ, АЛЕ ПОВИННІ БУТИ УНІКАЛЬНИМИ)
// Скопіюйте ці ж UUID в Thunkable!
#define SERVICE_UUID        "5c128650-8cd4-45c4-b3f8-bff44f29cbe1" // Власний UUID для сервісу
#define CHARACTERISTIC_UUID "88b80e70-edad-4d6c-84c4-143c7d9a7d84" // Власний UUID для характеристики

BLEServer* pServer = NULL;
BLECharacteristic* pCharacteristic = NULL;
bool deviceConnected = false;
unsigned long lastUpdateTime = 0;
const long updateInterval = 250; // 250 мс

class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
      deviceConnected = true;
      Serial.println("Device connected");
    };

    void onDisconnect(BLEServer* pServer) {
      deviceConnected = false;
      Serial.println("Device disconnected");
      pServer->startAdvertising();
      Serial.println("Started advertising again");
    }
};

// HMC5883 calibrated offsets
const float MAG_OFFSET_X = -52.23;
const float MAG_OFFSET_Y = 46.59;
const float MAG_OFFSET_Z = -146.38;

#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 64 // OLED display height, in pixels

// Declaration for an SSD1306 display connected to I2C (SDA, SCL pins)
// The pins for I2C are defined by the Wire-library.
#define OLED_RESET     -1 // Reset pin # (or -1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

/* Assign a unique ID to this sensor at the same time */
Adafruit_HMC5883_Unified compass = Adafruit_HMC5883_Unified(12345);

float lastValue=0;
double rad=0.01745;
float x[360];
float y[360];
float px[360];
float py[360];
float lx[360];
float ly[360];
int r=100;
int sx=110;
int sy=116;
int angle=0;
int lastAngle=0;
String lastDirectionHeading = "";
String lastResultsXYZ = "";
String cc[12]={"0","30","60","90","120","150","180","210","240","270","300","330"};
int start[12]; //was 10
int startP[60]; //was 60


void setup() {
  Serial.begin(115200);

  // Start I2C Communication SDA = 5 and SCL = 4 on Wemos Lolin32 ESP32 with built-in SSD1306 OLED
  Wire.begin(5, 4);

  //compass.setADDR(0x1E); // Set the I2C address of the QMC5883L Compass
  compass.begin();

  // SSD1306_SWITCHCAPVCC = generate display voltage from 3.3V internally
  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;); // Don't proceed, loop forever
  }

  // Show initial display buffer contents on the screen --
  // the library initializes this with an Adafruit splash screen.
  display.display();
  delay(2000); // Pause for 2 seconds

  // Clear the buffer
  display.clearDisplay();

  /*
  img.setSwapBytes(true);
  img.createSprite(220, 105);
  img.setTextDatum(4);
  */
  int b,b2 =0;
  for(int i=0;i<360;i++){
    x[i]=(r*cos(rad*i))+sx;
    y[i]=(r*sin(rad*i))+sy;
    px[i]=((r-16)*cos(rad*i))+sx;
    py[i]=((r-16)*sin(rad*i))+sy;
    lx[i]=((r-24)*cos(rad*i))+sx;
    ly[i]=((r-24)*sin(rad*i))+sy;
    if(i%30==0){      //12th was 10th at %36
     start[b]=i;
     b++;
    }
    if(i%6==0){
     startP[b2]=i;
     b2++;
    }
  }

  // Ініціалізація BLE пристрою
  BLEDevice::init("MyESP32Sensor"); // Ім'я, яке буде відображатися на смартфоні

  // Створення BLE сервера
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  // Створення BLE сервісу
  BLEService *pService = pServer->createService(SERVICE_UUID);

  // Створення BLE характеристики
  pCharacteristic = pService->createCharacteristic(
                      CHARACTERISTIC_UUID,
                      BLECharacteristic::PROPERTY_READ |
                      BLECharacteristic::PROPERTY_NOTIFY // Дозволити читання та сповіщення
                    );

  // Додаємо дескриптор, щоб смартфон міг підписатися на сповіщення
  pCharacteristic->addDescriptor(new BLE2902());

  // Запуск сервісу
  pService->start();

  // Запуск рекламування (ESP32 стає видимим для сканування)
  // ОНОВЛЕНО: Використовуємо статичний метод getAdvertising()
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID); // Додати UUID сервісу до рекламних даних
  pAdvertising->setScanResponse(true);
  BLEDevice::startAdvertising();
  Serial.println("Waiting for a client connection...");

}

void loop() {
  /* Get a new sensor event */
  sensors_event_t event;
  compass.getEvent(&event);

  /* Display the results (magnetic vector values are in micro-Tesla (uT)) */
  Serial.print("X: "); Serial.print(event.magnetic.x); Serial.print("  ");
  Serial.print("Y: "); Serial.print(event.magnetic.y); Serial.print("  ");
  Serial.print("Z: "); Serial.print(event.magnetic.z); Serial.print("  ");Serial.println("uT");

  float calibratedX = event.magnetic.x - MAG_OFFSET_X;
  float calibratedY = event.magnetic.y - MAG_OFFSET_Y;
  float calibratedZ = event.magnetic.z - MAG_OFFSET_Z;

  Serial.print("cX: "); Serial.print(calibratedX); Serial.print("  ");
  Serial.print("cY: "); Serial.print(calibratedY); Serial.print("  ");
  Serial.print("cZ: "); Serial.print(calibratedZ); Serial.print("  ");Serial.println("uT");

  // Hold the module so that Z is pointing 'up' and you can measure the heading with x&y
  // Calculate heading when the magnetometer is level, then correct for signs of axis.
  float heading = atan2(calibratedY, calibratedX);

  // Once you have your heading, you must then add your 'Declination Angle', which is the 'Error' of the magnetic field in your location.
  // Find yours here: http://www.magnetic-declination.com/
  // Mine is: -13* 2' W, which is ~13 Degrees, or (which we need) 0.22 radians
  // If you cannot find your Declination, comment out these two lines, your compass will be slightly off.
  float declinationAngle = 0.22;
  heading += declinationAngle;

  // Correct for when signs are reversed.
  if(heading < 0)
    heading += 2*PI;

  // Check for wrap due to addition of declination.
  if(heading > 2*PI)
    heading -= 2*PI;

  // Convert radians to degrees for readability.
  float headingDegrees = heading * 180/M_PI;

  Serial.print("Heading (degrees): "); Serial.println(headingDegrees);

  angle = int(headingDegrees);
  String directionHeading;

  if ( ((angle >= 338) && (angle <= 359)) || ((angle >=0 ) && (angle <=22 )) ) { directionHeading = " N"; }
  else if ( (angle >= 23) && (angle <= 67)) { directionHeading = "NE"; }
  else if ( (angle >= 68) && (angle <= 113)) { directionHeading = " E"; }
  else if ( (angle >= 114) && (angle <= 157)) { directionHeading = "SE"; }
  else if ( (angle >= 158) && (angle <= 202)) { directionHeading = " S"; }
  else if ( (angle >= 203) && (angle <= 248)) { directionHeading = "SW"; }
  else if ( (angle >= 249) && (angle <= 292)) { directionHeading = " W"; }
  else if ( (angle >= 293) && (angle <= 337)) { directionHeading = "NW"; }

  if (directionHeading != lastDirectionHeading) {
    display.setTextSize(2);
    display.setCursor(10,35);
    display.setTextColor(SSD1306_BLACK);
    display.println(lastDirectionHeading);
    display.setCursor(10,35);
    display.setTextColor(SSD1306_WHITE);
    display.println(directionHeading);

    lastDirectionHeading = directionHeading;
    display.display();
  }

  String resultsXYZ;
  resultsXYZ = "X:"+String(int(calibratedX))+" Y:"+String(int(calibratedY))+" Z:"+String(int(calibratedZ));

  int16_t x1, y1;
  uint16_t w, h;
  int outputStrartPosition;

  if (resultsXYZ != lastResultsXYZ) {
    display.setTextSize(1);

    display.getTextBounds(lastResultsXYZ, 0, 0, &x1, &y1, &w, &h);
    outputStrartPosition = (SCREEN_WIDTH-w)/2;

    display.setCursor(outputStrartPosition,5);
    display.setTextColor(SSD1306_BLACK);
    display.println(lastResultsXYZ);

    display.getTextBounds(resultsXYZ, 0, 0, &x1, &y1, &w, &h);
    outputStrartPosition = (SCREEN_WIDTH-w)/2;

    display.setCursor(outputStrartPosition,5);
    display.setTextColor(SSD1306_WHITE);
    display.println(resultsXYZ);

    lastResultsXYZ = resultsXYZ;
    display.display();
  }

  if (angle != lastAngle) {
    display.setTextSize(4);
    display.setCursor(50,30);
    display.setTextColor(SSD1306_BLACK);
    display.println(lastAngle);
    display.setCursor(50,30);
    display.setTextColor(SSD1306_WHITE);
    display.println(angle);

    lastAngle = angle;
    angle = (angle-270)*-1;
    if (angle <0){angle = angle + 360;}

    display.display();
  }

/*
  if(angle!=lastAngle){
    lastAngle=angle;
    angle = (angle-270)*-1;
    if (angle <0){angle = angle + 360;}
    img.fillSprite(TFT_BLACK);
    img.fillCircle(sx,sy,124,color5);
    img.setTextColor(TFT_WHITE,color5);
    img.setFreeFont(&FreeSans9pt7b);
    for(int i=0;i<12;i++){
      if(start[i]+angle<360){
        img.drawString(cc[i],x[start[i]+angle],y[start[i]+angle]);
        img.drawLine(px[start[i]+angle],py[start[i]+angle],lx[start[i]+angle],ly[start[i]+angle],color1);
      }
      else {
        img.drawString(cc[i],x[(start[i]+angle)-360],y[(start[i]+angle)-360]);
        img.drawLine(px[(start[i]+angle)-360],py[(start[i]+angle)-360],lx[(start[i]+angle)-360],ly[(start[i]+angle)-360],color1);
      }
    }
    img.setFreeFont(&DSEG7_Modern_Bold_20);
    img.drawString(String(value),sx,sy-22);
    img.setTextFont(0);
    img.drawString("AZMUTH",sx,sy-42);
    for(int i=0;i<60;i++){
      if(startP[i]+angle<360){
        img.fillCircle(px[startP[i]+angle],py[startP[i]+angle],1,color2);
      }
      else{
        img.fillCircle(px[(startP[i]+angle)-360],py[(startP[i]+angle)-360],1,color2);
      }
    }
    img.fillTriangle(sx-1,sy-70,sx-5,sy-56,sx+4,sy-56,TFT_ORANGE);
    img.pushSprite(10, 30);
  }
*/

  if (deviceConnected) {
    if (millis() - lastUpdateTime >= updateInterval) {

      String dataToSend = String(int(calibratedX)) + ";" + String(int(calibratedY)) + ";" + String(int(calibratedZ)) + ";" + String(angle);
      pCharacteristic->setValue(dataToSend.c_str());
      pCharacteristic->notify();

      Serial.print("Sent data: ");
      Serial.println(dataToSend);

      lastUpdateTime = millis();
    }
  }

  delay(250);
}

