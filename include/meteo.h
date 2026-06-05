int mapIconFromMeteo(int code, int isDay) {
  

  // 0: Clear sky
  if (code == 0) return isDay ? 0 : 1;

  // 1-2: Mainly clear, partly cloudy
  if (code == 1 || code == 2) return isDay ? 4 : 5;

  // 3: Overcast
  if (code == 3) return 2;

  // 45,48: Fog / depositing rime fog
  if (code == 45 || code == 48) return 3;

  // 51-57: Drizzle (incl freezing drizzle) -> treat as showers
  if (code >= 51 && code <= 57) return isDay ? 7 : 8;

  // 61-65: Rain
  if (code >= 61 && code <= 65) return 6;

  // 66-67: Freezing rain -> sleet icon (closest you have)
  if (code == 66 || code == 67) return 12;

  // 71-77: Snow fall / snow grains
  if (code >= 71 && code <= 77) return 9;

  // 80-82: Rain showers
  if (code >= 80 && code <= 82) return isDay ? 7 : 8;

  // 85-86: Snow showers
  if (code == 85 || code == 86) return 9;

  // 95: Thunderstorm (slight/moderate)
  // 96-99: Thunderstorm with hail
  if (code == 95 || code == 96 || code == 99) return 11;

  return 2;
}

/*const char* const days[] PROGMEM = {
  "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"
};
*/
const char* const days[] PROGMEM = {
  "Нд", "Пн", "Вт", "Ср", "Чт", "Пт", "Сб"
};

int getDayOfWeek(int y, int m, int d) {
  if (m < 3) {
    m += 12;
    y -= 1;
  }
  int K = y % 100;
  int J = y / 100;

  int h = (d + 13*(m + 1)/5 + K + K/4 + J/4 + 5*J) % 7;

  // 0 = Saturday, 1 = Sunday, ...
  int day = (h + 6) % 7; // тепер 0 = Sunday

  return day;
}

int voltageToPercent(float v) {

  const int SIZE = 14;

  float voltage[SIZE] = {
    4.20, 4.15, 4.10, 4.05, 4.00,
    3.95, 3.90, 3.85, 3.80, 3.75,
    3.70, 3.60, 3.50, 3.40
  };

  int percent[SIZE] = {
    100, 95, 90, 85, 80,
    70, 60, 50, 40, 30,
    20, 10, 5, 0
  };

  // вище максимуму
  if (v >= voltage[0]) return 100;

  // нижче мінімуму
  if (v <= voltage[SIZE - 1]) return 0;

  // пошук інтервалу + лінійна інтерполяція
  for (int i = 0; i < SIZE - 1; i++) {
    if (v <= voltage[i] && v > voltage[i + 1]) {

      float v1 = voltage[i];
      float v2 = voltage[i + 1];
      int p1 = percent[i];
      int p2 = percent[i + 1];

      float p = p1 + (v - v1) * (p2 - p1) / (v2 - v1);
      return (int)p;
    }
  }

  return 0;
}

float readBatteryVoltage() {
  const int samples = 10;
  int adcSum = 0;

  for (int i = 0; i < samples; i++) {
    adcSum += analogRead(A0);
    delay(5);
  }

  float adcAvg = adcSum / (float)samples;

  float vAdc = adcAvg * (3.2 / 1023.0); // або 3.3
  //float vIn = vAdc * ((100.0 + 180.0) / 180.0);
  float vIn = vAdc * 3.9;

  return vIn;
}

int readBatteryPercent() {
  float v = readBatteryVoltage();
  return voltageToPercent(v);
}
