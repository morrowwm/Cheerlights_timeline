/*
 Set Latest CheerLights Color on a WS2812 NeoPixel Strip via MQTT subscription
 Keeps a timeline of cheers sent. Anomation as a new cheer arrives.

 CheerLights Project: http://cheerlights.com

 Based on:
 Created: Dec 19, 2018 by Hans Scharler (http://nothans.com)
*/

#include <WiFi.h>
#include "ESP32MQTTClient.h"
#include <WiFiManager.h>
#include <Adafruit_NeoPixel.h>
#include "secrets.h"

char ssid[] = SECRET_SSID;   // your network SSID (name)
char pass[] = SECRET_PASS;   // your network password

WiFiClient  wifiClient;

ESP32MQTTClient mqttClient;

#define PIN            D7    // Enter the NeoPixel strip control pin number
#define NUMPIXELS      41    // Enter how many NeoPixels are connected on the strip

Adafruit_NeoPixel pixels = Adafruit_NeoPixel(NUMPIXELS, PIN, NEO_BRG + NEO_KHZ400); // Set up the NeoPixel library

struct Cheer{
  public:
    int color;
    unsigned long arrival;
    float brightness;
    int interval;
    int bounce;
};

Cheer cheer[NUMPIXELS];

int lastCheer = 0; //
unsigned long previousMillis = 0;

const char* mqtt_server = "mqtt.cheerlights.com";
const long MQTT_RECONNECT_INTERVAL = 5000; 
bool mqttConnected = false;

// Define the supported CheerLights colors and their RGB values
std::string colorName[] = {"red", "pink", "green", "blue", "cyan", "white", "warmwhite", "oldlace", "purple", "magenta", "yellow", "orange"};

int colorRGB[][3] = { 255,   0,   0,  // "red"
                      255, 192, 203,  // "pink"
                        0, 255,   0,  // "green"
                        0,   0, 255,  // "blue"
                        0, 255, 255,  // "cyan"
                      255, 255, 255,  // "white"
                      255, 223, 223,  // "warmwhite"
                      255, 223, 223,  // "oldlace"
                      128,   0, 128,  // "purple"
                      255,   0, 255,  // "magenta"
                      255, 255,   0,  // "yellow"
                      255, 165,   0}; // "orange"

void onMqttConnect(esp_mqtt_client_handle_t client) {
  if (mqttClient.isMyTurn(client)) {
    mqttClient.subscribe("cheerlights", [](const std::string &payload) {
    Serial.printf("Received: %s\n", payload.c_str());
    setColor(payload);
    });
  }
}

#if ESP_IDF_VERSION < ESP_IDF_VERSION_VAL(5, 0, 0)
esp_err_t handleMQTT(esp_mqtt_event_handle_t event) {
  mqttClient.onEventCallback(event);
  return ESP_OK;
}
#else
void handleMQTT(void *handler_args, esp_event_base_t base,
                int32_t event_id, void *event_data) {
  (void)base;
  (void)event_id;
  auto *client = static_cast<ESP32MQTTClient *>(handler_args);
  auto *event = static_cast<esp_mqtt_event_handle_t>(event_data);
  client->onEventCallback(event);
}
#endif

