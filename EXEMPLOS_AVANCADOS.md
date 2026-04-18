# 🚀 Exemplos Avançados e Otimizações

## 📊 Casos de Uso Específicos

### 1. Leitor de Placas de Veículos

```cpp
// Otimizações específicas para placas
void configurarParaPlacas() {
  sensor_t * s = esp_camera_sensor_get();
  
  // Maior contraste e nitidez
  s->set_contrast(s, 2);
  s->set_sharpness(s, 2);
  s->set_saturation(s, -2);  // Quase P&B
  
  // Desligar recursos que podem borrar
  s->set_denoise(s, 0);
  s->set_lenc(s, 0);
  
  // Frame adequado (não muito grande)
  // SVGA (800x600) é ideal para placas
}

// Filtrar apenas placas brasileiras no resultado
bool validarPlacaBrasileira(String texto) {
  // Formato antigo: AAA-1234
  // Formato Mercosul: AAA1A23
  
  texto.toUpperCase();
  texto.replace(" ", "");
  texto.replace("-", "");
  
  // Regex simplificado
  if (texto.length() == 7) {
    // Verifica se tem 3 letras seguidas de 4 números
    bool formato1 = isAlpha(texto[0]) && isAlpha(texto[1]) && 
                    isAlpha(texto[2]) && isDigit(texto[3]) &&
                    isDigit(texto[4]) && isDigit(texto[5]) && 
                    isDigit(texto[6]);
    
    // Ou formato Mercosul: 3 letras, 1 número, 1 letra, 2 números
    bool formato2 = isAlpha(texto[0]) && isAlpha(texto[1]) && 
                    isAlpha(texto[2]) && isDigit(texto[3]) &&
                    isAlpha(texto[4]) && isDigit(texto[5]) && 
                    isDigit(texto[6]);
    
    return formato1 || formato2;
  }
  return false;
}
```

### 2. Sistema de Portaria Inteligente

```cpp
#include <EEPROM.h>
#define EEPROM_SIZE 512

struct Registro {
  char placa[8];
  unsigned long timestamp;
  bool entrada;  // true = entrada, false = saída
};

void salvarRegistro(String placa, bool entrada) {
  Registro reg;
  placa.toCharArray(reg.placa, 8);
  reg.timestamp = millis();
  reg.entrada = entrada;
  
  // Salvar na EEPROM (simplificado)
  int addr = 0;
  EEPROM.put(addr, reg);
  EEPROM.commit();
  
  // Também enviar para servidor/banco de dados
  enviarParaServidor(reg);
}

void monitorarEntradaSaida() {
  camera_fb_t * fb = esp_camera_fb_get();
  String placa = fazerOCR(fb);
  esp_camera_fb_return(fb);
  
  if (validarPlacaBrasileira(placa)) {
    // Verificar se é entrada ou saída
    bool entrada = verificarDirecao();
    
    salvarRegistro(placa, entrada);
    
    Serial.print(entrada ? "🚗 ENTRADA: " : "🚙 SAÍDA: ");
    Serial.println(placa);
    
    // Abrir cancela (GPIO)
    abrirCancela();
  }
}
```

### 3. Digitalizador de Documentos

```cpp
// Capturar várias páginas sequencialmente
void digitalizarDocumento(int numPaginas) {
  for (int i = 0; i < numPaginas; i++) {
    Serial.printf("\n📄 Página %d/%d\n", i+1, numPaginas);
    Serial.println("Pressione qualquer tecla para continuar...");
    
    while (!Serial.available()) {
      delay(100);
    }
    Serial.read();  // Limpar buffer
    
    // Capturar com qualidade máxima
    camera_fb_t * fb = capturarAltaQualidade();
    
    // Salvar localmente no SD Card
    salvarNoSD(fb, i);
    
    // Fazer OCR
    String texto = fazerOCR(fb);
    
    // Salvar texto
    salvarTextoNoSD(texto, i);
    
    esp_camera_fb_return(fb);
    
    Serial.println("✅ Página salva!");
  }
  
  Serial.println("\n✅ Digitalização completa!");
}

camera_fb_t* capturarAltaQualidade() {
  sensor_t * s = esp_camera_sensor_get();
  
  // Máxima resolução
  s->set_framesize(s, FRAMESIZE_UXGA);  // 1600x1200
  s->set_quality(s, 5);  // Melhor qualidade
  
  delay(100);  // Tempo para ajustar
  
  digitalWrite(FLASH_GPIO_NUM, HIGH);
  delay(200);
  
  camera_fb_t * fb = esp_camera_fb_get();
  
  digitalWrite(FLASH_GPIO_NUM, LOW);
  
  return fb;
}
```

### 4. Leitor de Códigos e Etiquetas

