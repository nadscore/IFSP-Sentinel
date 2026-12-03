# IFSP Sentinel — envio de alertas por e-mail

Projeto demonstrativo: ESP32 + DHT22 + potenciometro (simulacao de sensor de agua) + API intermediaria Node.js + Brevo.

## Arquitetura

ESP32 -> HTTPS -> API Node.js hospedada no Render -> API transacional do Brevo -> e-mail destinatario.

A chave do Brevo fica somente no ambiente do servidor, nao no sketch do ESP32.

## 1. Criar a API no Render

1. Crie um repositorio GitHub para esta pasta.
2. Envie os arquivos da raiz do projeto para o repositorio.
3. No Render, escolha **New + > Web Service** e conecte o repositorio.
4. Runtime: Node.
5. Build Command: `npm install`
6. Start Command: `npm start`
7. Em **Environment**, cadastre:

| Variavel | Valor |
|---|---|
| `BREVO_API_KEY` | Nova chave API do Brevo |
| `SENDER_EMAIL` | `ifspsentinel@gmail.com` (precisa estar verificado no Brevo) |
| `RECIPIENT_EMAIL` | `nadine.cabral336@gmail.com` |
| `DEVICE_API_KEY` | Uma chave aleatoria longa criada por voce |

Nao coloque a chave real no GitHub. Nao crie um arquivo `.env` dentro do repositorio. O `.env.example` e apenas um modelo sem segredos.

8. Crie o servico e aguarde o deploy.
9. Abra `https://SEU-SERVICO.onrender.com/health`. Deve retornar `{"status":"ok"}`.

## 2. Configurar o ESP32 no Wokwi

Abra `wokwi/ifsp_sentinel.ino` e altere:

- `API_URL`: use a URL do Render terminando em `/alerta`.
- `DEVICE_API_KEY`: use exatamente o valor definido em `DEVICE_API_KEY` no Render.

A chave do dispositivo nao e a chave do Brevo. Para uma demonstracao publica, lembre-se de que qualquer segredo inserido no firmware pode ser extraido por quem tiver acesso ao codigo/dispositivo. O segredo do dispositivo serve como uma barreira simples, nao como protecao forte contra um atacante determinado.

## 3. Testar

1. Inicie a simulacao no Wokwi.
2. Verifique a conexao Wi-Fi.
3. Mude a temperatura do DHT22 para provocar ATENCAO (por exemplo, 29 °C).
4. Verifique o Serial Monitor. A API intermediaria deve responder HTTP 200.
5. Teste CRITICO com 33 °C.
6. Volte a temperatura para uma condicao normal e confira o e-mail de normalizacao.

## 4. Limites iniciais do prototipo

- Temperatura: atencao acima de 27 °C; critico a partir de 32 °C.
- Umidade: atencao acima de 60% ou abaixo de 20%; critico a partir de 70%.
- Agua: potenciometro acima de 3000, apenas como valor de simulacao.

Esses valores sao referencias iniciais para demonstracao, nao uma configuracao aprovada para a sala de servidores do IFSP. A equipe de infraestrutura deve validar os limites conforme os equipamentos, sensores, ponto de orvalho e orientacoes dos fabricantes. O potenciometro nao mede agua de verdade.

## 5. Seguranca e limitacoes

- A chave do Brevo deve existir somente nas variaveis de ambiente do Render.
- Nunca envie `.env` ao GitHub.
- Se uma chave for exposta, revogue-a e gere outra.
- O endpoint usa `X-Device-Key`, validacao de campos e limite de requisicoes por IP.
- A chave do dispositivo dentro do firmware pode ser extraida. Para uso real, prefira autenticacao individual, rotacao de credenciais e controles adicionais.
- O ESP32 usa `setInsecure()` apenas para facilitar o teste no Wokwi. Para implantacao fisica, valide o certificado TLS do servidor.
- A API retorna sucesso quando o Brevo aceita a solicitacao. Isso nao garante que o e-mail chegou a caixa de entrada.
- O sketch atual envia notificacao quando o estado muda. Se a requisicao falhar, nao ha retentativa automatica; isso pode ser aprimorado posteriormente.

## Estrutura

- `server.js`: API intermediaria.
- `package.json`: dependencias e comandos Node.
- `.env.example`: modelo das variaveis locais.
- `.gitignore`: impede publicar `.env` e `node_modules`.
- `wokwi/ifsp_sentinel.ino`: codigo do ESP32.
