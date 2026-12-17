#include <Arduino.h>
#include <Wire.h>
#include <DHT.h>
#include <Adafruit_AHTX0.h>
#include <DFRobot_ENS160.h>
#include <math.h>

// Pines usados por el conexionado del proyecto.
constexpr uint8_t DHT_PIN = 4;
constexpr uint8_t I2C_SDA_PIN = 8;
constexpr uint8_t I2C_SCL_PIN = 9;
constexpr uint8_t ENS160_ADDRESS = 0x53; // SDO a VCC

constexpr uint32_t DHT_INTERVAL_MS = 2000;
constexpr uint32_t SENSOR_INTERVAL_MS = 1000;

DHT dht(DHT_PIN, DHT22);
Adafruit_AHTX0 aht;
DFRobot_ENS160_I2C ens160(&Wire, ENS160_ADDRESS);

bool ahtAvailable = false;
bool ensAvailable = false;
uint32_t lastDhtRead = 0;
uint32_t lastSensorRead = 0;
float tempDht = NAN;
float humDht = NAN;
float tempAht = NAN;
float humAht = NAN;
uint16_t eco2 = 0;
uint8_t ensStatus = 255;

void readDht() {
  tempDht = dht.readTemperature();
  humDht = dht.readHumidity();
}

void readAht() {
  if (!ahtAvailable) return;

  sensors_event_t humidityEvent;
  sensors_event_t temperatureEvent;
  if (aht.getEvent(&humidityEvent, &temperatureEvent)) {
    tempAht = temperatureEvent.temperature;
    humAht = humidityEvent.relative_humidity;
  } else {
    tempAht = NAN;
    humAht = NAN;
  }
}

void readEns160() {
  if (!ensAvailable) return;

  if (!isnan(tempAht) && !isnan(humAht)) {
    ens160.setTempAndHum(tempAht, humAht);
  }
  ensStatus = ens160.getENS160Status();
  eco2 = ens160.getECO2();
}

void printSensorStatus() {
  Serial.println("\n--- Lecturas de sensores ---");

  if (isnan(tempDht) || isnan(humDht)) {
    Serial.println("DHT22 (GPIO 4): ERROR de lectura");
  } else {
    Serial.printf("DHT22:  %.2f C | %.2f %%\n", tempDht, humDht);
  }

  if (!ahtAvailable) {
    Serial.println("AHT21:  NO DETECTADO (I2C 0x38)");
  } else if (isnan(tempAht) || isnan(humAht)) {
    Serial.println("AHT21:  ERROR de lectura");
  } else {
    Serial.printf("AHT21:  %.2f C | %.2f %%\n", tempAht, humAht);
  }

  if (!ensAvailable) {
    Serial.println("ENS160: NO DETECTADO (I2C 0x53)");
  } else {
    Serial.printf("ENS160: %u ppm eCO2 | estado %u", eco2, ensStatus);
    switch (ensStatus) {
      case 0: Serial.println(" (normal)"); break;
      case 1: Serial.println(" (calentamiento)"); break;
      case 2: Serial.println(" (arranque inicial)"); break;
      case 3: Serial.println(" (salida no valida)"); break;
      default: Serial.println(" (desconocido)"); break;
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\nPrueba de sensores ESP32-S3");
  Serial.println("Wi-Fi, AP y servidor web desactivados.");

  dht.begin();
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

  ahtAvailable = aht.begin(&Wire);
  Serial.println(ahtAvailable ? "AHT21 detectado." : "AHT21 no detectado.");

  const int ensResult = ens160.begin();
  ensAvailable = (ensResult == NO_ERR);
  Serial.printf("ENS160 %s (resultado begin: %d).\n",
                ensAvailable ? "detectado" : "no detectado", ensResult);

  if (!ensAvailable) {
    // La libreria DFRobot inicializa Wire.begin() internamente. Reaplicar los
    // pines configurados para dejar el bus I2C en el conexionado de este proyecto.
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    ahtAvailable = aht.begin(&Wire);
    Serial.println(ahtAvailable ? "AHT21 reiniciado tras iniciar el bus I2C." : "AHT21 sigue sin detectarse.");
  }

  Serial.println("Las lecturas apareceran cada segundo; el DHT22 se lee cada 2 s.");
}

void loop() {
  const uint32_t now = millis();

  if (now - lastDhtRead >= DHT_INTERVAL_MS) {
    lastDhtRead = now;
    readDht();
  }

  if (now - lastSensorRead >= SENSOR_INTERVAL_MS) {
    lastSensorRead = now;
    readAht();
    readEns160();
    printSensorStatus();
  }

  delay(2);
}

