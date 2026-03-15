#include <Arduino.h>
#include "esp_adc_cal.h"
#include <WiFi.h>
#include <Button2.h>
#include <PubSubClient.h>

const char* ssid = "SSID";
const char* heslo = "heslo";

const char* mqtt_user = "user";
const char* mqtt_heslo = "heslo";
const char* mqtt_klient_id = "ID";

#define mqtt_adresa (192,168,68,57); 
#define mqtt_port 1883;

IPAddress server (192,168,68,57);
String prijata_zprava = "";

Button2 *pBtn = nullptr;
int loop_mode = 0;

enum {
    Okna_2 = 32,
    Okna_3 = 33,
    Okna_1 = 34,
    Okna_0 = 36,
    KEY2 = 39,
};

struct {
    uint8_t pin;
    const char *name;
} btns[] = {
    {32, "up"},
    {33, "down"},
    {34, "center"},
    {36, "left"},
    {39, "right"},
};

#define BTNSIZES    sizeof(btns)/sizeof(btns[0])

#include "SSD1306.h"
#define SSD1306_ADDRESS 0x3c
#define I2C_SDA 21
#define I2C_SCL 22
SSD1306 oled(SSD1306_ADDRESS, I2C_SDA, I2C_SCL);


void callback(char* topic, byte* payload, unsigned int length) {
  prijata_zprava = "";
  Serial.print("Přijatá zpráva ");
  Serial.println(topic);
  Serial.print("Zpráva: ");
  for (int i = 0; i < length; i++) {
    prijata_zprava += (char)payload[i];
    Serial.print((char)payload[i]);
  }
  Serial.println();
  Serial.println(prijata_zprava);
}

WiFiClient wifiClient;
PubSubClient mqttClient(server, 1883, callback, wifiClient);

void drawArrowWithNumber(int x, int y, int smer_tlacitka, int cislo) {
    // 0 = nahoru, 1 = doprava, 2 = dolů, 3 = doleva
    const char* sipka[] = {"^", ">", "v", "<"};
    String text = String(sipka[smer_tlacitka]) + " " + String(cislo);
    oled.drawString(x, y, text);
}


void mqtt_pripojeni()
{
  while(!mqttClient.connected())
    {
      Serial.println("pokus o připojení k mqtt");
      //(klient pod kterym se hlasi brokeru, user, heslo)
    if(mqttClient.connect(mqtt_klient_id, mqtt_user, mqtt_heslo))
    {
      Serial.println("Připojeno k MQTT a odeslána zpráva");
      mqttClient.publish("testTopic", "Zpráva od ESP32");
      ///////
      mqttClient.subscribe("test_table");
      Serial.println("odebiran topic test_table");
    }
  }
}

void mqtt_zprava_otevreno()
{
  String zprava = "{\"vetrani\": " + String(1) + "}"; // zpráva v JSON formátu
  mqttClient.publish("ESP5_vetrani", zprava.c_str()); // odeslání MQTT zprávy (topic, zpráva) 
}

void mqtt_zprava_zavreno()
{
  String zprava = "{\"vetrani\": " + String(0) + "}";
  mqttClient.publish("ESP5_vetrani", zprava.c_str());
}

void mqtt_zprava_otevreno_2okna()
{
  String zprava = "{\"vetrani\": " + String(2) + "}";
  mqttClient.publish("ESP5_vetrani", zprava.c_str());
}

void mqtt_zprava_otevreno_3okna()
{
  String zprava = "{\"vetrani\": " + String(3) + "}";
  mqttClient.publish("ESP5_vetrani", zprava.c_str());
}


void btn_loop()
{
    for (int i = 0; i < BTNSIZES; i++) { 
        pBtn[i].loop(); 
    }
}

void btn_callback(Button2 &b)
{
    for (int i = 0; i < BTNSIZES; i++) {
        if (pBtn[i] == b) {
            loop_mode = pBtn[i].getPin();
            Serial.print("Stisknuto tlačítko: ");
            Serial.println(pBtn[i].getPin());
            return;
        }
    }
}

void setup()
{
    Serial.begin(115200);
    mqttClient.setCallback(callback);
    
    WiFi.begin(ssid, heslo);
    while (WiFi.status() != WL_CONNECTED) 
    {
      delay(1000);
      Serial.println("Pokus o připojení k WiFi");
    }
    Serial.println("Připojeno k WiFi");

    // inicializae tlačítka
    pBtn = new Button2 [BTNSIZES]();
    if (pBtn != nullptr) {
        for (int i = 0; i < BTNSIZES; i++) { // projde každé tlačítko
            pBtn[i] = Button2(btns[i].pin); // inicializace tlačítka s příslušným pinem
            pBtn[i].setPressedHandler(btn_callback); // nastavení callbacku při stisku tlačítka
        }
    }

    // inicializce displeje
    oled.init();
    oled.flipScreenVertically(); // otočení displeje
    oled.setFont(ArialMT_Plain_16); // font na displeji
    oled.setTextAlignment(TEXT_ALIGN_CENTER); // zarovnání na střed
    delay(50);

    // vykreslení šipek s čísly (info který směr je jaký počet oken)
    int cx = oled.getWidth() / 2;
    int cy = oled.getHeight() / 2;
    drawArrowWithNumber(cx, cy - 10, 0, 1); // nahoru
    drawArrowWithNumber(cx + 30, cy, 1, 2); // doprava
    drawArrowWithNumber(cx, cy + 10, 2, 0); // dolů
    drawArrowWithNumber(cx - 30, cy, 3, 3); // doleva
    oled.display();
}

void loop()
{
    mqtt_pripojeni(); // připojení k MQTT brokeru
    btn_loop(); // nastavené zpracování stiknutí tlačítek
    switch (loop_mode) { // dle stisknutého tlačítka se přejde do příslušného case
    case Okna_2:
        oled.clear(); // vyčistí displej, kdyby tam byla předchozí zpráva
        mqtt_zprava_otevreno_2okna(); // odeslání MQTT zprávy
        oled.drawString(oled.getWidth() / 2, oled.getHeight() / 2, "Otevrena 2 okna"); // zpráva pro vykreslení na displej
        oled.display(); // zobrazení zprávy na displeji
        loop_mode = -1; // přejde do default, aby se znovu neodesílala MQTT zpráva
        break;
    case Okna_3:
        oled.clear();
        mqtt_zprava_otevreno_3okna();
        oled.drawString(oled.getWidth() / 2, oled.getHeight() / 2, "Otevrena 3 okna");
        oled.display();
        loop_mode = -1;
        break;
    case Okna_1:
        oled.clear();
        mqtt_zprava_otevreno();
        oled.drawString(oled.getWidth() / 2, oled.getHeight() / 2, "Otevreno 1 okno");
        oled.display();
        loop_mode = -1;
        break;
    case Okna_0:
        oled.clear();
        mqtt_zprava_zavreno();
        oled.drawString(oled.getWidth() / 2, oled.getHeight() / 2, "Zavrena okna");
        oled.display();
        loop_mode = -1;
        break;
    case KEY2:
        oled.clear();
        break;
    default: // dokud se nestiskne další tlačítko, tak se zobrazuje původní zpráva
        break;
    }
    mqttClient.loop();
    delay(10);
}

