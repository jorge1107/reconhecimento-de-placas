/*
 * ESP32-CAM - OCR de Placas e Textos
 * Usando Google Cloud Vision API
 * 
 * Hardware: AI Thinker ESP32-CAM
 * 
 * Conexões:
 * - GPIO 0 -> GND (para entrar em modo flash)
 * - 5V e GND
 * 
 * Bibliotecas necessárias:
 * - ESP32 Board (via Board Manager)
 * - ArduinoJson (via Library Manager)
 */

#include "esp_camera.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "base64.h"

// ========== CONFIGURAÇÕES - MODIFIQUE AQUI ==========
const char* ssid = "SEU_WIFI";
const char* password = "SUA_SENHA";
const char* googleApiKey = "SUA_API_KEY_GOOGLE_VISION";

// Intervalo entre capturas (ms)
const int captureInterval = 5000;  // 5 segundos

// ========== CONFIGURAÇÃO DA CÂMERA (AI Thinker) ==========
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

// LED Flash
#define FLASH_GPIO_NUM     4

void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(true);
  Serial.println("\n\n=== ESP32-CAM OCR Inicializando ===\n");

  // Configurar LED Flash
  pinMode(FLASH_GPIO_NUM, OUTPUT);
  digitalWrite(FLASH_GPIO_NUM, LOW);

  // Inicializar câmera
  if (!initCamera()) {
    Serial.println("❌ Falha ao inicializar câmera!");
    ESP.restart();
  }
  Serial.println("✅ Câmera inicializada");

  // Conectar WiFi
  connectWiFi();
  
  Serial.println("\n✅ Sistema pronto para capturar!");
  Serial.println("Pressione o botão RESET para fazer OCR\n");
}

void loop() {
  static unsigned long lastCapture = 0;
  
  if (millis() - lastCapture > captureInterval) {
    lastCapture = millis();
    
    Serial.println("\n📸 Capturando imagem...");
    
    // Ligar flash
    digitalWrite(FLASH_GPIO_NUM, HIGH);
    delay(200);  // Tempo para estabilizar iluminação
    
    camera_fb_t * fb = esp_camera_fb_get();
    
    // Desligar flash
    digitalWrite(FLASH_GPIO_NUM, LOW);
    
    if (!fb) {
      Serial.println("❌ Falha ao capturar imagem");
      return;
    }
    
    Serial.printf("✅ Imagem capturada: %d bytes\n", fb->len);
    
    // Fazer OCR
    String textoDetectado = fazerOCR(fb);
    
    // Liberar memória
    esp_camera_fb_return(fb);
    
    // Mostrar resultado
    if (textoDetectado.length() > 0) {
      Serial.println("\n📝 TEXTO DETECTADO:");
      Serial.println("─────────────────────");
      Serial.println(textoDetectado);
      Serial.println("─────────────────────\n");
    } else {
      Serial.println("⚠️  Nenhum texto detectado\n");
    }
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
  
  // Configuração de qualidade
  if(psramFound()){
    config.frame_size = FRAMESIZE_UXGA;  // 1600x1200
    config.jpeg_quality = 10;  // 0-63 (menor = melhor qualidade)
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_SVGA;  // 800x600
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }
  
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("❌ Camera init failed: 0x%x\n", err);
    return false;
  }
  
  // Ajustes da câmera para OCR
  sensor_t * s = esp_camera_sensor_get();
  s->set_brightness(s, 0);     // -2 a 2
  s->set_contrast(s, 1);       // -2 a 2
  s->set_saturation(s, 0);     // -2 a 2
  s->set_whitebal(s, 1);       // 0 = desligar, 1 = ligar
  s->set_awb_gain(s, 1);       // 0 = desligar, 1 = ligar
  s->set_wb_mode(s, 0);        // 0-4
  
  return true;
}

void connectWiFi() {
  Serial.print("🌐 Conectando ao WiFi");
  WiFi.begin(ssid, password);
  
  int tentativas = 0;
  while (WiFi.status() != WL_CONNECTED && tentativas < 20) {
    delay(500);
    Serial.print(".");
    tentativas++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ WiFi conectado!");
    Serial.print("📡 IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\n❌ Falha ao conectar WiFi!");
    ESP.restart();
  }
}

String fazerOCR(camera_fb_t * fb) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("❌ WiFi desconectado!");
    return "";
  }
  
  HTTPClient http;
  
  // URL da API
  String url = "https://vision.googleapis.com/v1/images:annotate?key=" + String(googleApiKey);
  
  // Converter imagem para Base64
  Serial.println("🔄 Convertendo para Base64...");
  String imageBase64 = base64::encode(fb->buf, fb->len);
  
  // Montar JSON da requisição
  StaticJsonDocument<1024> doc;
  JsonArray requests = doc.createNestedArray("requests");
  JsonObject request = requests.createNestedObject();
  
  JsonObject image = request.createNestedObject("image");
  image["content"] = imageBase64;
  
  JsonArray features = request.createNestedArray("features");
  JsonObject feature = features.createNestedObject();
  feature["type"] = "TEXT_DETECTION";
  feature["maxResults"] = 1;
  
  String jsonRequest;
  serializeJson(doc, jsonRequest);
  
  // Fazer requisição
  Serial.println("📤 Enviando para Google Vision API...");
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  
  int httpCode = http.POST(jsonRequest);
  String textoDetectado = "";
  
  if (httpCode == HTTP_CODE_OK) {
    String payload = http.getString();
    
    // Parse da resposta
    DynamicJsonDocument responseDoc(8192);
    deserializeJson(responseDoc, payload);
    
    if (responseDoc["responses"][0]["textAnnotations"][0]["description"]) {
      textoDetectado = responseDoc["responses"][0]["textAnnotations"][0]["description"].as<String>();
      Serial.println("✅ OCR bem sucedido!");
    } else {
      Serial.println("⚠️  Nenhum texto encontrado");
    }
  } else {
    Serial.printf("❌ Erro HTTP: %d\n", httpCode);
    Serial.println(http.getString());
  }
  
  http.end();
  return textoDetectado;
}
