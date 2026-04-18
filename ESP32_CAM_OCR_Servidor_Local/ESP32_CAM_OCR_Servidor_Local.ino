/*
 * ESP32-CAM - OCR com Servidor Local
 * 
 * Vantagens:
 * - 100% GRÁTIS (sem APIs pagas)
 * - Privacidade (dados não saem da rede local)
 * - Rápido (sem latência de internet)
 * - Offline (só precisa WiFi local)
 * 
 * Requer: Servidor Python rodando (servidor_ocr_local.py)
 * 
 * Hardware: AI Thinker ESP32-CAM
 */

#include "esp_camera.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "base64.h"

// ========== CONFIGURAÇÕES ==========
const char* ssid = "TESTE";
const char* password = "MICROCONTROLADOR";

// IP do computador rodando o servidor Python
// Para descobrir: Windows (cmd: ipconfig), Linux/Mac (ifconfig ou ip addr)
const char* serverIP = "192.168.1.100";  // MUDE PARA O IP DO SEU COMPUTADOR
const int serverPort = 5000;

const int captureInterval = 3000;  // 3 segundos entre capturas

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
  Serial.println("\n╔═══════════════════════════════════════╗"  );
  Serial.println(  "║    ESP32-CAM OCR - Servidor Local     ║"  );
  Serial.println(  "╚═══════════════════════════════════════╝\n");

  pinMode(FLASH_GPIO_NUM, OUTPUT);
  digitalWrite(FLASH_GPIO_NUM, LOW);

  if (!initCamera()) {
    Serial.println("❌ Falha ao inicializar câmera!");
    ESP.restart();
  }
  Serial.println("✅ Câmera OK");

  connectWiFi();
  
  // Testar conexão com servidor
  if (testarServidor()) {
    Serial.println("✅ Servidor local respondendo!\n");
  } else {
    Serial.println("⚠️  AVISO: Servidor não responde!");
    Serial.println("   Verifique se servidor_ocr_local.py está rodando");
    Serial.printf("   em %s:%d\n\n", serverIP, serverPort);
  }
  
  Serial.println("🎬 Sistema iniciado! Capturando a cada 3s...\n");
}

void loop() {
  static unsigned long lastCapture = 0;
  
  if (millis() - lastCapture > captureInterval) {
    lastCapture = millis();
    
    Serial.println("───────────────────────────────────────");
    Serial.println("📸 Nova captura iniciada...");
    
    // Ligar flash
    digitalWrite(FLASH_GPIO_NUM, HIGH);
    delay(150);
    
    camera_fb_t * fb = esp_camera_fb_get();
    digitalWrite(FLASH_GPIO_NUM, LOW);
    
    if (!fb) {
      Serial.println("❌ Falha ao capturar imagem");
      return;
    }
    
    Serial.printf("📷 Imagem: %d bytes (%dx%d)\n", 
                  fb->len, fb->width, fb->height);
    
    // Enviar para servidor e fazer OCR
    String resultado = enviarParaServidor(fb);
    
    // Liberar memória
    esp_camera_fb_return(fb);
    
    // Mostrar resultado
    if (resultado.length() > 0) {
      Serial.println("\n✅ TEXTO ENCONTRADO:");
      Serial.println("┌─────────────────────────────────────┐");
      
      // Dividir em linhas para formatação
      int start = 0;
      int end = resultado.indexOf('\n');
      while (end != -1) {
        String linha = resultado.substring(start, end);
        Serial.println("│ " + linha);
        start = end + 1;
        end = resultado.indexOf('\n', start);
      }
      // Última linha
      if (start < resultado.length()) {
        Serial.println("│ " + resultado.substring(start));
      }
      
      Serial.println("└─────────────────────────────────────┘");
    } else {
      Serial.println("⚠️  Nenhum texto detectado");
    }
    
    Serial.println("───────────────────────────────────────\n");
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
  
  // Qualidade para OCR local (pode ser menor que APIs)
  if(psramFound()){
    config.frame_size = FRAMESIZE_VGA;  // 640x480
    config.jpeg_quality = 12;
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_QVGA;  // 320x240
    config.jpeg_quality = 15;
    config.fb_count = 1;
  }
  
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed: 0x%x\n", err);
    return false;
  }
  
  // Ajustes para OCR
  sensor_t * s = esp_camera_sensor_get();
  s->set_brightness(s, 0);
  s->set_contrast(s, 2);      // Alto contraste ajuda
  s->set_saturation(s, -2);   // Baixa saturação (mais P&B)
  s->set_whitebal(s, 1);
  s->set_awb_gain(s, 1);
  
  return true;
}

void connectWiFi() {
  WiFi.begin(ssid, password);
  Serial.print("🌐 Conectando WiFi");
  
  int tentativas = 0;
  while (WiFi.status() != WL_CONNECTED && tentativas < 30) {
    delay(500);
    Serial.print(".");
    tentativas++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println(" OK!");
    Serial.print("📡 IP ESP32-CAM: ");
    Serial.println(WiFi.localIP());
    Serial.print("🖥️  IP Servidor: ");
    Serial.printf("%s:%d\n", serverIP, serverPort);
  } else {
    Serial.println("\n❌ Falha ao conectar WiFi!");
    ESP.restart();
  }
}

bool testarServidor() {
  HTTPClient http;
  
  String url = String("http://") + serverIP + ":" + String(serverPort) + "/health";
  
  http.begin(url);
  http.setTimeout(3000);  // 3 segundos timeout
  
  int httpCode = http.GET();
  bool sucesso = (httpCode == HTTP_CODE_OK);
  
  http.end();
  return sucesso;
}

String enviarParaServidor(camera_fb_t * fb) {
  HTTPClient http;
  
  // Converter para Base64
  Serial.print("🔄 Convertendo para Base64... ");
  String imageBase64 = base64::encode(fb->buf, fb->len);
  Serial.println("OK");
  
  // Preparar JSON
  StaticJsonDocument<200> doc;
  doc["image"] = imageBase64;
  
  String jsonRequest;
  serializeJson(doc, jsonRequest);
  
  // URL do servidor
  String url = String("http://") + serverIP + ":" + 
               String(serverPort) + "/ocr";
  
  Serial.print("📤 Enviando para servidor... ");
  
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  http.setTimeout(10000);  // 10 segundos timeout
  
  int httpCode = http.POST(jsonRequest);
  String textoDetectado = "";
  
  if (httpCode == HTTP_CODE_OK) {
    Serial.println("OK");
    
    String payload = http.getString();
    
    // Parse resposta
    DynamicJsonDocument responseDoc(4096);
    DeserializationError error = deserializeJson(responseDoc, payload);
    
    if (!error) {
      bool success = responseDoc["success"];
      if (success) {
        textoDetectado = responseDoc["texto"].as<String>();
        int caracteres = responseDoc["caracteres"];
        Serial.printf("✅ OCR concluído (%d caracteres)\n", caracteres);
      } else {
        String erro = responseDoc["error"].as<String>();
        Serial.println("❌ Erro no servidor: " + erro);
      }
    } else {
      Serial.println("❌ Erro ao parsear resposta JSON");
    }
  } else {
    Serial.printf("ERRO %d\n", httpCode);
    
    if (httpCode == -1) {
      Serial.println("⚠️  Timeout ou servidor não acessível");
      Serial.println("   Verifique se o servidor está rodando");
    } else {
      String erro = http.getString();
      Serial.println("Detalhes: " + erro);
    }
  }
  
  http.end();
  return textoDetectado;
}