void setup() {
  int color; 

  Serial.begin(115200);
  delay(200);

  pixels.begin(); // Initialize the NeoPixel library
  pixels.setBrightness(128); // set brightness of the strip
  for (int pixel = 0; pixel < NUMPIXELS; pixel++) {
    color = pixel % 12;
    cheer[pixel].color = color;
    cheer[pixel].brightness = 0.0;
    cheer[pixel].interval = 1;
    pixels.setPixelColor(pixel, pixels.Color( colorRGB[color][0], colorRGB[color][1], colorRGB[color][2]));
    pixels.show();
  }
  for (int pixel = 0; pixel < NUMPIXELS; pixel++) {
    pixels.setPixelColor(pixel, pixels.Color( 0, 0, 0));
    pixels.show();
    delay(500);
  }
  for (color = 0; color < 12; color++){
    for (int pixel = 0; pixel < NUMPIXELS; pixel++) {
      pixels.setPixelColor(pixel, pixels.Color( colorRGB[color][0], colorRGB[color][1], colorRGB[color][2]));
      pixels.show();
      delay(10);
    }
  }
  for (int pixel = 0; pixel < NUMPIXELS; pixel++) {
    pixels.setPixelColor(pixel, pixels.Color( 0, 0, 0));
  }
  pixels.show();


  // Serial.print("Connecting to ");
  // Serial.println(SECRET_SSID);
  // WiFi.begin(SECRET_SSID, SECRET_PASS);
  // while (WiFi.status() != WL_CONNECTED) {
  //   delay(500);
  //   Serial.print(".");
  // }
  // Serial.println("WiFi connected");

  WiFiManager wm;

  bool rc;

  IPAddress apIP(192, 168, 45, 1);
  IPAddress apGateway(192, 168, 44, 1);
  IPAddress apSubnet(255, 255, 255, 0);
  // Set the custom IP before starting the portal
  wm.setAPStaticIPConfig(apIP, apGateway, apSubnet);

  rc = wm.autoConnect("CheerlightTimeline","lightupcheerup"); // password protected ap

  if(!rc) {
      Serial.println("Failed to connect");
      // ESP.restart();
  } 
  else {
    //if you get here you have connected to the WiFi    
    Serial.println("connected to wifi :)");
    WiFi.mode(WIFI_STA);
    WiFiClient  client;
  }  
  delay(100);

  mqttClient.setURI("mqtt://mqtt.cheerlights.com:1883");
  mqttClient.setMqttClientName("FRNSCheering");
  //WiFi.begin("SSID", "PASSWORD");
  mqttClient.loopStart(); // Returns immediately.
}

void setColor(std::string color) {
  // Loop through the list of colors to find the color matching the passed in argument
  // and prep to put it into a pixel
  int colorIndex = -1;
  for (int c = 0; c < 12; c++) {
    if (color == colorName[c]) {
      colorIndex = c;
      break;
    }
  }
  if(colorIndex < 0){
    Serial.println("No such colour.");
    return;
  }
  // move the cheer index and set the new color
  lastCheer++; if(lastCheer >= NUMPIXELS){ lastCheer=0; }
  cheer[lastCheer].color = colorIndex;
  cheer[lastCheer].brightness = 1.0;
  cheer[lastCheer].arrival = millis();
  cheer[lastCheer].interval = 1280;
  cheer[lastCheer].bounce = 0;
  Serial.printf("Set cheerlight: %d <%s> arrived at %ld\n", lastCheer, color.c_str(), cheer[lastCheer].arrival);
}

void loop() {
  unsigned long currentMillis = millis();
  unsigned long lastAge = 0;
  
  // set the brightness of each cheer depending on its age
  // and color each pixel
  // move backwards through the history of cheers, starting with the latest
  for (int pix = 0, chr=lastCheer; pix < NUMPIXELS; pix++, chr--) {
    if(chr < 0){ chr = NUMPIXELS-1; }
    int color = cheer[chr].color;
    unsigned long age = currentMillis - cheer[chr].arrival; // do I care about rollover?

    if(age > lastAge){
      lastAge = age;
      uint16_t R = (cheer[chr].brightness * colorRGB[color][0]);
      uint16_t G = (cheer[chr].brightness * colorRGB[color][1]);
      uint16_t B = (cheer[chr].brightness * colorRGB[color][2]);
      if(age%1000 == 0){
        cheer[chr].brightness *= 0.9995;
      }

      if(cheer[chr].interval > 0){

        cheer[chr].bounce++;
        if(cheer[chr].bounce > cheer[chr].interval){
          cheer[chr].interval *= 0.9;
          cheer[chr].bounce = 0;
        }
        if(cheer[chr].bounce > 3*cheer[chr].interval/4){ 
          R = G = B = 0;
        }
        //Serial.printf("  Age: %d bounce: %d of %d\n", age, cheer[chr].bounce, cheer[chr].interval);
      }
      pixels.setPixelColor(pix, pixels.Color( R, G, B));
    }
  }
  pixels.show();
}
