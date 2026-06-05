
// base class GxEPD2_GFX can be used to pass references or pointers to the display instance as parameter, uses ~1.2k more code
// enable or disable GxEPD2_GFX base class
#define ENABLE_GxEPD2_GFX 0

#include <GxEPD2_BW.h>
#include <GxEPD2_3C.h>
#include <Fonts/FreeMonoBold9pt7b.h>
#include <Fonts/FreeMonoBold12pt7b.h>
#include <Fonts/Org_01.h>
#include "icons.h"
#include "meteo.h"
#include <ESP8266WiFi.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h> 
#include <WiFiClient.h> 
#include <Arduino_JSON.h>
#include <Adafruit_BMP280.h>
#include <Adafruit_AHTX0.h>
#include "utils.h"
#include "verdanabUkr12.h"

// ESP8266 CS(SS)=15,SCL(SCK)=14,SDA(MOSI)=13,BUSY=16,RES(RST)=5,DC=4
#define CS_PIN (15)
#define BUSY_PIN (12)
#define RES_PIN (5)
#define DC_PIN (4)

#define SDA_PIN D3   // наприклад GPIO12
#define SCL_PIN D4  // наприклад GPIO13

Adafruit_BMP280 bmp; // I2C
Adafruit_AHTX0 aht;

// 1.54'' EPD Module
//GxEPD2_BW<GxEPD2_154_D67, GxEPD2_154_D67::HEIGHT> display(GxEPD2_154_D67(/*CS=5*/ CS_PIN, /*DC=*/ DC_PIN, /*RES=*/ RES_PIN, /*BUSY=*/ BUSY_PIN)); // GDEH0154D67 200x200, SSD1681

// 2.13'' EPD Module
//GxEPD2_BW<GxEPD2_213_BN, GxEPD2_213_BN::HEIGHT> display(GxEPD2_213_BN(/*CS=5*/ CS_PIN, /*DC=*/ DC_PIN, /*RES=*/ RES_PIN, /*BUSY=*/ BUSY_PIN)); // DEPG0213BN 122x250, SSD1680
//GxEPD2_3C<GxEPD2_213_Z98c, GxEPD2_213_Z98c::HEIGHT> display(GxEPD2_213_Z98c(/*CS=5*/ CS_PIN, /*DC=*/ DC_PIN, /*RES=*/ RES_PIN, /*BUSY=*/ BUSY_PIN)); // GDEY0213Z98 122x250, SSD1680

// 2.9'' EPD Module
//GxEPD2_BW<GxEPD2_290_BS, GxEPD2_290_BS::HEIGHT> display(GxEPD2_290_BS(/*CS=5*/ CS_PIN, /*DC=*/ DC_PIN, /*RES=*/ RES_PIN, /*BUSY=*/ BUSY_PIN)); // DEPG0290BS 128x296, SSD1680
//GxEPD2_3C<GxEPD2_290_C90c, GxEPD2_290_C90c::HEIGHT> display(GxEPD2_290_C90c(/*CS=5*/ CS_PIN, /*DC=*/ DC_PIN, /*RES=*/ RES_PIN, /*BUSY=*/ BUSY_PIN)); // GDEM029C90 128x296, SSD1680

// 3.7'' EPD Module
GxEPD2_BW<GxEPD2_370_GDEY037T03, GxEPD2_370_GDEY037T03::HEIGHT> display(GxEPD2_370_GDEY037T03(/*CS=5*/ CS_PIN, /*DC=*/ DC_PIN, /*RES=*/ RES_PIN, /*BUSY=*/ BUSY_PIN)); // GDEY037T03 240x416, UC8253

// 4.2'' EPD Module
//GxEPD2_BW<GxEPD2_420_GDEY042T81, GxEPD2_420_GDEY042T81::HEIGHT> display(GxEPD2_420_GDEY042T81(/*CS=5*/ CS_PIN, /*DC=*/ DC_PIN, /*RES=*/ RES_PIN, /*BUSY=*/ BUSY_PIN)); // 400x300, SSD1683
//GxEPD2_3C<GxEPD2_420c_GDEY042Z98, GxEPD2_420c_GDEY042Z98::HEIGHT> display(GxEPD2_420c_GDEY042Z98(/*CS=5*/ CS_PIN, /*DC=*/ DC_PIN, /*RES=*/ RES_PIN, /*BUSY=*/ BUSY_PIN)); // 400x300, SSD1683


