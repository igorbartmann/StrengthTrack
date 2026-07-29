// External Libraries.
#include "HX711.h"
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>

// Libraries Objects.
HX711 loadcell;
LiquidCrystal_I2C lcd(0x27,16,2);

WiFiClientSecure esp_client;
PubSubClient MQTT(esp_client);

// WI-FI (login) Variables.
const char *WIFI_SSID = "Wokwi-GUEST";
const char *WIFI_PASSWORD = "";

// Broker MQTT (HiveMQ) Variables.
const char *BROKER_MQTT_URL = "";
#define BROKER_MQTT_PORT 0
#define BROKER_MQTT_CLIENT_ID ""
#define BROKER_MQTT_CLIENT_USER ""
#define BROKER_MQTT_CLIENT_PASSWORD ""
#define BROKER_MQTT_TOPIC_PUBLISH_LOAD ""

static const char *root_ca PROGMEM = R"EOF(
-----BEGIN CERTIFICATE-----
-----END CERTIFICATE-----
)EOF";

// Global Variables.
int currentValue = -1;
int lastValue = -1;
int force = -1;

// Method to initialize serial.
void init_serial() {
  Serial.println("Initializing Serial...");
}

// Method to initialize lcd.
void init_lcd() {
  Serial.println("LCD Initializing...");

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0,0);
  lcd.print("Initializing...");
  delay(2000);

  Serial.println("LCD Read To Operate!");
}

// Method to update serial message.
void update_serial(int p_force) {
  Serial.print("Measured force: ");
  Serial.print(p_force);
  Serial.println(".");
}

// Method to update lcd message.
void update_lcd(int p_force) {
  lcd.clear();
  delay(100);

  lcd.setCursor(0,0);
  lcd.print("Measured force:");

  lcd.setCursor(0,1);
  lcd.print(p_force);
  lcd.print("g");
}

// Method to publish force in topic.
void publish_force(int p_force) {
    check_wifi_and_mqtt_connection();

    static char strForce[10] = {0};
    sprintf(strForce, "%d", force);

    MQTT.publish(BROKER_MQTT_TOPIC_PUBLISH_LOAD, strForce);
    MQTT.loop();

    Serial.print("Force \"");  
    Serial.print(strForce);  
    Serial.print("\" published to \"");
    Serial.print(BROKER_MQTT_TOPIC_PUBLISH_LOAD);
    Serial.println("\" topic!");  
}

// Method to verify loadcell value and update serial and lcd.
void verify_loadcell_and_update_serial_and_lcd() {
  currentValue = loadcell.get_units(), 1;
  if (currentValue != lastValue) {
    lastValue = currentValue;

    force = map(currentValue, 0, 21000, 0, 50000);
    update_serial(force);
    update_lcd(force);

    if (force > 0) {
      publish_force(force);
    }
  }
}

// Method to connect wifi
void connect_wifi()
{
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  Serial.println("");  
  Serial.println("------Conexao WI-FI------");
  Serial.print("Conectando-se na rede: ");
  Serial.println(WIFI_SSID);
  Serial.println("Aguarde");

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(100);
  }

  Serial.println();
  Serial.print("Conectado com sucesso na rede: ");
  Serial.println(WIFI_SSID);
  Serial.print("IP obtido: ");
  Serial.println(WiFi.localIP());
}

// Method to connect MQTT
void connect_mqtt()
{
  if (MQTT.connected()) {
    return;
  }
  
  esp_client.setCACert(root_ca);
  MQTT.setServer(BROKER_MQTT_URL, BROKER_MQTT_PORT);

  while (!MQTT.connected()) {
    Serial.print("* Tentando se conectar ao Broker MQTT: ");
    Serial.println(BROKER_MQTT_URL);

    if (MQTT.connect(BROKER_MQTT_CLIENT_ID, BROKER_MQTT_CLIENT_USER, BROKER_MQTT_CLIENT_PASSWORD)) {
      Serial.println("Conectado com sucesso ao broker MQTT!");
    } else {
      Serial.println("Falha ao reconectar-se ao broker MQTT! Nova tentativa de conexao em 2 segundos.");
      delay(2000);
    }
  }
}

// Method to guarantee wifi and mqtt connection.
void check_wifi_and_mqtt_connection()
{
  connect_wifi();
  connect_mqtt();
}

// Default setup method.
void setup() {
  Serial.begin(115200);
  loadcell.begin(13, 14);

  init_serial();
  init_lcd(); 

  check_wifi_and_mqtt_connection();
}

// Default loop method.
void loop() {
  verify_loadcell_and_update_serial_and_lcd();
  delay(250);
}
