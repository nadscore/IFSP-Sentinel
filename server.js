"use strict";

const express = require("express");
const helmet = require("helmet");
const rateLimit = require("express-rate-limit");
const crypto = require("crypto");

const app = express();

app.use(helmet());
app.use(express.json({ limit: "10kb" }));

const PORT = Number(process.env.PORT || 3000);
const BREVO_API_KEY = process.env.BREVO_API_KEY;
const SENDER_EMAIL = process.env.SENDER_EMAIL;
const RECIPIENT_EMAIL = process.env.RECIPIENT_EMAIL;
const DEVICE_API_KEY = process.env.DEVICE_API_KEY;

const required = {
  BREVO_API_KEY,
  SENDER_EMAIL,
  RECIPIENT_EMAIL,
  DEVICE_API_KEY
};

const missing = Object.entries(required)
  .filter(([, value]) => !value)
  .map(([key]) => key);

if (missing.length) {
  console.error("Variaveis de ambiente ausentes:", missing.join(", "));
  process.exit(1);
}

const limiter = rateLimit({
  windowMs: 60 * 1000,
  limit: 10,
  standardHeaders: "draft-7",
  legacyHeaders: false,
  message: { error: "Muitas requisicoes. Aguarde um minuto." }
});

app.get("/", (_req, res) => {
  res.json({
    service: "IFSP Sentinel Email API",
    status: "online"
  });
});

app.get("/health", (_req, res) => {
  res.status(200).json({ status: "ok" });
});

function chaveValida(recebida) {
  if (typeof recebida !== "string") return false;

  const a = Buffer.from(recebida);
  const b = Buffer.from(DEVICE_API_KEY);

  if (a.length !== b.length) return false;
  return crypto.timingSafeEqual(a, b);
}

function montarEmail({ status, temperatura, umidade, agua }) {
  const valores = [
    `Temperatura: ${temperatura.toFixed(1)} °C`,
    `Umidade relativa: ${umidade.toFixed(1)}%`,
    `Leitura simulada de agua: ${agua}`
  ].join("\n");

  if (status === "CRITICO") {
    return {
      subject: "ALERTA CRITICO - IFSP Sentinel",
      text: `Situacao critica identificada na sala de servidores.\n\n${valores}\n\nVerificar a infraestrutura imediatamente.`
    };
  }

  if (status === "ATENCAO") {
    return {
      subject: "ATENCAO - IFSP Sentinel",
      text: `Alteracao ambiental identificada na sala de servidores.\n\n${valores}\n\nVerificar as condicoes do ambiente.`
    };
  }

  if (status === "ERRO") {
    return {
      subject: "FALHA DE SENSOR - IFSP Sentinel",
      text: "O ESP32 identificou falha na leitura do sensor DHT22. Verificar o sensor e suas conexoes."
    };
  }

  return {
    subject: "NORMALIZACAO - IFSP Sentinel",
    text: `O ambiente voltou a condicao normal.\n\n${valores}`
  };
}

app.post("/alerta", limiter, async (req, res) => {
  if (!chaveValida(req.get("x-device-key"))) {
    return res.status(401).json({ error: "Dispositivo nao autorizado." });
  }

  const { status, temperatura, umidade, agua } = req.body || {};
  const statusPermitidos = ["ATENCAO", "CRITICO", "NORMAL", "ERRO"];

  if (!statusPermitidos.includes(status)) {
    return res.status(400).json({ error: "Status invalido." });
  }

  if (status !== "ERRO") {
    const numerosValidos =
      Number.isFinite(temperatura) &&
      Number.isFinite(umidade) &&
      Number.isFinite(agua);

    if (!numerosValidos) {
      return res.status(400).json({
        error: "Temperatura, umidade e agua devem ser numeros."
      });
    }

    if (temperatura < -20 || temperatura > 80 ||
        umidade < 0 || umidade > 100 ||
        agua < 0 || agua > 4095) {
      return res.status(400).json({ error: "Leituras fora dos limites aceitos." });
    }
  }

  const email = status === "ERRO"
    ? montarEmail({ status })
    : montarEmail({ status, temperatura, umidade, agua });

  try {
    const brevoResponse = await fetch("https://api.brevo.com/v3/smtp/email", {
      method: "POST",
      headers: {
        "accept": "application/json",
        "api-key": BREVO_API_KEY,
        "content-type": "application/json"
      },
      body: JSON.stringify({
        sender: {
          name: "IFSP Sentinel",
          email: SENDER_EMAIL
        },
        to: [{ email: RECIPIENT_EMAIL }],
        subject: email.subject,
        textContent: email.text
      })
    });

    const responseText = await brevoResponse.text();

    if (!brevoResponse.ok) {
      console.error("Erro retornado pelo Brevo:", brevoResponse.status, responseText);
      return res.status(502).json({
        error: "O servico de e-mail recusou o envio.",
        brevoStatus: brevoResponse.status
      });
    }

    console.log(`E-mail aceito pelo Brevo. Status: ${status}`);
    return res.status(200).json({
      message: "Solicitacao de e-mail aceita pelo Brevo.",
      status
    });
  } catch (error) {
    console.error("Falha ao chamar Brevo:", error.message);
    return res.status(500).json({ error: "Falha interna ao enviar e-mail." });
  }
});

app.listen(PORT, () => {
  console.log(`IFSP Sentinel API ouvindo na porta ${PORT}`);
});
