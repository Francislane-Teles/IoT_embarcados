/*
 * Título: Sistema de Controle de Casa Inteligente com ESP-RainMaker
 * Placa: Franzininho WiFi LAB01
 * Linguagem: C++ (Framework Arduino)
 */

#include "RMaker.h"
#include "WiFi.h"
#include "WiFiProv.h"
#include <DHT.h>
#include <Adafruit_NeoPixel.h>

// --- Configurações de Hardware ---
const int PIN_RGB = 18;       // LED RGB da Franzininho WiFi
const int PIN_LED_AC = 4;     // Simula Ar-condicionado
const int PIN_PIR = 12;       // Sensor de Movimento
const int PIN_DHT = 11;       // Sensor DHT11/22
const int NUM_PIXELS = 1;     // A placa possui 1 LED RGB endereçável

// --- Instâncias e Objetos ---
DHT dht(PIN_DHT, DHT11);
Adafruit_NeoPixel rgb(NUM_PIXELS, PIN_RGB, NEO_GRB + NEO_KHZ800);

// Dispositivos do RainMaker
static LightBulb minha_luz("Luz Principal"); 
static TemperatureSensor sensor_temp("Temperatura");

// --- Função de Callback (Quando você muda algo no App) ---
void write_callback(Device *device, Param *param, const ParamVal &val, void *priv_data, write_ctx_t *ctx) {
  const char *device_name = device->getDeviceName();
  const char *param_name = param->getParamName();

  if (strcmp(param_name, "Power") == 0) {
    if (val.val.b) {
       rgb.setPixelColor(0, rgb.Color(255, 255, 255)); // Liga Branco
    } else {
       rgb.setPixelColor(0, 0); // Desliga
    }
    rgb.show();
  }
}

void setup() {
  Serial.begin(115200);
  
  // Inicializa Hardware
  pinMode(PIN_LED_AC, OUTPUT);
  pinMode(PIN_PIR, INPUT);
  dht.begin();
  rgb.begin();
  rgb.show(); // Inicia desligado

  // 1. Inicializa o Nó RainMaker
  Node meu_no = RMaker.initNode("Casa Inteligente Franzininho");

  // 2. Configura o Dispositivo de Luz (com suporte a brilho e cor)
  minha_luz.addCB(write_callback);
  meu_no.addDevice(minha_luz);

  // 3. Configura o Sensor de Temperatura
  meu_no.addDevice(sensor_temp);

  // 4. Inicia o RainMaker e o Provisionamento via Bluetooth
  RMaker.start();
  WiFiProv.beginProvisioning(WIFI_PROV_SCHEME_BLE, WIFI_PROV_EVENT_HB_LO, WIFI_PROV_STRATEGY_DEFAULT, "FRANZININHO_HOME", "12345678");
}

void loop() {
  // Leituras locais
  float t = dht.readTemperature();
  int movimento = digitalRead(PIN_PIR);

  // Automação de Temperatura (Ar-Condicionado Simulado)
  if (!isnan(t)) {
    if (t > 26.0) {
      digitalWrite(PIN_LED_AC, HIGH);
    } else {
      digitalWrite(PIN_LED_AC, LOW);
    }
  }

  // Automação de Presença
  if (movimento == HIGH) {
    Serial.println("Movimento detectado!");
    // Lógica adicional de automação pode ser inserida aqui
  }

  // Atualiza o App a cada 10 segundos
  static unsigned long delay_envio = 0;
  if (millis() - delay_envio > 10000) {
    sensor_temp.updateAndReportParam("Temperature", t);
    delay_envio = millis();
  }
}