```cpp
// Detectar e extrair códigos específicos
struct CodigoDetectado {
  String tipo;      // "barcode", "qr", "texto"
  String valor;
  int confianca;
};

CodigoDetectado detectarCodigo(String textoOCR) {
  CodigoDetectado codigo;
  
  // Limpar texto
  textoOCR.trim();
  textoOCR.replace(" ", "");
  
  // Detectar código de barras numérico (EAN-13)
  if (textoOCR.length() == 13 && isNumerico(textoOCR)) {
    codigo.tipo = "EAN13";
    codigo.valor = textoOCR;
    codigo.confianca = 90;
    return codigo;
  }
  
  // Detectar número de série (formato: SN-XXXXXX)
  if (textoOCR.startsWith("SN") || textoOCR.startsWith("S/N")) {
    codigo.tipo = "SerialNumber";
    codigo.valor = extrairSerial(textoOCR);
    codigo.confianca = 85;
    return codigo;
  }
  
  // Código genérico
  codigo.tipo = "Texto";
  codigo.valor = textoOCR;
  codigo.confianca = 70;
  
  return codigo;
}

bool isNumerico(String str) {
  for (int i = 0; i < str.length(); i++) {
    if (!isDigit(str[i])) return false;
  }
  return true;
}
```

---

## ⚡ Otimizações de Performance

### 1. Reduzir Latência

```cpp
// Usar buffer duplo para não bloquear
camera_fb_t *fb1 = NULL;
camera_fb_t *fb2 = NULL;
bool processandoBuffer1 = false;

void loop() {
  if (!processandoBuffer1 && fb1 == NULL) {
    fb1 = esp_camera_fb_get();
  }
  
  if (fb1 != NULL && !processandoBuffer1) {
    processandoBuffer1 = true;
    
    // Processar em thread separada (se possível)
    xTaskCreate(
      processarOCRTask,
      "OCR",
      4096,
      fb1,
      1,
      NULL
    );
  }
}

void processarOCRTask(void* parameter) {
  camera_fb_t* fb = (camera_fb_t*)parameter;
  
  String resultado = fazerOCR(fb);
  
  // Usar resultado...
  
  esp_camera_fb_return(fb);
  processandoBuffer1 = false;
  
  vTaskDelete(NULL);
}
```

### 2. Comprimir Imagem Antes de Enviar

```cpp
// Redimensionar imagem para economizar banda
camera_fb_t* redimensionarImagem(camera_fb_t* fb, int novaLargura) {
  // Implementação simplificada
  // Use biblioteca de redimensionamento se necessário
  
  // Para OCR, 800x600 geralmente é suficiente
  // Economiza ~70% de dados vs UXGA
  
  return fb;
}

// Ajustar qualidade JPEG dinamicamente
void ajustarQualidade(int qualidade) {
  sensor_t * s = esp_camera_sensor_get();
  s->set_quality(s, qualidade);  // 10-63 (menor = melhor)
}
```

### 3. Cache e Deduplicação

```cpp
#include <MD5Builder.h>

String hashUltimaImagem = "";

bool imagemJaProcessada(camera_fb_t* fb) {
  // Calcular hash da imagem
  MD5Builder md5;
  md5.begin();
  md5.add(fb->buf, fb->len);
  md5.calculate();
  String hash = md5.toString();
  
  // Comparar com última
  if (hash == hashUltimaImagem) {
    return true;  // Imagem duplicada
  }
  
  hashUltimaImagem = hash;
  return false;
}

void loop() {
  camera_fb_t * fb = esp_camera_fb_get();
  
  // Pular se imagem não mudou
  if (imagemJaProcessada(fb)) {
    Serial.println("⏭️  Imagem duplicada, pulando...");
    esp_camera_fb_return(fb);
    return;
  }
  
  // Processar...
}
```

---

## 🔋 Economia de Energia

### 1. Deep Sleep Entre Capturas

```cpp
#define uS_TO_S_FACTOR 1000000
#define TIME_TO_SLEEP  30  // 30 segundos

void entrarDeepSleep() {
  Serial.println("💤 Entrando em Deep Sleep...");
  
  esp_sleep_enable_timer_wakeup(TIME_TO_SLEEP * uS_TO_S_FACTOR);
  esp_deep_sleep_start();
}

void loop() {
  // Capturar e processar
  camera_fb_t * fb = esp_camera_fb_get();
  String resultado = fazerOCR(fb);
  esp_camera_fb_return(fb);
  
  // Enviar resultado...
  
  // Dormir até próxima captura
  entrarDeepSleep();
}
```

### 2. Desligar WiFi Quando Não Usar

```cpp
void economizarEnergia() {
  // Processar localmente quando possível
  if (podeProcessarLocal) {
    WiFi.mode(WIFI_OFF);
    btStop();
  }
  
  // Ligar apenas quando necessário
  if (precisaEnviar) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
      delay(100);
    }
    
    enviarDados();
    
    WiFi.disconnect();
    WiFi.mode(WIFI_OFF);
  }
}
```

---

## 🎨 Melhorias de Qualidade OCR

### 1. Pré-processamento de Imagem

Para servidor local, adicione ao `servidor_ocr_local.py`:

