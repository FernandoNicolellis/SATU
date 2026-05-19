// Definições OBRIGATÓRIAS do Blynk (Cole aqui as linhas geradas pelo seu painel)
#define BLYNK_TEMPLATE_ID "TMPL2KQTgxNnJ"
#define BLYNK_TEMPLATE_NAME "satu"
#define BLYNK_AUTH_TOKEN "jldZ105-_9mYo7WZegp7YGtFtEaikUXk"

#include <WiFi.h>
#include <WiFiClient.h>
#include <WebServer.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>

// Credenciais do seu Wi-Fi
char ssid[] = "Galdino_externo";
char pass[] = "joaoneto";

WebServer server(80);

// ==========================================
// MAPEAMENTO DE PINOS FÍSICOS
// ==========================================
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

const int pinBuzzer = 2;
const int pinLaser = 15;
const int pinLDR = 34;
const int pinTrig = 5;
const int pinEcho = 18;
const int pinMotor = 19; 
const int pinLedR = 21;
const int pinLedG = 22;
const int pinLedB = 23;

// ==========================================
// VARIÁVEIS DO SISTEMA
// ==========================================
float umidade = 0.0, temperatura = 0.0;
float tempDesejada = 24.0; // Agora essa é a tempBlynk (do slider)
long duracao;
float distancia;
int leituraLDR;

// Configurações
int limiarLDR = 2000; 
int distanciaPorta = 30; 
bool ledAnodoComum = true; // Mude para true se o LED for Anodo Comum

// Contagem e Tempos
int pessoasNaSala = 0;
bool passouUltra = false;
bool passouLaser = false;
unsigned long tempoUltra = 0;
unsigned long tempoLaser = 0;
unsigned long timeoutPassagem = 2000; 

// Temporizadores para controle de fluxo
unsigned long tempoUltimaLeituraDHT = 0; 
unsigned long tempoEnvioBlynk = 0;

// NOVAS VARIÁVEIS HÍBRIDAS
int modoSistema = 1; // 1=Doméstico, 2=Crítico, 3=Comercial
float tempComercial = 24.0;  
float somaVotos = 0;
int totalVotos = 0;
String ipLocal = "";

