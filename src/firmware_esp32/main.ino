#include <Arduino.h>
#include "driver/twai.h"

// ===============================
// Pinos
// ===============================

const int PINO_POTENCIOMETRO = 15;

const gpio_num_t CAN_TX = GPIO_NUM_21;
const gpio_num_t CAN_RX = GPIO_NUM_22;

// ===============================
// Configuração da telemetria
// ===============================

const uint32_t CAN_ID_RPM = 0x100;

const int RPM_MIN = 0;
const int RPM_MAX = 8000;

const unsigned long PERIODO_CAN = 100;

// ===============================
// Converte ADC para RPM
// ===============================

uint16_t calcularRPM(int valorADC)
{
    return map(valorADC, 0, 4095, RPM_MIN, RPM_MAX);
}

// ===============================
// Inicialização do TWAI
// ===============================

void iniciarCAN()
{
    twai_general_config_t configGeral =
        TWAI_GENERAL_CONFIG_DEFAULT(
            CAN_TX,
            CAN_RX,
            TWAI_MODE_NORMAL
        );

    twai_timing_config_t configTiming =
        TWAI_TIMING_CONFIG_500KBITS();

    twai_filter_config_t configFiltro =
        TWAI_FILTER_CONFIG_ACCEPT_ALL();

    esp_err_t resultado;

    resultado = twai_driver_install(
        &configGeral,
        &configTiming,
        &configFiltro
    );

    if (resultado != ESP_OK)
    {
        Serial.println("ERRO: falha ao instalar o driver TWAI.");
        while (true)
        {
            delay(1000);
        }
    }

    resultado = twai_start();

    if (resultado != ESP_OK)
    {
        Serial.println("ERRO: falha ao iniciar o TWAI.");
        while (true)
        {
            delay(1000);
        }
    }

    Serial.println("TWAI iniciado.");
    Serial.println("Bitrate: 500 kbit/s");
}

// ===============================
// Envia RPM pelo CAN
// ===============================

void enviarRPM(uint16_t rpm)
{
    twai_message_t mensagem = {};

    mensagem.identifier = CAN_ID_RPM;

    // CAN padrão de 11 bits
    mensagem.extd = 0;

    // Não é frame remoto
    mensagem.rtr = 0;

    // Dois bytes de dados
    mensagem.data_length_code = 2;

    // RPM armazenado em Big Endian
    mensagem.data[0] = (rpm >> 8) & 0xFF;
    mensagem.data[1] = rpm & 0xFF;

    esp_err_t resultado = twai_transmit(
        &mensagem,
        pdMS_TO_TICKS(100)
    );

    if (resultado == ESP_OK)
    {
        Serial.println("CAN transmitido com sucesso.");
    }
    else
    {
        Serial.print("ERRO na transmissao CAN: ");
        Serial.println(resultado);
    }
}

// ===============================
// SETUP
// ===============================

void setup()
{
    Serial.begin(115200);

    delay(1000);

    Serial.println();
    Serial.println("==============================");
    Serial.println("SIMULADOR DE VEICULO");
    Serial.println("==============================");

    // ADC da ESP32
    analogReadResolution(12);

    iniciarCAN();
}

// ===============================
// LOOP
// ===============================

void loop()
{
    // ---------------------------
    // 1. Leitura do potenciômetro
    // ---------------------------

    int valorADC = analogRead(PINO_POTENCIOMETRO);

    // ---------------------------
    // 2. Conversão para RPM
    // ---------------------------

    uint16_t rpm = calcularRPM(valorADC);

    // ---------------------------
    // 3. Montagem dos bytes
    // ---------------------------

    uint8_t rpmAlto = (rpm >> 8) & 0xFF;
    uint8_t rpmBaixo = rpm & 0xFF;

    // ---------------------------
    // 4. Serial Monitor
    // ---------------------------

    Serial.print("ADC: ");
    Serial.print(valorADC);

    Serial.print(" | RPM: ");
    Serial.print(rpm);

    Serial.print(" | CAN ID: 0x");
    Serial.print(CAN_ID_RPM, HEX);

    Serial.print(" | DATA: ");

    if (rpmAlto < 0x10)
        Serial.print("0");

    Serial.print(rpmAlto, HEX);

    Serial.print(" ");

    if (rpmBaixo < 0x10)
        Serial.print("0");

    Serial.println(rpmBaixo, HEX);

    // ---------------------------
    // 5. Transmissão CAN
    // ---------------------------

    enviarRPM(rpm);

    // ---------------------------
    // 6. Aguarda 100 ms
    // ---------------------------

    delay(PERIODO_CAN);
}