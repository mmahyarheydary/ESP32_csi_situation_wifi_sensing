#include <WiFi.h>
#include "esp_wifi.h"

const char* ssid     = "ssid";
const char* password = "password";

void _wifi_csi_cb(void *ctx, wifi_csi_info_t *info) {
    if (!info || !info->buf) return;
    
    int8_t *csi_raw = info->buf;
    int num_csi = info->len / 2;
    
    Serial.print("CSI_DATA,");
    Serial.print(info->rx_ctrl.rssi);
    Serial.print(",");
    Serial.print(num_csi);
    
    for (int i = 0; i < num_csi; i++) {
        Serial.print(",");
        Serial.print(csi_raw[i * 2]);     // Real
        Serial.print(",");
        Serial.print(csi_raw[i * 2 + 1]); // Imaginary
    }
    Serial.println();
}

void setup() {
    Serial.begin(921600);
    delay(1000);
    
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);
    
    while (WiFi.status() != WL_CONNECTED) {
        delay(200);
    }
    
    esp_wifi_set_promiscuous(true);
    esp_wifi_set_channel(6, WIFI_SECOND_CHAN_NONE);
    esp_wifi_set_promiscuous(false);
    
    wifi_csi_config_t csi_config = {};
    csi_config.lltf_en           = true;
    csi_config.htltf_en          = true;
    csi_config.stbc_htltf2_en    = true;
    csi_config.channel_filter_en = true;
    
    esp_wifi_set_csi_config(&csi_config);
    esp_wifi_set_csi_rx_cb(_wifi_csi_cb, NULL);
    esp_wifi_set_csi(true);
}

void loop() {
    if (WiFi.status() == WL_CONNECTED) {
        WiFiClient client;
        if (client.connect(WiFi.gatewayIP(), 80)) {
            client.stop();
        }
    }
    delay(50);
}