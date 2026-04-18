# 📚 Guia Completo - ESP32-CAM OCR

## 🎯 Visão Geral do Projeto

Este projeto permite que sua ESP32-CAM leia textos e placas usando Inteligência Artificial. Você tem 3 opções:

1. **Google Vision API** - OCR tradicional, muito preciso
2. **Claude API** - IA avançada, entende contexto
3. **Servidor Local** - Grátis, privado, roda em seu PC/Raspberry Pi

---

## 🛠️ Preparação do Hardware

### Material Necessário
- ESP32-CAM (AI Thinker)
- Módulo USB-Serial (FTDI ou CP2102)
- Jumpers
- Fonte 5V (ou USB)

### Conexões para Programação

```
ESP32-CAM  -->  USB-Serial
─────────────────────────
5V         -->  5V
GND        -->  GND
U0R (RX)   -->  TX
U0T (TX)   -->  RX
GPIO 0     -->  GND (apenas durante upload)
```

⚠️ **IMPORTANTE**: Conecte GPIO 0 ao GND apenas durante o upload. Depois desconecte para rodar o programa!

---

## 💻 Configuração do Arduino IDE

### 1. Instalar Arduino IDE
Baixe em: https://www.arduino.cc/en/software

### 2. Adicionar Suporte ESP32

No Arduino IDE:
1. Vá em `File > Preferences`
2. Em "Additional Board Manager URLs", adicione:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
3. Vá em `Tools > Board > Boards Manager`
4. Procure "esp32" e instale "ESP32 by Espressif Systems"

### 3. Instalar Bibliotecas

Vá em `Tools > Manage Libraries` e instale:
- **ArduinoJson** (by Benoit Blanchon) - versão 6.x
- **Base64** (by Densaugeo)

### 4. Configurar Placa

Em `Tools`:
- Board: "AI Thinker ESP32-CAM"
- Upload Speed: 115200
- Flash Frequency: 80MHz
- Partition Scheme: "Huge APP (3MB No OTA/1MB SPIFFS)"
- Port: Selecione a porta do seu adaptador USB-Serial

---

## 🔑 Obter API Keys

### Opção 1: Google Vision API (Recomendado para Iniciantes)

1. Acesse: https://console.cloud.google.com
2. Crie um novo projeto
3. Ative a "Cloud Vision API"
4. Vá em "Credentials" → "Create Credentials" → "API Key"
5. Copie a API key

**Custo**: 1000 requisições GRÁTIS por mês
**Depois**: ~$1.50 por 1000 requisições

### Opção 2: Claude API (Mais Inteligente)

1. Acesse: https://console.anthropic.com
2. Crie uma conta
3. Vá em "API Keys"
4. Clique em "Create Key"
5. Copie a key (começa com `sk-ant-...`)

**Custo**: 
- Claude Haiku: ~$0.25 por 1M tokens de entrada
- Claude Sonnet: ~$3 por 1M tokens de entrada
- Uma imagem ≈ 1000-2000 tokens

⚠️ Você precisa adicionar créditos (mínimo $5)

---

## 📝 Como Usar

### 1. Escolha seu Código

- **Fácil e preciso**: `ESP32_CAM_OCR_GoogleVision.ino`
- **Inteligente**: `ESP32_CAM_OCR_Claude.ino`
- **Grátis/Local**: `ESP32_CAM_OCR_Servidor_Local.ino` (veja seção abaixo)

### 2. Configure WiFi e API Key

Abra o arquivo `.ino` e modifique:

```cpp
const char* ssid = "SEU_WIFI";              // Nome da sua rede
const char* password = "SUA_SENHA";         // Senha do WiFi
const char* googleApiKey = "SUA_API_KEY";   // Sua chave da API
```

### 3. Upload do Código

1. Conecte GPIO 0 ao GND
2. Pressione o botão RESET na ESP32-CAM
3. Clique em Upload no Arduino IDE
4. Aguarde "Connecting......" aparecer
5. Pressione RESET novamente se não conectar
6. Após upload, **REMOVA** o jumper do GPIO 0
7. Pressione RESET para iniciar

### 4. Monitorar Resultados

1. Abra `Tools > Serial Monitor`
2. Configure para **115200 baud**
3. Você verá:
   ```
   📸 Capturando imagem...
   ✅ Imagem capturada: 15234 bytes
   📤 Enviando para API...
   ✅ OCR bem sucedido!
   
   📝 TEXTO DETECTADO:
   ─────────────────────
   ABC-1234
   ─────────────────────
   ```

---

## 🏠 Opção 3: Servidor Local (GRÁTIS)

