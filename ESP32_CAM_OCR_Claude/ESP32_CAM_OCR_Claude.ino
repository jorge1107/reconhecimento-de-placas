/*
 * ESP32-CAM - OCR Inteligente com Claude API
 * 
 * Vantagem: Além de ler texto, Claude pode:
 * - Identificar tipo de placa (veículo, rua, aviso)
 * - Extrair informações estruturadas
 * - Entender contexto
 * 
 * Hardware: AI Thinker ESP32-CAM
 */

#include "esp_camera.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "base64.h"

// ========== CONFIGURAÇÕES ==========
const char* ssid = "SEU_WIFI";
const char* password = "SUA_SENHA";
const char* claudeApiKey = "SUA_API_KEY_CLAUDE";  // sk-ant-...

const int captureInterval = 5000;

// ========== PINOS ESP32-CAM AI THINKER ==========
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22
#define FLASH_GPIO_NUM     4

void setup() {
  Serial.begin(115200);
  Serial.println("\n=== ESP32-CAM + Claude OCR ===\n");

  pinMode(FLASH_GPIO_NUM, OUTPUT);
  digitalWrite(FLASH_GPIO_NUM, LOW);

  if (!initCamera()) {
    Serial.println("❌ Erro na câmera!");
    ESP.restart();
  }

  connectWiFi();
  
  Serial.println("\n✅ Pronto! Sistema aguardando...\n");
}

void loop() {
  static unsigned long lastCapture = 0;
  
  if (millis() - lastCapture > captureInterval) {
    lastCapture = millis();
    
    Serial.println("\n📸 Capturando...");
    
    digitalWrite(FLASH_GPIO_NUM, HIGH);
    delay(200);
    
    camera_fb_t * fb = esp_camera_fb_get();
    digitalWrite(FLASH_GPIO_NUM, LOW);
    
    if (!fb) {
      Serial.println("❌ Falha na captura");
      return;
    }
    
    Serial.printf("✅ Capturado: %d bytes\n", fb->len);
    
    // Processar com Claude
    processarComClaude(fb);
    
    esp_camera_fb_return(fb);
  }
}

bool initCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  
  if(psramFound()){
    config.frame_size = FRAMESIZE_SVGA;  // 800x600 (melhor para API)
    config.jpeg_quality = 10;
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_VGA;   // 640x480
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }
  
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    return false;
  }
  
  sensor_t * s = esp_camera_sensor_get();
  s->set_brightness(s, 0);
  s->set_contrast(s, 1);
  s->set_saturation(s, 0);
  
  return true;
}

void connectWiFi() {
  WiFi.begin(ssid, password);
  Serial.print("🌐 WiFi");
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\n✅ Conectado!");
  Serial.print("📡 IP: ");
  Serial.println(WiFi.localIP());
}

void processarComClaude(camera_fb_t * fb) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("❌ Sem WiFi");
    return;
  }
  
  HTTPClient http;
  
  Serial.println("🔄 Convertendo imagem...");
  String imageBase64 = base64::encode(fb->buf, fb->len);
  
  // Preparar JSON para Claude API
  DynamicJsonDocument doc(32000);
  
  doc["model"] = "claude-3-5-sonnet-20241022";
  doc["max_tokens"] = 1024;
  
  JsonArray messages = doc.createNestedArray("messages");
  JsonObject message = messages.createNestedObject();
  message["role"] = "user";
  
  JsonArray content = message.createNestedArray("content");
  
  // Adicionar imagem
  JsonObject imageContent = content.createNestedObject();
  imageContent["type"] = "image";
  JsonObject source = imageContent.createNestedObject("source");
  source["type"] = "base64";
  source["media_type"] = "image/jpeg";
  source["data"] = imageBase64;
  
  // Adicionar prompt
  JsonObject textContent = content.createNestedObject();
  textContent["type"] = "text";
  textContent["text"] = "Analise esta imagem e extraia TODO o texto visível. "
                        "Identifique também que tipo de placa/texto é (ex: placa de veículo, "
                        "placa de rua, aviso, etc). Responda em formato JSON com: "
                        "{\"tipo\": \"...\", \"texto\": \"...\", \"confianca\": \"alta/media/baixa\"}";
  
  String jsonRequest;
  serializeJson(doc, jsonRequest);
  
  // Fazer requisição
  Serial.println("📤 Enviando para Claude...");
  http.begin("https://api.anthropic.com/v1/messages");
  http.addHeader("Content-Type", "application/json");
  http.addHeader("x-api-key", claudeApiKey);
  http.addHeader("anthropic-version", "2023-06-01");
  
  int httpCode = http.POST(jsonRequest);
  
  if (httpCode == HTTP_CODE_OK) {
    String payload = http.getString();
    
    DynamicJsonDocument responseDoc(8192);
    deserializeJson(responseDoc, payload);
    
    String resposta = responseDoc["content"][0]["text"].as<String>();
    
    Serial.println("\n🤖 RESPOSTA DO CLAUDE:");
    Serial.println("═════════════════════════");
    Serial.println(resposta);
    Serial.println("═════════════════════════\n");
    
  } else {
    Serial.printf("❌ Erro HTTP: %d\n", httpCode);
    String erro = http.getString();
    Serial.println(erro);
  }
  
  http.end();
}