const char* ssid = "Acraft";
const char* pass = "12345678";

String jsonBuffer;
String endpoint;

struct RTCData
{
  uint32_t crc32;
  uint32_t bootCount;
  uint16_t dtime;
};


int timeInt;
RTCData rtc;


#define DAYS 5   // 5 days weather

int weather_code[DAYS];
float temp_max[DAYS];
float temp_min[DAYS];

int temp_max_int[DAYS];
int temp_min_int[DAYS];
float daylight[DAYS];
String dayly_data[DAYS];

float temp_out;
int hum_out;
float pres_out;

String voltage="";
String sun_rise;
String sun_set;
String day_long;
String last_update;
const char* directions[] = {"N","NE","E","SE","S","SW","W","NW"};
String wind;
int isDay;
String bmpTemp="n/a";
String bmpPress="n/a";
String ahtHum="n/a";

String getWindDir(int deg) {
  int index = (int)((deg + 22.5) / 45.0) % 8;
  return directions[index];
}

int weather_icon=0;


void drawCenteredXY(String text, int centerX, int centerY) {
  int16_t x1, y1;
  uint16_t w, h;

  display.getTextBounds(text.c_str(), 0, 0, &x1, &y1, &w, &h);

  int x = centerX - (w / 2) - x1;
  int y = centerY - (h / 2) - y1;

  display.setCursor(x, y);
  display.print(text);
}


void setCenteredXY(String text, int centerX, int centerY) {
  int16_t x1, y1;
  uint16_t w, h;

  display.getTextBounds(text.c_str(), 0, 0, &x1, &y1, &w, &h);

  int x = centerX - (w / 2) - x1;
  int y = centerY - (h / 2) - y1;

  display.setCursor(x, y);
  
}

String httpGETRequest(const char* serverName) 
{
  WiFiClient client;
  HTTPClient http;
  // Your Domain name with URL path or IP address with path
  http.begin(client, serverName);
  // Send HTTP POST request
  int httpResponseCode = http.GET();
  String payload = "{}";
  if (httpResponseCode > 0) {
    Serial.print("HTTP Response code: ");
    Serial.println(httpResponseCode);
    payload = http.getString();
  }
  else {
    Serial.print("Error code: ");
    Serial.println(httpResponseCode);
  }
  // Free resources
  http.end();   
  return payload;
}

void getIndoor(){
  Wire.begin(SDA_PIN, SCL_PIN);  // <-- тут задаєш свої піни

 bool bmp_ok = false;

for (int i = 0; i < 5; i++) {
  if (bmp.begin()) {
    bmp_ok = true;
    break;
  }
  Serial.println("Retry BMP280...");
  delay(500);
}

if (!bmp_ok) {
  Serial.println("BMP280 not found after retries");
}

bool aht_ok = false;

for (int i = 0; i < 5; i++) {
  if (aht.begin()) {
    aht_ok = true;
    break;
  }
  Serial.println("Retry AHT20...");
  delay(500);
}

if (!aht_ok) {
  Serial.println("AHT20 not found after retries");
}

if(bmp_ok) {
  Serial.print("Temp: ");
  Serial.println(bmp.readTemperature());
  bmpTemp = String(bmp.readTemperature(),1);

  Serial.print("Pressure: ");
  Serial.println(bmp.readPressure());
  bmpPress = String(bmp.readPressure()/100,1);
}

if(aht_ok) {
  // AHT20
  sensors_event_t humidity, temp;
  aht.getEvent(&humidity, &temp);

  Serial.print("Temp AHT: ");
  Serial.println(temp.temperature);

  Serial.print("Humidity: ");
  Serial.println(humidity.relative_humidity);
  ahtHum = String(humidity.relative_humidity,0);
}
  Serial.println("----");
}

