# SATU - Sistema Adaptativo de Temperatura e Umidade

Este repositorio contém o código para fazer o projeto MVP (minimal valuer project) funcionar.

  # Hardware Necessário e Pinagem Física

O SATU é um sistema projetado para otimizar o controle ambiental, integrando monitoramento em tempo real, automação e interface amigável para o usuário.

## Hardware Necessário e Pinagem Física

O cérebro deste protótipo é o microcontrolador ESP32. O mapeamento abaixo descreve as conexões físicas obrigatórias para o correto funcionamento do firmware:

| Componente Físico | Pino (GPIO) | Tipo de Sinal | Notas de Montagem |
:--- | :--- | :--- | :--- |
| Sensor DHT11 (Dados) | GPIO 4 | Entrada Digital | Ligar no pino de sinal. Exige resistor de pull-up (ex: 10kΩ) entre VCC e Dados. |
| Buzzer | GPIO 2 | Saída Digital | Atuador de alertas sonoros. |
| Módulo Laser | GPIO 15 | Saída Digital | Emissor da barreira óptica para contagem de pessoas. |
| Sensor LDR (Luz) | GPIO 34 | Entrada Analógica | Requer circuito divisor de tensão com resistor (ex: 10kΩ) ligado ao GND. |
| Ultrassônico (TRIG) | GPIO 5 | Saída Digital | Envia o pulso sonoro da barreira. |
| Ultrassônico (ECHO) | GPIO 18 | Entrada Digital | Recebe o retorno do pulso sonoro. |
| Motor / Relé | GPIO 19 | Saída Digital | Simula o compressor do Ar-Condicionado. |
| LED RGB (Vermelho/R) | GPIO 21 | Saída Digital | Configurado via código como Ânodo Comum (ligar pino comum no 3.3V). |
| LED RGB (Verde/G) | GPIO 22 | Saída Digital | Requer resistor limitador de corrente (ex: 220Ω ou 330Ω). |
| LED RGB (Azul/B) | GPIO 23 | Saída Digital | Requer resistor limitador de corrente (ex: 220Ω ou 330Ω). |

> **Atenção à Alimentação:** O ESP32 trabalha com nível lógico de 3.3V. Se utilizar um sensor ultrassônico padrão HC-SR04 de 5V, alimente-o pelo pino VIN (5V) e utilize um divisor de tensão no pino ECHO para não enviar 5V diretamente para a porta 18 do ESP32.

## Configuração da Nuvem (Blynk IoT)

A ponte de comunicação remota utiliza a plataforma Blynk IoT. No seu aplicativo Blynk, configure os seguintes Pinos Virtuais:

* **V0 (Slider):** Recebe a temperatura desejada manualmente no modo Doméstico/Crítico.
* **V1 (Value Display):** Envia a temperatura atual real lida pelo sensor DHT11.
* **V2 (Value Display):** Envia a contagem de ocupação calculada pela Barreira Dupla de sensores.
* **V3 (Menu Dropdown):** Altera o perfil do sistema: (1) Doméstico, (2) Crítico, (3) Comercial.
* **V4 (URL Button):** Fornece o link dinâmico para a página web HTML de votação hospedada no próprio chip ESP32.

## Instalação e Execução do Software

Siga os passos abaixo para compilar e carregar o código na placa:

1. Abra a Arduino IDE e certifique-se de ter as bibliotecas instaladas: `WiFi.h`, `WiFiClient.h`, `WebServer.h`, `BlynkSimpleEsp32.h` e `DHT.h`.
2. Abra o arquivo principal do projeto no repositório (`/hardware/codigo.ino`).
3. Localize as credenciais no topo do código e insira os dados do seu roteador Wi-Fi (o ESP32 se conecta apenas em redes 2.4GHz):

    ```cpp
    char ssid[] = "NOME_DA_SUA_REDE"; 
    char pass[] = "SENHA_DA_REDE"; 
    ```

4. Substitua as definições obrigatórias do painel Blynk (`BLYNK_TEMPLATE_ID`, `BLYNK_TEMPLATE_NAME`, e `BLYNK_AUTH_TOKEN`) pelas fornecidas na sua conta.
5. Selecione a placa correspondente ao seu ESP32 na IDE, escolha a porta COM correta e clique em **Carregar**.
6. Abra o Monitor Serial (baud rate `115200`) para visualizar a rotina de conexão e obter o endereço IP local gerado.

## Como Testar o Modo de Votação (Comercial)

1. Pelo app Blynk, altere o Menu Dropdown (**V3**) para a opção **3 (Comercial)**.
   
2. Clique no Botão de URL (**V4**) que ficará visível no app.
 
3. Você será redirecionado para a interface HTML hospedada diretamente na placa.
  
4. Os votos inseridos nessa página calculam automaticamente a média (`tempComercial`), adaptando a atuação do ar-condicionado sem depender de processamento externo.