// ==========================================
// PÁGINA WEB DE VOTAÇÃO (COMERCIAL)
// ==========================================
const char htmlComercial[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="pt-BR">
<head><meta charset="UTF-8"><meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Votação - Ar Condicionado</title>
<style>
  body { font-family: Arial, sans-serif; text-align: center; background-color: #e3f2fd; padding: 20px; }
  .btn { display: inline-block; padding: 15px 30px; font-size: 20px; color: white; background-color: #2196F3; border: none; border-radius: 5px; cursor: pointer; margin: 10px; text-decoration: none;}
  .painel { background: white; padding: 20px; border-radius: 10px; box-shadow: 0 4px 8px rgba(0,0,0,0.1); max-width: 400px; margin: 0 auto 30px auto;}
</style>
</head>
<body>
  <h1>Votação do Escritório</h1>
  <div class="painel">
    <h2 style="color: #333;">Média Atual: <span id="media" style="color: #e91e63;">--</span> °C</h2>
    <p>Votos registrados: <span id="votos">0</span></p>
  </div>
  
  <a href="/votar?v=18" class="btn">18°C</a>
  <a href="/votar?v=20" class="btn">20°C</a>
  <a href="/votar?v=22" class="btn">22°C</a>
  <a href="/votar?v=24" class="btn">24°C</a>
  <a href="/votar?v=26" class="btn">26°C</a>
  
  <script>
    setInterval(function() {
      fetch('/status_votos').then(response => response.json()).then(data => {
        document.getElementById('media').innerText = data.media;
        document.getElementById('votos').innerText = data.votos;
      });
    }, 2000);
  </script>
</body>
</html>
)rawliteral";

// ==========================================
// FUNÇÕES DO SERVIDOR E BLYNK
// ==========================================
void handleRoot() { server.send(200, "text/html", htmlComercial); }

void handleVotar() {
  if (server.hasArg("v")) {
    float voto = server.arg("v").toFloat();
    somaVotos += voto;
    totalVotos++;
    tempComercial = somaVotos / totalVotos;
  }
  server.sendHeader("Location", "/");
  server.send(303);
}

void handleStatusVotos() {
  String json = "{\"media\":\"" + String(tempComercial, 1) + "\", \"votos\":\"" + String(totalVotos) + "\"}";
  server.send(200, "application/json", json);
}

// Atualiza a temperatura alvo quando você move o Slider no Blynk
BLYNK_WRITE(V0) {
  tempDesejada = param.asFloat(); 
  Serial.print("Novo Setpoint recebido [V0]: ");
  Serial.println(tempDesejada);
}

// BLYNK: Recebe Mudança de Perfil do Menu (V3) e ajusta a tela
BLYNK_WRITE(V3) {
  modoSistema = param.asInt();
  Serial.print("Perfil alterado no App para: ");
  
  if (modoSistema == 1 || modoSistema == 2) {
    if (modoSistema == 1) Serial.println("DOMESTICO");
    if (modoSistema == 2) Serial.println("CRITICO");
    
    // Mostra o Slider (V0) e Esconde o Botão de URL (V4)
    Blynk.setProperty(V0, "isHidden", false);
    Blynk.setProperty(V4, "isHidden", true);
  }
  else if (modoSistema == 3) {
    Serial.println("COMERCIAL");
    
    // Esconde o Slider (V0) e Mostra o Botão de URL (V4)
    Blynk.setProperty(V0, "isHidden", true);
    Blynk.setProperty(V4, "isHidden", false);
  }
}

// BLYNK: Função de conexão (Executa logo após conectar)
BLYNK_CONNECTED() {
  Blynk.syncVirtual(V3); 
  
  // Envia o link de votação para o Botão de URL (V4)
  String linkVotacao = "http://" + WiFi.localIP().toString();
  Blynk.setProperty(V4, "url", linkVotacao);
  
  Blynk.syncVirtual(V3); 
}

void setup() {
  Serial.begin(115200);

  pinMode(pinLaser, OUTPUT);
  pinMode(pinLDR, INPUT);
  pinMode(pinTrig, OUTPUT);
  pinMode(pinEcho, INPUT);
  pinMode(pinMotor, OUTPUT);
  pinMode(pinBuzzer, OUTPUT);
  pinMode(pinLedR, OUTPUT);
  pinMode(pinLedG, OUTPUT);
  pinMode(pinLedB, OUTPUT);

  digitalWrite(pinLaser, HIGH); 
  digitalWrite(pinMotor, LOW);  
  
  // APAGA O LED ENQUANTO PENSA
  ajustarCorRGB(0, 0, 0);

  dht.begin();

  Serial.println("Conectando ao Wi-Fi e ao Blynk...");
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  Serial.println("Conectado com sucesso!");
  
  ipLocal = WiFi.localIP().toString();
  
  // Configura rotas do Servidor Web
  server.on("/", handleRoot);
  server.on("/votar", handleVotar);
  server.on("/status_votos", handleStatusVotos);
  server.begin();
}

void loop() {
  Blynk.run(); // Mantém a comunicação ativa com o servidor Blynk
  server.handleClient(); // Mantém o servidor web ouvindo os votos

  // 1. LEITURA CLIMÁTICA
  if (millis() - tempoUltimaLeituraDHT > 2000) {
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t)) temperatura = t;
    if (!isnan(h)) umidade = h;
    tempoUltimaLeituraDHT = millis(); 
  }

  // 2. LEITURA DOS SENSORES DE PRESENÇA
  leituraLDR = analogRead(pinLDR);

  digitalWrite(pinTrig, LOW);
  delayMicroseconds(2);
  digitalWrite(pinTrig, HIGH);
  delayMicroseconds(10);
  digitalWrite(pinTrig, LOW);
  duracao = pulseIn(pinEcho, HIGH, 30000); // Proteção com timeout de 30ms
  distancia = (duracao * 0.0343) / 2;

  // 3. LÓGICA DA BARREIRA DUPLA (CONTAGEM DE DIREÇÃO)
  if (distancia > 0 && distancia < distanciaPorta) {
    if (!passouUltra) { passouUltra = true; tempoUltra = millis(); }
  }
  if (leituraLDR < limiarLDR) { // Mantive a sua inversão < limiarLDR
    if (!passouLaser) { passouLaser = true; tempoLaser = millis(); }
  }

  if (passouUltra && passouLaser) {
    if (tempoUltra < tempoLaser) {
      pessoasNaSala++;
      Serial.println(">>> ALGUEM ENTROU! <<<");
      ajustarCorRGB(0, 0, 255); 
    } else {
      if (pessoasNaSala > 0) pessoasNaSala--;
      Serial.println("<<< ALGUEM SAIU! >>>");
      ajustarCorRGB(255, 255, 0); 
    }
    passouUltra = false; passouLaser = false;
    
    // Envia a contagem atualizada imediatamente para o pino V2
    Blynk.virtualWrite(V2, pessoasNaSala); 
    delay(800); 
  }

  if (passouUltra && (millis() - tempoUltra > timeoutPassagem)) passouUltra = false;
  if (passouLaser && (millis() - tempoLaser > timeoutPassagem)) passouLaser = false;

  // 4. LÓGICA DO AR CONDICIONADO HÍBRIDA
  
  float tempAlvoAtual = tempDesejada; // Padrão: V0 do Blynk
  if (modoSistema == 3) tempAlvoAtual = tempComercial; // Se Comercial, usa a média
  
  // Condição que você adicionou
  if (temperatura > tempAlvoAtual) {
    digitalWrite(pinBuzzer, HIGH);
    digitalWrite(pinMotor, HIGH); 
    ajustarCorRGB(255, 0, 0); 
  } else {
    digitalWrite(pinBuzzer, LOW);
    
    if (pessoasNaSala > 0 && temperatura >= tempAlvoAtual) {
      digitalWrite(pinMotor, HIGH); 
      ajustarCorRGB(0, 255, 0); 
    } else {
      digitalWrite(pinMotor, LOW);
      if (pessoasNaSala > 0) {
        ajustarCorRGB(0, 255, 255); 
      } else {
        ajustarCorRGB(0, 0, 0); 
      }
    }
  }

  // 5. ENVIO DE DADOS PERIÓDICO PARA O BLYNK E MONITOR SERIAL
  if (millis() - tempoEnvioBlynk > 1000) {
    Blynk.virtualWrite(V1, temperatura); // Envia temperatura atual para o V1
    
    // Imprime no Monitor Serial para depuração
    Serial.print("Pessoas: "); Serial.print(pessoasNaSala); Serial.print(" | ");
    Serial.print("Alvo: "); Serial.print(tempAlvoAtual, 0); Serial.print("C | ");
    Serial.print("Atual: "); Serial.print(temperatura, 1); Serial.print("C | ");
    Serial.print("Dist: "); Serial.print(distancia, 1); Serial.print("cm | ");
    Serial.print("LDR: "); Serial.println(leituraLDR);

    tempoEnvioBlynk = millis();
  }
}

void ajustarCorRGB(int r, int g, int b) {
  if (ledAnodoComum) {
    digitalWrite(pinLedR, r > 0 ? LOW : HIGH);
    digitalWrite(pinLedG, g > 0 ? LOW : HIGH);
    digitalWrite(pinLedB, b > 0 ? LOW : HIGH);
  } else {
    digitalWrite(pinLedR, r > 0 ? HIGH : LOW);
    digitalWrite(pinLedG, g > 0 ? HIGH : LOW);
    digitalWrite(pinLedB, b > 0 ? HIGH : LOW);
  }
}