void getOutdoor()
{
  //endpoint = "http://api.open-meteo.com/v1/forecast?latitude=50.4547&longitude=30.5238&daily=weather_code,temperature_2m_max,temperature_2m_min,sunrise,sunset,daylight_duration&current=temperature_2m,relative_humidity_2m,is_day,weather_code,surface_pressure&timezone=auto&forecast_days=3";
  endpoint = "http://api.open-meteo.com/v1/forecast?latitude=50.4547&longitude=30.5238&daily=weather_code,temperature_2m_max,temperature_2m_min,sunrise,sunset,daylight_duration&current=temperature_2m,is_day,wind_speed_10m,wind_direction_10m,weather_code,relative_humidity_2m,surface_pressure&timezone=auto";
  jsonBuffer = httpGETRequest(endpoint.c_str());
     
  if(jsonBuffer == "{}") return;
  JSONVar doc = JSON.parse(jsonBuffer);

  if (JSON.typeof(doc) == "undefined") {
    Serial.println("JSON parse error");
    return;
  }

  // 👉 заходимо в daily
  JSONVar daily = doc["daily"];

  JSONVar current = doc["current"];
  
  int curr_wcode = (int)current["weather_code"];
  float curr_temp = (double)current["temperature_2m"];
  int curr_humidity = (int)current["relative_humidity_2m"];
  float curr_pressure = (double)current["surface_pressure"];
  int curr_wind_dir = (int)current["wind_direction_10m"];
  int curr_wind_speed = (int)current["wind_speed_10m"];
  int curr_isday = (int)current["is_day"];
  String tmp = (String) current["time"];
  String cyear = tmp.substring(0,4);
  String cday   = tmp.substring(8, 10);
String cmonth = tmp.substring(5, 7);
String ctime  = tmp.substring(11, 16);
isDay = curr_isday;

int cdayofWeek = getDayOfWeek(cyear.toInt(),cmonth.toInt(),cday.toInt());

  


  last_update = String(days[cdayofWeek]) + "," + cday + "/" + cmonth + " " + ctime;
   timeInt = ctime.substring(0, 2).toInt() * 100 +
              ctime.substring(3, 5).toInt();

  temp_out = curr_temp;
  hum_out = curr_humidity;
  pres_out = curr_pressure;

  wind = getWindDir(curr_wind_dir) +" "+curr_wind_speed + "m/s";
  
  weather_icon=mapIconFromMeteo(curr_wcode, curr_isday);
  
    for (int i = 0; i < DAYS; i++) {
    weather_code[i] = (int)daily["weather_code"][i];
    temp_max[i]     = (double)daily["temperature_2m_max"][i];
    temp_max_int[i]    = floor(temp_max[i]);
    temp_min[i]     = (double)daily["temperature_2m_min"][i];
    temp_min_int[i]    = floor(temp_min[i]);
    daylight[i]     = (double)daily["daylight_duration"][i];
    dayly_data[i]   = (String)daily["time"][i];
  }

  // 👉 перевірка
 /* for (int i = 0; i < DAYS; i++) {
    Serial.println("-----");
    Serial.print("Day "); Serial.println(i);

    Serial.print("Weather: ");
    Serial.println(weather_code[i]);

    Serial.print("Max: ");
    Serial.println(temp_max[i]);

    Serial.print("Min: ");
    Serial.println(temp_min[i]);
  }
   */ 

  int totalSec = (int)daylight[0];

  int hours = totalSec / 3600;
  int minutes = (totalSec % 3600) / 60;

  Serial.print("Daylight: ");
  Serial.print(hours);
  Serial.print("h ");
  Serial.print(minutes);
  Serial.println("m");

  tmp  = (String)daily["sunrise"][0];
  sun_rise = tmp.substring(11, 16);
  tmp = (String)daily["sunset"][0];
  sun_set = tmp.substring(11, 16);

// Формування рядка
 day_long = String(hours) + "h" + String(minutes) + "m";
 

}

uint32_t calculateCRC32(const uint8_t *data, size_t length)
{
  uint32_t crc = 0xFFFFFFFF;

  while (length--)
  {
    uint8_t c = *data++;

    for (uint32_t i = 0x80; i > 0; i >>= 1)
    {
      bool bit = crc & 0x80000000;

      if (c & i) bit = !bit;

      crc <<= 1;

      if (bit) crc ^= 0x04C11DB7;
    }
  }

  return crc;
}



