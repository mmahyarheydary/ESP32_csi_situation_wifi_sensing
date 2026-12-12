#include <WiFi.h>
#include "esp_wifi.h"
#include <WebServer.h>
#include <ESPmDNS.h>
#include <math.h>

// فراخوانی هدر بروزرسانی‌شده
#include "CSI_Classifiers.h"

WebServer server(80);

#define MAX_PACKETS_PER_WINDOW 50
#define NUM_SUBCARRIERS 128

float window_mags[MAX_PACKETS_PER_WINDOW][NUM_SUBCARRIERS];
int packet_count_in_window = 0;
unsigned long last_window_time = 0;

float current_variance = 0.0;
String current_status = "No Human";

// متغیرهای ماشین وضعیت زمان‌بندی (FSM)
enum MotionState { STATE_NORMAL, STATE_DELAY, STATE_WALKING };
MotionState state_machine = STATE_NORMAL;

unsigned long state_timer = 0;
String raw_status = "No Human";
String previous_raw_status = "No Human";

void _wifi_csi_cb(void *ctx, wifi_csi_info_t *info) {
    if (!info || !info->buf) return;
    
    int8_t *csi_raw = info->buf;
    int num_csi = info->len / 2;
    if (num_csi > NUM_SUBCARRIERS) num_csi = NUM_SUBCARRIERS;

    if (packet_count_in_window < MAX_PACKETS_PER_WINDOW) {
        for (int i = 0; i < num_csi; i++) {
            float r = (float)csi_raw[i * 2];
            float img = (float)csi_raw[i * 2 + 1];
            window_mags[packet_count_in_window][i] = sqrt(r * r + img * img);
        }
        packet_count_in_window++;
    }

    unsigned long now = millis();
    if (now - last_window_time >= 500) {
        last_window_time = now;

        if (packet_count_in_window >= 2) {
            float total_var = 0.0;

            for (int sub = 0; sub < num_csi; sub++) {
                float sub_sum = 0.0;
                for (int p = 0; p < packet_count_in_window; p++) {
                    sub_sum += window_mags[p][sub];
                }
                float sub_mean = sub_sum / packet_count_in_window;

                float sub_var = 0.0;
                for (int p = 0; p < packet_count_in_window; p++) {
                    sub_var += pow(window_mags[p][sub] - sub_mean, 2);
                }
                total_var += (sub_var / packet_count_in_window);
            }

            current_variance = total_var / num_csi;

            // محاسبه هوشمند آستانه بر اساس هدر جدید شما (مقدار ۱۷.۵)
            float presence_threshold = (MODEL_STANDING_MEAN + MODEL_noone_MEAN) / 2.0f;

            // تشخیص اولیه بر اساس واریانس
            if (current_variance >= presence_threshold) {
                raw_status = "Standing";
            } else {
                raw_status = "No Human";
            }

            // ماشین وضعیت زمان‌بندی دقیق
            switch (state_machine) {
                case STATE_NORMAL:
                    if (previous_raw_status == "Standing" && raw_status == "No Human") {
                        // خروج ناگهانی از پوشش امواج -> شروع تاخیر ۱.۲ ثانیه‌ای
                        state_machine = STATE_DELAY;
                        state_timer = now;
                        current_status = "Standing"; 
                    } else {
                        current_status = raw_status;
                    }
                    break;

                case STATE_DELAY:
                    // ۱.۲ ثانیه تاخیر برای اطمینان از خروج/تردد
                    if (now - state_timer >= 1200) {
                        state_machine = STATE_WALKING;
                        state_timer = now;
                        current_status = "Walking"; // فعال‌سازی وضعیت راه رفتن
                    } else {
                        current_status = "Standing";
                    }
                    break;

                case STATE_WALKING:
                    // نگه داشتن حالت Walking روی وب‌سرور به مدت ۲ ثانیه
                    if (now - state_timer >= 2000) {
                        // تصمیم‌گیری نهایی بعد از اتمام انیمیشن راه رفتن
                        state_machine = STATE_NORMAL;
                        current_status = raw_status;
                    } else {
                        current_status = "Walking";
                    }
                    break;
            }

            previous_raw_status = raw_status;
        }

        packet_count_in_window = 0;
    }
}

void handleStatus() {
    String json = "{\"status\":\"" + current_status + "\",\"variance\":" + String(current_variance) + "}";
    server.send(200, "application/json", json);
}

