#include <WiFi.h>
#include <PubSubClient.h>
#include <HardwareSerial.h>


WiFiClient espClient;
PubSubClient client(espClient);

const char* ssid = "Draco";
const char* password = "Michina@Draco/Lucky1215";

const char* mqtt_server = "38.250.161.119";
const int   mqtt_port   = 1883;
const char* mqtt_user   = "kitzer_esp32";
const char* mqtt_pass   = "Sys-BrokerM25";
const char* client_id   = "ESP32-QR";
const char* topic_qr    = "esp32/node/data";

SemaphoreHandle_t SemaforoQR;

//Millis
String ultimoQR = "";
unsigned long ultimaLectura = 0;
const unsigned long tiempoAntirebote = 3000; // 3 segundos (ajústalo)


void setup() {
  Serial.begin(115200);
  Serial1.begin(9600, SERIAL_8N1, 21, 19);

  Serial.print("Conectando WiFi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(300);
  }
  Serial.println("\nWiFi conectado!");

  client.setServer(mqtt_server, mqtt_port);

  while (!client.connected()) {
    Serial.println("Conectando al broker MQTT...");
    if (client.connect(client_id, mqtt_user, mqtt_pass)) {
      Serial.println("MQTT conectado!");
    } else {
      Serial.print("Error MQTT, rc=");
      Serial.println(client.state());
      delay(2000);
    }
  }

  SemaforoQR = xSemaphoreCreateBinary();
  xSemaphoreTake(SemaforoQR, 1);
  xSemaphoreGive(SemaforoQR);

  xTaskCreate(Cliente, "Ejecucion del servidor MQTT", 2048, NULL, 1, NULL);
  xTaskCreate(LecturaQR, "Lectura del sensor", 2048, NULL, 2, NULL);
}

void Cliente(void *parameter){
  while(1){
    client.loop();
    Ticks(250);
  }
}

void LecturaQR(void *parameter){
  while(1){
    
    if (Serial1.available()) {

      String qrData = Serial1.readString();
      qrData.trim();

      if (qrData.length() > 0) {

        unsigned long ahora = millis();

        // 1️⃣ Verifica si es duplicado
        if (qrData == ultimoQR && (ahora - ultimaLectura) < tiempoAntirebote) {
          Serial.println("Duplicado ignorado.");
          Ticks(200);
          continue; // Lo salta
        }

        // 2️⃣ Aceptar el QR (no es duplicado o ya pasó el tiempo)
        ultimoQR = qrData;
        ultimaLectura = ahora;

        if(xSemaphoreTake(SemaforoQR, portMAX_DELAY) == pdTRUE){

          Serial.print("QR leído: ");
          Serial.println(qrData);

          String payload = "{";
          payload += "\"estacionamiento\": 1,";
          payload += "\"estado\": \"Entrada\",";
          payload += "\"usuario\": " + qrData;  // <-- SIN comillas
          payload += "}";

          client.publish(topic_qr, payload.c_str());

          xSemaphoreGive(SemaforoQR);
        }
      }
    }
    Ticks(100);
  }
}


void Ticks(int parameter){
	vTaskDelay( parameter / portTICK_PERIOD_MS );
}

void loop() {}