void DashBoard()
{ display.setRotation(1);
  display.setTextColor(GxEPD_BLACK);
  
  display.setFullWindow();
  display.firstPage();
  do
  {
    display.fillScreen(GxEPD_WHITE);

  //Temperature,Humidity and Pressure Icons
    display.drawBitmap(99, 99, image_temperature48_bits, 24, 24, GxEPD_BLACK);
    display.drawBitmap(97, 123, image_humidity48_bits, 24, 24, GxEPD_BLACK);
    display.drawBitmap(98, 148, image_pressure48_bits, 24, 24, GxEPD_BLACK);

  //Static icons and lines

    display.drawBitmap(126, 14, image_house64_bits, 64, 64, GxEPD_BLACK);
    display.drawBitmap(359, 75, image_sunset_bits, 32, 32, GxEPD_BLACK);
    display.drawBitmap(231, 75, image_sunrise__4__bits, 32, 32, GxEPD_BLACK);
    display.drawBitmap(234, 136, image_wind_bits, 32, 32, GxEPD_BLACK);

    display.drawLine(276, 101, 348, 101, GxEPD_BLACK);
    display.drawLine(108, 8, 108, 92, GxEPD_BLACK);


  // City name
display.setTextColor(GxEPD_BLACK);
display.setTextSize(2);
display.setTextWrap(false);
display.setFont(&FreeMonoBold12pt7b);
String msg = "Київ";
display.setFont(&verdanabUkr12);


display.setCursor(241, 36);
display.print(String(Utf8win1251(msg.c_str())));
//display.print("Kyiv");
// Last update
display.setTextSize(1);
display.setCursor(185, 67);
display.print(last_update);

//Current weather Icon 96x96
display.drawBitmap(6, 2, weather_icon96[weather_icon], 96, 96, GxEPD_BLACK);

//5 days weather icons 48x48
display.drawBitmap(22, 182, weather_icon48[mapIconFromMeteo(weather_code[0],1)], 48, 48, GxEPD_BLACK);
display.drawBitmap(95, 182, weather_icon48[mapIconFromMeteo(weather_code[1],1)], 48, 48, GxEPD_BLACK);
display.drawBitmap(179, 182, weather_icon48[mapIconFromMeteo(weather_code[2],1)], 48, 48, GxEPD_BLACK);
display.drawBitmap(264, 182, weather_icon48[mapIconFromMeteo(weather_code[3],1)], 48, 48, GxEPD_BLACK);
display.drawBitmap(349, 182, weather_icon48[mapIconFromMeteo(weather_code[4],1)], 48, 48, GxEPD_BLACK);


// SunRise, SunSet,DayLong

display.setTextSize(1);
display.setFont(&FreeMonoBold12pt7b);

display.setCursor(212, 124);
display.print(sun_rise);

display.setCursor(341, 124);
display.print(sun_set);

display.setCursor(270, 95);
display.print(day_long);

//Days date and temperature max/min
display.setTextSize(2);
display.setFont(&Org_01);

//Day0
String year  = dayly_data[0].substring(0, 4);
String month = dayly_data[0].substring(5, 7);
String day   = dayly_data[0].substring(8, 10);

String dateFormatted = day + "/" + month;
display.setCursor(14, 184);
display.print(dateFormatted);
display.setCursor(10, 232);
String ctemp = "";
ctemp += temp_max_int[0];
ctemp += "/";
ctemp += temp_min_int[0];
drawCenteredXY(ctemp,42,232);
//display.print(temp_max_int[0]);display.print("/");display.print(temp_min_int[0]);

//Day1
year  = dayly_data[1].substring(0, 4);
month = dayly_data[1].substring(5, 7);
day   = dayly_data[1].substring(8, 10);
dateFormatted = day + "/" + month;
display.setCursor(96, 184);
display.print(dateFormatted);

 ctemp = "";
ctemp += temp_max_int[1];
ctemp += "/";
ctemp += temp_min_int[1];
drawCenteredXY(ctemp,126,232);

//display.setCursor(87, 232);
//display.print(temp_max_int[1]);display.print("/");display.print(temp_min_int[1]);



//Day2

year  = dayly_data[2].substring(0, 4);
month = dayly_data[2].substring(5, 7);
day   = dayly_data[2].substring(8, 10);
dateFormatted = day + "/" + month;
display.setCursor(178, 184);
display.print(dateFormatted);
//display.setCursor(172, 232);

ctemp = "";
ctemp += temp_max_int[2];
ctemp += "/";
ctemp += temp_min_int[2];
drawCenteredXY(ctemp,210,232);
//display.print(temp_max_int[2]);display.print("/");display.print(temp_min_int[2]);

//Day3

year  = dayly_data[3].substring(0, 4);
month = dayly_data[3].substring(5, 7);
day   = dayly_data[3].substring(8, 10);

dateFormatted = day + "/" + month;
display.setCursor(263, 184);
display.print(dateFormatted);

ctemp = "";
ctemp += temp_max_int[3];
ctemp += "/";
ctemp += temp_min_int[3];
drawCenteredXY(ctemp,294,232);
//display.setCursor(264, 232);
//display.print(temp_max_int[3]);display.print("/");display.print(temp_min_int[3]);

//Day4

year  = dayly_data[4].substring(0, 4);
month = dayly_data[4].substring(5, 7);
day   = dayly_data[4].substring(8, 10);

dateFormatted = day + "/" + month;
display.setCursor(348, 184);
display.print(dateFormatted);

ctemp = "";
ctemp += temp_max_int[4];
ctemp += "/";
ctemp += temp_min_int[4];
drawCenteredXY(ctemp,378,232);
//display.setCursor(352, 232);
//display.print(temp_max_int[4]);display.print("/");display.print(temp_min_int[4]);

// Outdoor

//display.setTextSize(3);
display.setFont(&Org_01);
display.setTextSize(4);

//display.setCursor(22, 113);
ctemp = String(temp_out,1);
drawCenteredXY(ctemp,54,113);
//display.print(temp_out, 1);
//display.setCursor(38, 137);
//display.print(hum_out);
display.setTextSize(3);
ctemp = String(hum_out);
drawCenteredXY(ctemp,54,137);

ctemp = String(pres_out,1);
drawCenteredXY(ctemp,54,162);



// Indoor
//display.setCursor(128, 109);
display.setTextSize(4);
drawCenteredXY(bmpTemp,165,113);
display.setTextSize(3);
drawCenteredXY(ahtHum,165,137);
drawCenteredXY(bmpPress,165,162);


// Wind speed m/s
display.setTextSize(1);
display.setFont(&FreeMonoBold12pt7b);
display.setCursor(281, 158);
display.print(wind);
display.drawLine(4, 173, 413, 173, GxEPD_BLACK);
display.drawBitmap(384, 5, image_battery_empty, 24, 16, GxEPD_BLACK);
display.setFont(&Org_01);
display.setTextSize(1);
display.setCursor(390, 14);
display.print(voltage);
 }
  while (display.nextPage());
}