Para processar imagens localmente sem APIs pagas:

### Servidor Python + Tesseract

1. **Instale Tesseract OCR**
   
   **Windows**:
   - Baixe: https://github.com/UB-Mannheim/tesseract/wiki
   - Instale e anote o caminho (ex: `C:\Program Files\Tesseract-OCR`)
   
   **Linux**:
   ```bash
   sudo apt install tesseract-ocr
   sudo apt install libtesseract-dev
   ```
   
   **Mac**:
   ```bash
   brew install tesseract
   ```

2. **Instale Python e bibliotecas**:
   ```bash
   pip install flask pillow pytesseract
   ```

3. **Rode o servidor** (veja arquivo `servidor_ocr_local.py`)

4. **Use o código ESP32** (veja arquivo `ESP32_CAM_OCR_Servidor_Local.ino`)

---

## 🎨 Melhorando a Qualidade do OCR

### Dicas de Iluminação
- ✅ Boa iluminação ambiente
- ✅ Evite sombras diretas
- ✅ Flash LED integrado ajuda
- ❌ Evite luz muito forte (estourada)

### Ajustes da Câmera (no código)

```cpp
sensor_t * s = esp_camera_sensor_get();

// Para texto preto em fundo branco
s->set_brightness(s, 0);     // Brilho normal
s->set_contrast(s, 2);       // Alto contraste

// Para baixa luz
s->set_brightness(s, 1);     // Mais brilho
s->set_aec_value(s, 400);    // Exposição maior
```

### Distância Ideal
- **Placas de carro**: 30-50cm
- **Placas de rua**: 50-100cm
- **Texto pequeno**: 20-30cm

---

## 🐛 Solução de Problemas

### "Failed to connect to WiFi"
- Verifique SSID e senha
- Verifique se ESP32-CAM está próxima do roteador
- Alguns roteadores 5GHz não funcionam (use 2.4GHz)

### "Camera init failed"
- Verifique conexões dos pinos
- Tente apertar RESET
- Verifique se placa está selecionada corretamente

### "HTTP Error 401" (Google Vision)
- API key incorreta
- API não foi ativada no Google Cloud Console
- Limite de requisições grátis atingido

### "HTTP Error 401" (Claude)
- API key incorreta (deve começar com `sk-ant-`)
- Sem créditos na conta
- Verifique em https://console.anthropic.com

### "Nenhum texto detectado"
- Melhore iluminação
- Ajuste distância
- Aumente contraste na câmera
- Teste com texto maior/mais claro

### "Out of memory"
- Reduza `frame_size` para FRAMESIZE_VGA
- Aumente `jpeg_quality` para 15-20
- Verifique se PSRAM está funcionando

---

## 📊 Comparação das Opções

| Característica | Google Vision | Claude API | Servidor Local |
|----------------|---------------|------------|----------------|
| **Precisão OCR** | ⭐⭐⭐⭐⭐ | ⭐⭐⭐⭐ | ⭐⭐⭐ |
| **Entende Contexto** | ❌ | ✅✅✅ | ❌ |
| **Custo** | 1000/mês grátis | Pago desde início | 100% Grátis |
| **Latência** | ~1-2s | ~2-4s | ~0.5-1s (LAN) |
| **Privacidade** | ❌ (nuvem) | ❌ (nuvem) | ✅✅✅ |
| **Requer Internet** | ✅ | ✅ | ❌ (só WiFi local) |
| **Configuração** | Fácil | Fácil | Média |

---

## 💡 Ideias de Projetos

1. **Leitor de Placas de Carro** - Registrar entrada/saída
2. **Digitalizador de Documentos** - OCR de textos impressos
3. **Leitor de Códigos** - Ler números de série, lotes
4. **Assistente de Leitura** - Ajudar pessoas com deficiência visual
5. **Monitoramento de Painéis** - Ler displays LCD/LED remotamente
6. **Sistema de Inventário** - Ler etiquetas e códigos

---

## 📚 Recursos Adicionais

- [Documentação ESP32-CAM](https://github.com/espressif/esp32-camera)
- [Google Vision API Docs](https://cloud.google.com/vision/docs)
- [Claude API Docs](https://docs.anthropic.com)
- [Tesseract OCR](https://github.com/tesseract-ocr/tesseract)

---

## 🤝 Precisa de Ajuda?

Se tiver dúvidas:
1. Verifique a seção "Solução de Problemas"
2. Teste com Serial Monitor aberto
3. Tire foto do setup e das mensagens de erro

**Boa sorte com seu projeto! 🚀**
