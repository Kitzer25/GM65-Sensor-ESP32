#include <WiFi.h>
#include <PubSubClient.h>

WiFiClient espClient;
PubSubClient client(espClient);

const char* ssid = "Draco";
const char* password = "Michina@Draco/Lucky1215";

const char* mqtt_server = "38.250.161.119";
const int   mqtt_port   = 1883;
const char* mqtt_user   = "kitzer_esp32";
const char* mqtt_pass   = "Sys-BrokerM25";
const char* client_id   = "ESP32-TEST";
const char* topic_qr    = "esp32/node/data";

void setup() {
  Serial.begin(115200);

  Serial.println("Conectando WiFi...");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(300);
  }
  Serial.println("\nWiFi conectado!");

  client.setServer(mqtt_server, mqtt_port);

  Serial.println("Conectando a MQTT...");
  while (!client.connected()) {
    if (client.connect(client_id, mqtt_user, mqtt_pass)) {
      Serial.println("MQTT conectado!");
    } else {
      Serial.print("Error MQTT, rc=");
      Serial.println(client.state());
      delay(2000);
    }
  }

  Serial.println("Escribe cualquier texto en la consola y se enviará un JSON de prueba.");
}

void loop() {
  client.loop();

  // Si se escribe algo por consola, enviar JSON
  if (Serial.available()) {

    String entrada = Serial.readStringUntil('\n');
    entrada.trim();

    if (entrada.length() > 0) {
      Serial.print("Enviando JSON de prueba por MQTT... ");

      // JSON solicitado
      String json = "{";
      json += "\"estacionamiento\": 2,";
      json += "\"estado\": \"Entrada\",";
      json += "\"usuario\": {";
      json += "   \"dni\": \"77777777\",";
      json += "   \"nombre\": \"Juan\",";
      json += "   \"apellido\": \"Gomez\",";
      json += "   \"placa\": \"VGT-777\"";
      json += "}";
      json += "}";

      client.publish(topic_qr, json.c_str());

      Serial.println("OK!");
      Serial.println("JSON enviado:");
      Serial.println(json);
    }
  }

  delay(100);
}