uint8_t firstBoot=0;

void setup()
{
   Serial.begin(115200);
   delay(2000);

   voltage = String(readBatteryPercent());
   Serial.print("Volage in %");
   Serial.println(voltage);
   if (!ESP.rtcUserMemoryRead(0, (uint32_t*)&rtc, sizeof(rtc)))
  {
    Serial.println("RTC read failed");
    memset(&rtc, 0, sizeof(rtc));
  }

  uint32_t crc =
    calculateCRC32(
      (uint8_t*)&rtc + sizeof(rtc.crc32),
      sizeof(rtc) - sizeof(rtc.crc32)
    );

  if (crc != rtc.crc32)
  {
    Serial.println("RTC reset");
    firstBoot=1;
    rtc.bootCount = 0;
    Serial.println("First Boot");
    delay(1000);
  }

  rtc.bootCount++;

  Serial.print("Boot: ");
  Serial.println(rtc.bootCount);
  Serial.println("Normal WiFi connect");
  

    WiFi.begin(ssid, pass);
    if(WiFi.waitForConnectResult() == -1)
     { Serial.println("Wifi connection timeout");
        Serial.println("Go to sleep on 60 sec");
        ESP.deepSleep(1e6*60);
       }
 
 
  delay(1000);
  //display.init(115200,true,50,false);
   getOutdoor();
   getIndoor();

   //read battery

   
   
   if(rtc.dtime !=timeInt) {
    display.init(115200,true,50,false);
   DashBoard();
   display.hibernate();
   
  }
   else 
   {
    Serial.println("Skip this sync");
   }

  
   rtc.dtime = timeInt;
   rtc.crc32 =
    calculateCRC32(
      (uint8_t*)&rtc + sizeof(rtc.crc32),
      sizeof(rtc) - sizeof(rtc.crc32)
    );

  if (!ESP.rtcUserMemoryWrite(0, (uint32_t*)&rtc, sizeof(rtc)))
  {
    Serial.println("RTC write failed");
  }

  
  ESP.deepSleep(1e6*180);
}


void loop() {
  // put your main code here, to run repeatedly:
}