void handleRoot() {
    String html = R"rawliteral(
<!DOCTYPE html>
<html lang="fa">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>CSI Motion Dashboard</title>
    <style>
        body { margin: 0; background-color: #0b0f19; color: white; font-family: sans-serif; display: flex; flex-direction: column; align-items: center; justify-content: center; height: 100vh; overflow: hidden; }
        #info-card {
            position: absolute; top: 20px;
            background: rgba(30, 41, 59, 0.85); border: 1px solid rgba(255, 255, 255, 0.1);
            border-radius: 16px; padding: 12px 25px; text-align: center; box-shadow: 0 10px 30px rgba(0,0,0,0.5);
        }
        .status-badge { font-size: 1.4rem; font-weight: bold; margin-top: 5px; }
        .no-human { color: #94a3b8; }
        .standing { color: #10b981; }
        .walking { color: #f43f5e; }
        canvas { background: #0b0f19; border-radius: 20px; box-shadow: inset 0 0 50px rgba(0,0,0,0.8); }
    </style>
</head>
<body>
    <div id="info-card">
        <div style="font-size: 0.8rem; color: #94a3b8;">سامانه پایش هوشمند CSI</div>
        <div id="status-text" class="status-badge no-human">Empty Room</div>
    </div>
    <canvas id="stage" width="380" height="420"></canvas>
    <script>
        const canvas = document.getElementById('stage');
        const ctx = canvas.getContext('2d');
        let currentStatus = "No Human";
        let walkTime = 0;
        let charX = 190;

        function fetchStatus() {
            fetch('/status')
                .then(res => res.json())
                .then(data => {
                    currentStatus = data.status;
                    const statusText = document.getElementById('status-text');
                    
                    if (currentStatus === "Walking") {
                        statusText.innerText = "🚶‍♂️ Walking";
                        statusText.className = "status-badge walking";
                    } else if (currentStatus === "Standing") {
                        statusText.innerText = "🧍‍♂️ Standing";
                        statusText.className = "status-badge standing";
                    } else {
                        statusText.innerText = "🚫 Empty Room";
                        statusText.className = "status-badge no-human";
                    }
                })
                .catch(() => {});
        }
        setInterval(fetchStatus, 200);

        function drawGrid() {
            ctx.strokeStyle = "rgba(56, 189, 248, 0.15)";
            ctx.lineWidth = 1;
            for(let i=0; i<canvas.width; i+=20) {
                ctx.beginPath(); ctx.moveTo(i, 320); ctx.lineTo(i - (i-190)*0.5, 420); ctx.stroke();
            }
            for(let y=320; y<=420; y+=15) {
                ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(canvas.width, y); ctx.stroke();
            }
        }

        function drawScene() {
            ctx.clearRect(0, 0, canvas.width, canvas.height);
            drawGrid();

            if (currentStatus === "No Human") {
                return;
            }

            if (currentStatus === "Walking") {
                walkTime += 0.15;
                charX += 1.5;
                if (charX > 320) charX = 60;
            } else {
                charX = 190;
            }

            const bobbing = (currentStatus === "Walking") ? Math.abs(Math.sin(walkTime * 2)) * 8 : 0;
            const legSwing = (currentStatus === "Walking") ? Math.sin(walkTime) * 25 : 0;
            const baseY = 280 - bobbing;

            ctx.strokeStyle = "#38bdf8";
            ctx.fillStyle = "#38bdf8";
            ctx.lineWidth = 6;
            ctx.lineCap = "round";

            ctx.beginPath(); ctx.arc(charX, baseY - 50, 14, 0, Math.PI * 2); ctx.fill();
            ctx.beginPath(); ctx.moveTo(charX, baseY - 36); ctx.lineTo(charX, baseY); ctx.stroke();
            ctx.beginPath(); ctx.moveTo(charX, baseY); ctx.lineTo(charX - legSwing, baseY + 45); ctx.moveTo(charX, baseY); ctx.lineTo(charX + legSwing, baseY + 45); ctx.stroke();
            ctx.beginPath(); ctx.moveTo(charX, baseY - 28); ctx.lineTo(charX + legSwing, baseY - 5); ctx.moveTo(charX, baseY - 28); ctx.lineTo(charX - legSwing, baseY - 5); ctx.stroke();
        }

        function loop() {
            drawScene();
            requestAnimationFrame(loop);
        }
        loop();
    </script>
</body>
</html>
    )rawliteral";
    server.send(200, "text/html", html);
}

void setup() {
    Serial.begin(115200);

    WiFi.mode(WIFI_AP_STA);
    WiFi.begin();

    int timeout = 0;
    while (WiFi.status() != WL_CONNECTED && timeout < 15) {
        delay(500);
        timeout++;
    }

    if (WiFi.status() != WL_CONNECTED) {
        WiFi.softAP("ESP32-CSI-Config");
    }

    if (MDNS.begin("csi-motion")) {
        Serial.println("mDNS Active: http://csi-motion.local");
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

    server.on("/", handleRoot);
    server.on("/status", handleStatus);
    server.begin();
}

void loop() {
    server.handleClient();
    delay(10);
}