```python
from PIL import ImageEnhance, ImageFilter

def preprocessar_imagem(image):
    """Melhorar imagem antes do OCR"""
    
    # Converter para escala de cinza
    if image.mode != 'L':
        image = image.convert('L')
    
    # Aumentar contraste
    enhancer = ImageEnhance.Contrast(image)
    image = enhancer.enhance(2.0)
    
    # Aumentar nitidez
    image = image.filter(ImageFilter.SHARPEN)
    
    # Binarização (preto e branco puro)
    # Ajuste o threshold conforme necessário
    threshold = 128
    image = image.point(lambda p: 255 if p > threshold else 0)
    
    return image

# No endpoint /ocr, antes do OCR:
image = preprocessar_imagem(image)
texto = pytesseract.image_to_string(image, lang='por+eng', config=config)
```

### 2. Treinamento Customizado Tesseract

```bash
# Baixar dados de treinamento adicionais
# Para placas de carro, você pode criar um modelo customizado

# 1. Coletar imagens de placas
# 2. Anotar textos (criar ground truth)
# 3. Treinar modelo com tesseract
# 4. Usar modelo customizado

# No servidor Python:
custom_config = r'--tessdata-dir "/caminho/para/tessdata" --psm 7'
texto = pytesseract.image_to_string(image, config=custom_config)
```

---

## 📱 Interface Web (Bônus)

Adicione ao `servidor_ocr_local.py` para visualizar resultados:

```python
@app.route('/dashboard')
def dashboard():
    """Interface web para visualizar resultados"""
    return """
    <!DOCTYPE html>
    <html>
    <head>
        <title>ESP32-CAM OCR Dashboard</title>
        <style>
            body { font-family: Arial; margin: 20px; }
            #resultado { 
                border: 2px solid #333; 
                padding: 20px; 
                margin-top: 20px;
                min-height: 100px;
            }
            .imagem { max-width: 600px; }
        </style>
        <script>
            function atualizarResultados() {
                fetch('/ultimos-resultados')
                    .then(r => r.json())
                    .then(data => {
                        document.getElementById('resultado').innerHTML = 
                            '<h3>Último OCR:</h3>' + 
                            '<pre>' + data.texto + '</pre>' +
                            '<p>Timestamp: ' + data.timestamp + '</p>';
                    });
            }
            
            setInterval(atualizarResultados, 2000);  // Atualiza a cada 2s
        </script>
    </head>
    <body>
        <h1>🔍 ESP32-CAM OCR Dashboard</h1>
        <div id="resultado">Aguardando dados...</div>
    </body>
    </html>
    """
```

---

## 🐛 Debug e Logs

### 1. Sistema de Logs Detalhado

```cpp
enum LogLevel {
  LOG_ERROR,
  LOG_WARNING,
  LOG_INFO,
  LOG_DEBUG
};

LogLevel currentLogLevel = LOG_INFO;

void log(LogLevel level, String message) {
  if (level > currentLogLevel) return;
  
  String prefix;
  switch(level) {
    case LOG_ERROR:   prefix = "❌ ERROR: "; break;
    case LOG_WARNING: prefix = "⚠️  WARN:  "; break;
    case LOG_INFO:    prefix = "ℹ️  INFO:  "; break;
    case LOG_DEBUG:   prefix = "🔍 DEBUG: "; break;
  }
  
  Serial.println(prefix + message);
}

// Uso:
log(LOG_INFO, "Iniciando captura");
log(LOG_ERROR, "Falha ao conectar WiFi");
log(LOG_DEBUG, "Frame size: " + String(fb->len));
```

### 2. Salvar Imagens Problemáticas

```cpp
#include "SD_MMC.h"

void salvarImagemDeDebug(camera_fb_t* fb, String motivo) {
  if (!SD_MMC.begin()) {
    Serial.println("❌ Falha ao montar SD Card");
    return;
  }
  
  String filename = "/debug_" + String(millis()) + ".jpg";
  
  File file = SD_MMC.open(filename, FILE_WRITE);
  if (file) {
    file.write(fb->buf, fb->len);
    file.close();
    Serial.println("💾 Debug salvo: " + filename + " (" + motivo + ")");
  }
  
  SD_MMC.end();
}

// Uso quando OCR falhar:
if (resultado.length() == 0) {
  salvarImagemDeDebug(fb, "OCR vazio");
}
```

---

## 💡 Dicas Finais

1. **Teste com diferentes iluminações** - Capture em várias condições
2. **Calibre a distância** - Muito perto = fora de foco, muito longe = pixelizado
3. **Mantenha câmera estável** - Movimento = blur = OCR ruim
4. **Use tripé ou suporte fixo** - Para aplicações permanentes
5. **Monitore temperatura** - ESP32-CAM aquece, considere dissipador
6. **Backup de energia** - Para portaria, use UPS/bateria
7. **Rede estável** - WiFi fraco = timeouts e falhas

**Boa sorte com seu projeto! 🚀**
