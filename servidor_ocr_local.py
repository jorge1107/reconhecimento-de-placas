"""
Servidor Local OCR com Tesseract
Para usar com ESP32-CAM sem APIs pagas

Instalação:
    pip install flask pillow pytesseract

Windows - Configure o caminho do Tesseract abaixo
Linux/Mac - Funciona automaticamente se instalado
"""

from flask import Flask, request, jsonify
from PIL import Image
import pytesseract
import io
import base64
import logging

app = Flask(__name__)

# ========== CONFIGURAÇÃO DO TESSERACT ==========
# WINDOWS: Descomente e ajuste o caminho se necessário
# pytesseract.pytesseract.tesseract_cmd = r'C:\Program Files\Tesseract-OCR\tesseract.exe'

# Linux/Mac geralmente não precisa configurar

# ========== CONFIGURAÇÃO DO SERVIDOR ==========
PORT = 5000  # Porta do servidor
DEBUG = True  # Mostrar logs detalhados

# Configurar logging
logging.basicConfig(level=logging.INFO)
logger = logging.getLogger(__name__)

@app.route('/')
def home():
    """Página inicial - verificar se servidor está rodando"""
    return """
    <h1>🔍 Servidor OCR Local</h1>
    <p>Servidor está rodando!</p>
    <p>Use o endpoint POST /ocr para enviar imagens</p>
    <p>Formato esperado: {"image": "base64_string"}</p>
    """

@app.route('/ocr', methods=['POST'])
def processar_ocr():
    """
    Endpoint principal para OCR
    Recebe imagem em base64 e retorna texto extraído
    """
    try:
        # Receber dados
        data = request.get_json()
        
        if not data or 'image' not in data:
            return jsonify({
                'success': False,
                'error': 'Nenhuma imagem enviada. Use {"image": "base64..."}'
            }), 400
        
        image_base64 = data['image']
        logger.info(f"📥 Recebida imagem: {len(image_base64)} caracteres base64")
        
        # Decodificar base64
        try:
            image_data = base64.b64decode(image_base64)
            image = Image.open(io.BytesIO(image_data))
            logger.info(f"✅ Imagem decodificada: {image.size} pixels, modo {image.mode}")
        except Exception as e:
            logger.error(f"❌ Erro ao decodificar imagem: {e}")
            return jsonify({
                'success': False,
                'error': f'Erro ao decodificar imagem: {str(e)}'
            }), 400
        
        # Configuração do Tesseract para melhor OCR
        # --psm 6: Assume um bloco uniforme de texto
        # --oem 3: Usa LSTM OCR Engine (melhor)
        config = '--psm 6 --oem 3'
        
        # Aplicar OCR
        logger.info("🔍 Processando OCR...")
        texto = pytesseract.image_to_string(
            image, 
            lang='por+eng',  # Português e Inglês
            config=config
        )
        
        # Limpar texto
        texto = texto.strip()
        
        if texto:
            logger.info(f"✅ Texto extraído: {len(texto)} caracteres")
            logger.info(f"📝 Conteúdo: {texto[:100]}...")  # Primeiros 100 chars
        else:
            logger.warning("⚠️  Nenhum texto detectado na imagem")
        
        # Retornar resultado
        return jsonify({
            'success': True,
            'texto': texto,
            'tamanho_imagem': f"{image.size[0]}x{image.size[1]}",
            'caracteres': len(texto)
        })
    
    except Exception as e:
        logger.error(f"❌ Erro no servidor: {e}")
        return jsonify({
            'success': False,
            'error': str(e)
        }), 500

@app.route('/health', methods=['GET'])
def health_check():
    """Verificar saúde do servidor"""
    try:
        # Testar se Tesseract está instalado
        version = pytesseract.get_tesseract_version()
        return jsonify({
            'status': 'ok',
            'tesseract_version': str(version),
            'message': 'Servidor OCR funcionando!'
        })
    except Exception as e:
        return jsonify({
            'status': 'error',
            'error': str(e),
            'message': 'Tesseract não encontrado ou não configurado'
        }), 500

if __name__ == '__main__':
    print("\n" + "="*50)
    print("🚀 Iniciando Servidor OCR Local")
    print("="*50)
    print(f"📡 Porta: {PORT}")
    print(f"🌐 Acesse: http://localhost:{PORT}")
    print(f"🔍 Endpoint OCR: http://localhost:{PORT}/ocr")
    print(f"❤️  Health Check: http://localhost:{PORT}/health")
    print("="*50)
    print("\n⚠️  Para acessar de outros dispositivos na rede:")
    print("   Use: host='0.0.0.0' abaixo")
    print("   E acesse via IP local (ex: http://192.168.1.100:5000)")
    print("\n")
    
    # Iniciar servidor
    # Para acesso apenas local: host='127.0.0.1'
    # Para acesso na rede local: host='0.0.0.0'
    app.run(
        host='0.0.0.0',  # Aceita conexões de qualquer IP na rede
        port=PORT,
        debug=DEBUG
    )
