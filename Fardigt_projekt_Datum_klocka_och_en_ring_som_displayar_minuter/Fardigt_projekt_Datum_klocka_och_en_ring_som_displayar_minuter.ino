/*
* Name: övningsprojekt
* Author: Martin Karlsson
* Date: 2025-10-16
* Description: This project uses a ds3231 to measure time and displays the time to an 1306 oled display, 
* Further, it measures temperature and displays a mapped value to a 9g-servo-motor
*/

#include "RTClib.h"  
#include "U8glib.h"
#include <Servo.h>
#include <Adafruit_NeoPixel.h>

RTC_DS3231 rtc; 
U8GLIB_SSD1306_128X64 u8g(U8G_I2C_OPT_NO_ACK);
Servo myservo;

#define PIN 3          
#define NUMPIXELS 24    
Adafruit_NeoPixel pixels(NUMPIXELS, PIN, NEO_GRB + NEO_KHZ800);

char daysOfTheWeek[7][12] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"}; 

int servoPin = A2;
String formattedTime = "";
float temperature = 0.0;
int ledIndex = 0;
unsigned long previousMillis = 0;
const long interval = 2500;  // <-- 2,5 sekunder mellan varje LED

void setup() {
  pixels.begin();
  pixels.clear();
  pixels.show();
  pixels.setBrightness(50);

  Serial.begin(9600);      
  myservo.attach(servoPin); 
  myservo.write(90); 

  if (!rtc.begin()) {
    Serial.println("Couldn't find RTC"); 
    Serial.flush();
    while (1) delay(10);
  }

  if (rtc.lostPower()) { 
    Serial.println("RTC lost power, let's set the time!");
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
}

void loop() {
  DateTime now = rtc.now();
  unsigned long currentMillis = millis();

  String yearStr = String(now.year(), DEC);
  String monthStr = (now.month() < 10 ? "0" : "") + String(now.month(), DEC);
  String dayStr = (now.day() < 10 ? "0" : "") + String(now.day(), DEC);
  String hourStr = (now.hour() < 10 ? "0" : "") + String(now.hour(), DEC); 
  String minuteStr = (now.minute() < 10 ? "0" : "") + String(now.minute(), DEC);
  String secondStr = (now.second() < 10 ? "0" : "") + String(now.second(), DEC);
  String dayOfWeek = daysOfTheWeek[now.dayOfTheWeek()];

  // Uppdatera variabler
  formattedTime = dayOfWeek + ", " + yearStr + "-" + monthStr + "-" + dayStr + " " + hourStr + ":" + minuteStr + ":" + secondStr;
  temperature = rtc.getTemperature();

  Serial.println(formattedTime);
  Serial.print(temperature);
  Serial.println(" ºC\n");

  oledDraw();
  servoWrite(temperature);

  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;

    if (ledIndex < NUMPIXELS) {
      uint32_t color = temperatureToColor(temperature);
      pixels.setPixelColor(ledIndex, color);
      pixels.show();
      ledIndex++;
    } else {
      // När alla LED har tänts -> börja om
      pixels.clear();
      pixels.show();
      ledIndex = 0;
    }
  }
}
uint32_t temperatureToColor(float temp) {
  temp = constrain(temp, 10.0, 30.0);

  int red, green, blue;

  if (temp <= 20.0) {
    float ratio = (temp - 10.0) / 10.0; 
    red = 255 * ratio;
    green = 255 * ratio;
    blue = 255 * (1.0 - ratio);
  } else {
    float ratio = (temp - 20.0) / 10.0;
    red = 255;
    green = 255 * (1.0 - ratio);
    blue = 0;
  }

  return pixels.Color(red, green, blue);
}

void oledDraw() {
  u8g.setFont(u8g_font_unifont);

  int commaIndex = formattedTime.indexOf(',');
  String dayStr = formattedTime.substring(0, commaIndex);
  String dateStr = formattedTime.substring(commaIndex + 2, commaIndex + 12); 
  String tempStr = String(temperature, 2) + " oC";
  int spaceIndex = formattedTime.indexOf(' ', commaIndex + 2); 
  String timeStr = formattedTime.substring(spaceIndex + 1, spaceIndex + 6); 

  u8g.firstPage();
  do {
    u8g.drawStr(0, 20, dayStr.c_str());
    u8g.drawStr(0, 40, dateStr.c_str());
    u8g.drawStr(0, 60, tempStr.c_str());

    int screenWidth = 128;
    int timeWidth = u8g.getStrWidth(timeStr.c_str());
    u8g.drawStr(screenWidth - timeWidth, 20, timeStr.c_str()); 
  } while (u8g.nextPage());
}

void servoWrite(float temperature) {
  int servoAngle = map(temperature, 20, 30, 0, 179); 
  myservo.write(servoAngle);
}
