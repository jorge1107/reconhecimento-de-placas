# 📸 ESP32-CAM OCR - Leitura Inteligente de Placas e Textos

Projeto completo para usar sua **ESP32-CAM** com **Inteligência Artificial** para ler placas de veículos, textos, códigos e muito mais!

## 🎯 O Que Este Projeto Faz?

Transforma sua ESP32-CAM em um leitor inteligente que pode:
- 🚗 Ler placas de veículos (formato antigo e Mercosul)
- 📄 Digitalizar documentos e extrair texto
- 🏷️ Ler etiquetas, códigos de barras e números de série
- 🚦 Criar sistemas de monitoramento e controle de acesso
- 📊 E muito mais!

## 📦 O Que Está Incluído?

### 🔧 Códigos Arduino (.ino)
1. **ESP32_CAM_OCR_GoogleVision.ino** - Usa Google Vision API (recomendado para iniciantes)
2. **ESP32_CAM_OCR_Claude.ino** - Usa Claude API (mais inteligente, entende contexto)
3. **ESP32_CAM_OCR_Servidor_Local.ino** - Usa servidor local (100% grátis, privado)

### 🐍 Servidor Python
- **servidor_ocr_local.py** - Servidor local com Tesseract OCR (grátis!)

### 📚 Documentação
- **GUIA_INSTALACAO.md** - Passo a passo completo para iniciantes
- **EXEMPLOS_AVANCADOS.md** - Casos de uso avançados e otimizações
- **README.md** - Este arquivo

## 🚀 Início Rápido

### Opção 1: Google Vision API (Mais Fácil)

1. **Configure a API**:
   - Acesse: https://console.cloud.google.com
   - Crie projeto e ative "Cloud Vision API"
   - Gere uma API key

2. **Abra o código**: `ESP32_CAM_OCR_GoogleVision.ino`

3. **Configure WiFi e API**:
   ```cpp
   const char* ssid = "SUA_REDE";
   const char* password = "SUA_SENHA";
   const char* googleApiKey = "SUA_KEY";
   ```

4. **Faça upload** para a ESP32-CAM

5. **Pronto!** Veja os resultados no Serial Monitor

### Opção 2: Servidor Local (Grátis)

1. **Instale Tesseract**:
   - Windows: https://github.com/UB-Mannheim/tesseract/wiki
   - Linux: `sudo apt install tesseract-ocr`

2. **Instale Python**:
   ```bash
   pip install flask pillow pytesseract
   ```

3. **Rode o servidor**:
   ```bash
   python servidor_ocr_local.py
   ```

4. **Configure ESP32**:
   - Abra `ESP32_CAM_OCR_Servidor_Local.ino`
   - Coloque o IP do seu computador:
     ```cpp
     const char* serverIP = "192.168.1.100";  // SEU IP AQUI
     ```

5. **Upload e teste!**

## 📖 Documentação Completa

Para instruções detalhadas, leia:

- **[GUIA_INSTALACAO.md](GUIA_INSTALACAO.md)** - Instalação completa do zero
- **[EXEMPLOS_AVANCADOS.md](EXEMPLOS_AVANCADOS.md)** - Casos de uso e otimizações

## 💰 Comparação de Opções

| Característica | Google Vision | Claude API | Servidor Local |
|----------------|---------------|------------|----------------|
| **Dificuldade** | ⭐⭐ | ⭐⭐ | ⭐⭐⭐ |
| **Precisão** | ⭐⭐⭐⭐⭐ | ⭐⭐⭐⭐ | ⭐⭐⭐ |
| **Custo** | 1000 grátis/mês | Pago | 100% Grátis |
| **Privacidade** | ❌ | ❌ | ✅✅✅ |
| **Internet** | Necessária | Necessária | Só WiFi local |
| **Contexto IA** | ❌ | ✅✅✅ | ❌ |

## 🎬 Exemplos de Uso

### Sistema de Portaria
```cpp
// Detecta placas e abre cancela automaticamente
if (validarPlacaBrasileira(placa)) {
  abrirCancela();
  registrarEntrada(placa);
}
```

### Leitor de Documentos
```cpp
// Digitaliza múltiplas páginas
digitalizarDocumento(10);  // 10 páginas
```

### Monitor de Painéis
```cpp
// Lê displays remotamente
String temperatura = lerDisplay();
enviarParaNuvem(temperatura);
```

## 🛠️ Requisitos

### Hardware
- ESP32-CAM (AI Thinker ou similar)
- Adaptador USB-Serial (FTDI ou CP2102)
- Fonte 5V
- Cabo USB
- (Opcional) Tripé ou suporte

### Software
- Arduino IDE 2.x
- Biblioteca ESP32
- ArduinoJson
- Base64
- (Para servidor local) Python 3.x + Tesseract

## ⚡ Características

- ✅ **Fácil de usar** - Código comentado e documentado
- ✅ **Flexível** - 3 opções de processamento
- ✅ **Otimizado** - Configurações para diferentes cenários
- ✅ **Completo** - Exemplos práticos incluídos
- ✅ **Suporte** - Documentação detalhada

## 🐛 Problemas Comuns

### WiFi não conecta
- Verifique SSID e senha
- Use rede 2.4GHz (5GHz não funciona)
- Aproxime ESP32-CAM do roteador

### Câmera falha
- Verifique seleção de placa no Arduino IDE
- Aperte RESET na ESP32-CAM
- Verifique conexões

### OCR não detecta texto
- Melhore iluminação
- Ajuste distância (30-50cm ideal)
- Aumente contraste na câmera

**Ver solução completa em**: [GUIA_INSTALACAO.md](GUIA_INSTALACAO.md)

## 📝 Licença

Este projeto é fornecido como está, para fins educacionais e de desenvolvimento.

## 🤝 Contribuindo

Sugestões e melhorias são bem-vindas!

## 📧 Suporte

Se tiver problemas:
1. Consulte a documentação
2. Verifique "Solução de Problemas" no guia
3. Teste com Serial Monitor aberto

---

**Desenvolvido com ❤️ para a comunidade maker brasileira**

🚀 **Bom projeto!**
