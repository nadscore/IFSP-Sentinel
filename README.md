# IFSP Sentinel

O **IFSP Sentinel** é um projeto desenvolvido para a disciplina de Internet das Coisas (IoT), com o objetivo de monitorar as condições ambientais de uma sala de servidores e enviar alertas quando forem identificadas situações fora dos limites estabelecidos.

## Como funciona

O projeto utiliza um ESP32 conectado a um sensor DHT22, responsável por medir a temperatura e a umidade do ambiente, e um potenciômetro, utilizado para simular a detecção de água.

O ESP32 realiza a leitura dos sensores, processa os valores e identifica possíveis situações de risco, como temperatura elevada, umidade inadequada ou presença de água.

Quando uma alteração é identificada, o dispositivo envia os dados pela internet para uma aplicação desenvolvida em Node.js e hospedada no Render. Essa aplicação utiliza a API do Brevo para encaminhar uma notificação por e-mail ao destinatário configurado.

## Tecnologias utilizadas

- **ESP32:** microcontrolador responsável pelas leituras e pelo processamento.
- **DHT22:** sensor de temperatura e umidade.
- **Potenciômetro:** simula um sensor de detecção de água.
- **Wokwi:** ambiente utilizado para simular o circuito eletrônico.
- **Node.js e Express:** desenvolvimento da API intermediária.
- **Render:** hospedagem da aplicação.
- **Brevo:** serviço utilizado para envio dos alertas por e-mail.

## Arquitetura

ESP32 → Internet → API Node.js (Render) → Brevo → E-mail.

## Observação

O projeto foi desenvolvido em ambiente de simulação. O potenciômetro não detecta água de verdade, sendo utilizado apenas para representar o comportamento de um sensor de vazamento.

Os limites de temperatura e umidade são valores iniciais para demonstração e precisariam ser validados antes de uma implantação em uma sala de servidores real.
