// Codes:
// 
#include <ESP8266WiFi.h>     // ESP8266 ko WiFi se connect karne ke liye
#include <PubSubClient.h>   // MQTT protocol use karne ke liye
#include <DHT.h>            // DHT11 sensor ke liye library


const char* ssid = "Lxmm1";
const char* password = "zaid2360";

const char* mqtt_broker = "broker.emqx.io";
const int mqtt_port = 1883;


const char* mqtt_username = "mohdzaidazme2360@gmail.com";
const char* mqtt_password = "zaid@2323";


/*
 * Topic = Address jahan data bheja jata hai
 * Jaise:
 *   temperature = ghar ka address
 *   humidity    = dusra ghar
 */
const char* temp_topic = "TEMP";
const char* hum_topic  = "HUM";

/* ---------- DHT11 Sensor Settings ---------- */
/*
 * DHTPIN = ESP8266 ka pin jahan DHT11 connected hai
 * D2 = GPIO4
 * DHT11 = sensor type
 */
#define DHTPIN D2
#define DHTTYPE DHT11

/*
 * DHT object create kar rahe hain
 * Ab hum dht.readTemperature() aur dht.readHumidity() use kar sakte hain
 */
DHT dht(DHTPIN, DHTTYPE);

/*
 * WiFiClient = ESP8266 ka internet connection
 * PubSubClient = MQTT client jo broker se baat karega
 */
WiFiClient espClient;
PubSubClient client(espClient);

/*
 * lastMsg = last time data kab bheja tha
 * DHT11 fast read allow nahi karta
 */
unsigned long lastMsg = 0;

void setup() {
  /*
   * Serial Monitor start
   * Debugging ke liye (status print karne ke liye)
   */
  Serial.begin(115200);

  /*
   * DHT11 sensor initialize
   */
  dht.begin();

  /* ---------- WiFi Connection ---------- */
  /*
   * WiFi.begin() se ESP WiFi se connect hone ki koshish karta hai
   * Jab tak connect nahi hota, dot print hota rahega
   */
  WiFi.begin(ssid, password);
  Serial.print("Connecting WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected");

  /* ---------- MQTT Server Setup ---------- */
  /*
   * Batate hain ki MQTT broker ka address aur port kya hai
   */
  client.setServer(mqtt_broker, mqtt_port);
}

/*
 * reconnect() function tab chalta hai
 * jab MQTT connection toot jata hai
 */
void reconnect() {

  /*
   * Jab tak MQTT connected nahi hota
   * tab tak connect karne ki koshish karte rahenge
   */
  while (!client.connected()) {

    /*
     * client.connect():
     * 1) Client ID (unique honi chahiye)
     * 2) Username
     * 3) Password
     */
    if (client.connect("ESP8266_DHT11", mqtt_username, mqtt_password)) {
      Serial.println("MQTT Connected");
    } 
    else {
      /*
       * Agar fail ho jaye
       * thoda wait karo phir try karo
       */
      delay(3000);
    }
  }
}

void loop() {

  /* ---------- MQTT Connection Check ---------- */
  /*
   * Agar MQTT disconnected ho gaya
   * to reconnect() call karo
   */
  if (!client.connected())
    reconnect();

  /*
   * MQTT background ka kaam handle karta hai
   * Ye line bahut IMPORTANT hai
   */
  client.loop();

  /* ---------- Sensor Reading Section ---------- */
  /*
   * DHT11 ka rule:
   * 1 second se jaldi read nahi kar sakte
   * Yahan 3 seconds ka gap rakha hai (safe)
   */
  if (millis() - lastMsg >= 3000) {

    lastMsg = millis();   // Current time save kar lo

    /*
     * Sensor se humidity aur temperature read karo
     */
    float humidity = dht.readHumidity();
    float temperature = dht.readTemperature();

    /*
     * Agar sensor error de
     * to NaN (Not a Number) return hota hai
     */
    if (isnan(humidity) || isnan(temperature)) {
      Serial.println("DHT11 Read Error");
      return;
    }

    /*
     * MQTT sirf string (char array) bhejta hai
     * Isliye float ko string me convert karna padta hai
     */
    char tempStr[8];
    char humStr[8];

    /*
     * dtostrf(float, width, decimal, charArray)
     * Example:
     * 25.4 → "25.4"
     */
    dtostrf(temperature, 4, 1, tempStr);
    dtostrf(humidity, 4, 1, humStr);

    /* ---------- MQTT Publish ---------- */
    /*
     * Temperature aur humidity ko
     * unke respective topics par bhej do
     */
    client.publish(temp_topic, tempStr);
    client.publish(hum_topic, humStr);

    /* ---------- Serial Monitor Output ---------- */
    /*
     * Ye sirf dekhne ke liye hai
     * ki data sahi aa raha hai ya nahi
     */
    Serial.print("Temp: ");
    Serial.print(tempStr);
    Serial.print(" °C | Humidity: ");
    Serial.print(humStr);
    Serial.println(" %");
  }
}