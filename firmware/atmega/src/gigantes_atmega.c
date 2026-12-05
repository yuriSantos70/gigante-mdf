/**
 * @file gigantes_atmega.c
 * @brief Firmware do robô Gigantes de MDF (ATmega328P, cristal de 16 MHz).
 *
 * Feito só com registradores, sem a API do Arduino.
 *
 * Uso dos periféricos:
 * - Timer0: base de tempo de 1 ms e laser (1 s ligado, 1 s desligado)
 * - Timer1: PWM em PB1 (OC1A) e PB2 (OC1B)
 * - Timer2: PWM em PB3 (OC2A) e PD3 (OC2B)
 * - ADC0:   receptor (LDR) em PC0
 * - INT0:   botão que restaura as vidas, em PD2
 * - USART0: só recepção, 38400 baud, 8N1, comandos do ESP-01
 *
 * Compilar:
 *   avr-gcc -mmcu=atmega328p -DF_CPU=16000000UL -std=c11 -Os -Wall -Wextra \
 *           gigantes_atmega.c -o gigantes_atmega.elf
 *   avr-objcopy -O ihex -R .eeprom gigantes_atmega.elf gigantes_atmega.hex
 */
#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>

#ifndef F_CPU
#define F_CPU 16000000UL  /**< Frequência do cristal, em Hz. */
#endif

/* ---------- Ajustes feitos nos testes com o robô ---------- */
#define VELOCIDADE        200U   /**< PWM para andar e virar (0 a 255). */
#define VELOCIDADE_GIRO   200U   /**< PWM do giro após um acerto (0 a 255). */
#define TEMPO_GIRO_MS     600UL  /**< CALIBRAR: tempo para girar 180 graus. */
#define QUEDA_LASER       150U   /**< CALIBRAR: queda no ADC que indica o laser. */

/* ---------- Tempos ---------- */
#define TEMPO_LASER_MS    1000U  /**< Tempo do laser em cada estado. */
#define TEMPO_PARADO_MS   5000UL /**< Do acerto até reativar motores e receptor. */
#define LIMITE_SERIAL_MS  500UL  /**< Sem quadro válido por este tempo: parar. */
#define INTERVALO_LDR_MS  5UL    /**< Intervalo entre leituras do LDR. */
#define AMOSTRAS_LASER    4U     /**< Leituras seguidas para confirmar o acerto. */
#define TEMPO_BOTAO_MS    20UL   /**< Tempo para confirmar o botão. */

/* ---------- Comunicação com o ESP-01 ---------- */
#define BAUD_RATE         38400UL /**< Velocidade da serial, igual à do ESP-01. */
#define UBRR_VALOR        ((F_CPU / (16UL * BAUD_RATE)) - 1UL) /**< Divisor da USART (modo normal, U2X0 = 0). */
#define INICIO_QUADRO     0xAAU  /**< Primeiro byte de cada quadro do ESP-01. */

/* ---------- Pinos (conferidos no KiCad) ---------- */
#define PINO_M3_RE        PB1    /**< OC1A -> L293D 4A (motor esquerdo, ré). */
#define PINO_M4_FRENTE    PB2    /**< OC1B -> L293D 1A (motor direito, frente). */
#define PINO_M4_RE        PB3    /**< OC2A -> L293D 2A (motor direito, ré). */
#define PINO_M3_FRENTE    PD3    /**< OC2B -> L293D 3A (motor esquerdo, frente). */
#define PINO_LDR          PC0    /**< Receptor: mais luz diminui a tensão. */
#define PINO_LED1         PC2    /**< LED da 1ª vida. */
#define PINO_LED2         PC3    /**< LED da 2ª vida. */
#define PINO_LED3         PC4    /**< LED da 3ª vida. */
#define PINO_LASER        PC5    /**< Base do BC337: nível alto liga o laser. */
#define PINO_RX           PD0    /**< RXD0: recebe os quadros do ESP-01. */
#define PINO_BOTAO        PD2    /**< INT0: nível baixo com o botão apertado. */

#define VIDAS_INICIAIS    3U     /**< Vidas no início e após o botão. */
#define MASCARA_LEDS      ((1 << PINO_LED1) | (1 << PINO_LED2) | (1 << PINO_LED3)) /**< Bits dos 3 LEDs no PORTC. */

/** @brief Estados do robô. */
typedef enum {
    ESTADO_NORMAL,    /**< Controle e receptor ativos. */
    ESTADO_GIRANDO,   /**< Foi atingido: gira, com controle e receptor desativados. */
    ESTADO_PARADO,    /**< Terminou o giro: motores e receptor desativados. */
    ESTADO_ELIMINADO  /**< Sem vidas: tudo parado até apertar o botão. */
} estado_t;

/* Variáveis usadas nas interrupções */
static volatile uint32_t g_ms = 0;            /**< Tempo desde que o ATmega ligou, em ms (Timer0). */
static volatile uint8_t g_laser_ativo = 0;     /**< 1 enquanto o laser pisca, 0 com o laser apagado. */
static volatile uint16_t g_ms_laser = 0;       /**< Tempo no estado atual do laser, em ms. */
static volatile uint8_t g_comando = 'X';       /**< Último comando válido do ESP-01 (W, A, S, D ou X). */
static volatile uint32_t g_ms_comando = 0;     /**< Momento do último quadro válido, em ms. */
static volatile uint8_t g_botao = 0;           /**< 1 quando a INT0 registrou o botão e falta confirmar. */
static volatile uint32_t g_ms_botao = 0;       /**< Momento em que a INT0 registrou o botão, em ms. */

/* Variáveis usadas só no programa principal */
static estado_t estado = ESTADO_NORMAL;  /**< Estado atual da máquina de estados. */
static uint8_t vidas = VIDAS_INICIAIS;   /**< Vidas restantes (0 a 3). */
static uint32_t ms_acerto = 0;           /**< Momento do último acerto, em ms. */
static uint32_t ms_ldr = 0;              /**< Momento da última leitura do LDR, em ms. */
static uint16_t ambiente_x64 = 0;        /**< Média da luz ambiente multiplicada por 64. */
static uint8_t amostras_laser = 0;       /**< Leituras seguidas com queda de luz. */

/**
 * @brief Lê o tempo desde que o ATmega ligou, em ms.
 *
 * As interrupções ficam desligadas na leitura porque a variável tem 4 bytes.
 *
 * @return Milissegundos desde o início.
 */
static uint32_t tempo_ms(void)
{
    uint8_t sreg = SREG;
    cli();
    uint32_t valor = g_ms;
    SREG = sreg;
    return valor;
}

/**
 * @brief Define a velocidade e o sentido dos motores por PWM.
 * @param esquerdo Motor M3, de -255 (ré) a 255 (frente).
 * @param direito  Motor M4, de -255 (ré) a 255 (frente).
 */
static void motores(int16_t esquerdo, int16_t direito)
{
    OCR2B = (esquerdo > 0) ? (uint8_t)esquerdo : 0;
    OCR1A = (esquerdo < 0) ? (uint8_t)(-esquerdo) : 0;
    OCR1B = (direito > 0) ? (uint8_t)direito : 0;
    OCR2A = (direito < 0) ? (uint8_t)(-direito) : 0;
}

/** @brief Acende um LED para cada vida restante. */
static void mostrar_vidas(void)
{
    uint8_t leds = 0;
    if (vidas >= 1) leds |= (1 << PINO_LED1);
    if (vidas >= 2) leds |= (1 << PINO_LED2);
    if (vidas >= 3) leds |= (1 << PINO_LED3);

    uint8_t sreg = SREG;
    cli();  /* A interrupção do Timer0 também altera o PORTC (laser) */
    PORTC = (uint8_t)((PORTC & ~MASCARA_LEDS) | leds);
    SREG = sreg;
}

/**
 * @brief Liga ou desliga o ciclo do laser. O laser sempre começa apagado.
 * @param ativo 1 para iniciar o ciclo, 0 para manter o laser apagado.
 */
static void laser(uint8_t ativo)
{
    uint8_t sreg = SREG;
    cli();
    g_laser_ativo = ativo;
    g_ms_laser = 0;
    PORTC &= (uint8_t)~(1 << PINO_LASER);
    SREG = sreg;
}

/**
 * @brief Faz uma leitura do LDR.
 * @return Valor do ADC, de 0 a 1023. Mais luz dá um valor menor.
 */
static uint16_t ldr_ler(void)
{
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC)) {
    }
    return ADC;
}

/** @brief Mede a luz ambiente: a soma de 64 leituras já é a média x 64. */
static void ldr_calibrar(void)
{
    uint16_t soma = 0;
    for (uint8_t i = 0; i < 64; i++) {
        soma += ldr_ler();
    }
    ambiente_x64 = soma;
    amostras_laser = 0;
}

/**
 * @brief Verifica se o laser atingiu o receptor.
 *
 * O laser derruba a leitura de repente. Mudanças lentas de luz são
 * acompanhadas pela média da luz ambiente.
 *
 * @return 1 se o acerto foi confirmado, 0 caso contrário.
 */
static uint8_t receptor_atingido(void)
{
    uint16_t leitura = ldr_ler();
    uint16_t ambiente = ambiente_x64 >> 6;

    if (leitura + QUEDA_LASER < ambiente) {
        amostras_laser++;
        if (amostras_laser >= AMOSTRAS_LASER) {
            amostras_laser = 0;
            return 1;
        }
    } else {
        amostras_laser = 0;
        ambiente_x64 = ambiente_x64 - ambiente + leitura;
    }
    return 0;
}

/** @brief Aplica o último comando do ESP-01 ou para, se a comunicação falhar. */
static void aplicar_comando(void)
{
    const int16_t v = VELOCIDADE;

    uint8_t sreg = SREG;
    cli();
    uint8_t comando = g_comando;
    uint32_t sem_comando = g_ms - g_ms_comando;
    SREG = sreg;

    if (sem_comando >= LIMITE_SERIAL_MS) {
        comando = 'X';
    }

    switch (comando) {
    case 'W': motores(v, v);   break;  /* Frente */
    case 'S': motores(-v, -v); break;  /* Ré */
    case 'A': motores(-v, v);  break;  /* Esquerda, no próprio eixo */
    case 'D': motores(v, -v);  break;  /* Direita, no próprio eixo */
    default:  motores(0, 0);   break;  /* Parar */
    }
}

/** @brief Descarta o último comando, para o robô não voltar andando sozinho. */
static void limpar_comando(void)
{
    g_comando = 'X';  /* Um byte: a escrita já é feita de uma vez */
}

/** @brief Restaura as 3 vidas e volta ao funcionamento normal. */
static void reiniciar_jogo(void)
{
    motores(0, 0);
    limpar_comando();
    vidas = VIDAS_INICIAIS;
    mostrar_vidas();
    ldr_calibrar();
    laser(1);
    estado = ESTADO_NORMAL;
}

/** @brief Tira uma vida e começa o giro de 180 graus. */
static void tratar_acerto(void)
{
    ms_acerto = tempo_ms();
    if (vidas > 0) {
        vidas--;
    }
    mostrar_vidas();
    if (vidas == 0) {
        laser(0);
    }
    motores((int16_t)VELOCIDADE_GIRO, -(int16_t)VELOCIDADE_GIRO);
    estado = ESTADO_GIRANDO;
}

/**
 * @brief Confirma o botão após TEMPO_BOTAO_MS, para ignorar ruído dos motores.
 * @return 1 se o botão foi mesmo apertado, 0 caso contrário.
 */
static uint8_t botao_confirmado(void)
{
    uint8_t sreg = SREG;
    cli();
    uint8_t pendente = g_botao && (g_ms - g_ms_botao >= TEMPO_BOTAO_MS);
    if (pendente) {
        g_botao = 0;
    }
    SREG = sreg;

    return pendente && !(PIND & (1 << PINO_BOTAO));
}

/** @brief Configura pinos, timers, ADC, botão e serial. */
static void configurar(void)
{
    /* Motores: saídas em nível baixo, depois PWM com duty zero */
    PORTB &= (uint8_t)~((1 << PINO_M3_RE) | (1 << PINO_M4_FRENTE) | (1 << PINO_M4_RE));
    PORTD &= (uint8_t)~(1 << PINO_M3_FRENTE);
    DDRB |= (1 << PINO_M3_RE) | (1 << PINO_M4_FRENTE) | (1 << PINO_M4_RE);
    DDRD |= (1 << PINO_M3_FRENTE);
    motores(0, 0);

    /* PWM Phase Correct de 8 bits, prescaler 64: cerca de 490 Hz.
       Neste modo, duty 0 mantém a saída em nível baixo, sem pulsos. */
    TCCR1A = (1 << COM1A1) | (1 << COM1B1) | (1 << WGM10);
    TCCR1B = (1 << CS11) | (1 << CS10);
    TCCR2A = (1 << COM2A1) | (1 << COM2B1) | (1 << WGM20);
    TCCR2B = (1 << CS22);

    /* LEDs e laser: saídas, começam apagados */
    PORTC &= (uint8_t)~(MASCARA_LEDS | (1 << PINO_LASER));
    DDRC |= MASCARA_LEDS | (1 << PINO_LASER);

    /* LDR: entrada sem pull-up interno (a placa já tem R4), referência em AVCC,
       ADC a 125 kHz (prescaler 128) */
    DDRC &= (uint8_t)~(1 << PINO_LDR);
    PORTC &= (uint8_t)~(1 << PINO_LDR);
    DIDR0 = (1 << ADC0D);
    ADMUX = (1 << REFS0);
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);

    /* Botão: pull-up interno e INT0 na borda de descida */
    DDRD &= (uint8_t)~(1 << PINO_BOTAO);
    PORTD |= (1 << PINO_BOTAO);
    EICRA = (1 << ISC01);
    EIFR = (1 << INTF0);
    EIMSK = (1 << INT0);

    /* Serial: só recepção. Com o TX desligado, o ATmega não envia 5 V ao ESP. */
    PORTD |= (1 << PINO_RX);
    UBRR0H = (uint8_t)(UBRR_VALOR >> 8);
    UBRR0L = (uint8_t)UBRR_VALOR;
    UCSR0A = 0;
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
    UCSR0B = (1 << RXEN0) | (1 << RXCIE0);

    /* Timer0 em CTC: 16 MHz / 64 / 250 = 1000 Hz, uma interrupção por ms */
    TCCR0A = (1 << WGM01);
    OCR0A = 249;
    TIMSK0 = (1 << OCIE0A);
    TCCR0B = (1 << CS01) | (1 << CS00);
}

/** @brief Timer0, a cada 1 ms: conta o tempo e alterna o laser a cada 1 s. */
ISR(TIMER0_COMPA_vect)
{
    g_ms++;
    if (g_laser_ativo) {
        g_ms_laser++;
        if (g_ms_laser >= TEMPO_LASER_MS) {
            g_ms_laser = 0;
            PORTC ^= (1 << PINO_LASER);
        }
    }
}

/** @brief INT0: registra o botão. A confirmação é feita no programa principal. */
ISR(INT0_vect)
{
    if (!g_botao) {
        g_botao = 1;
        g_ms_botao = g_ms;
    }
}

/** @brief USART: recebe 0xAA, comando e complemento; descarta o que for inválido. */
ISR(USART_RX_vect)
{
    static uint8_t etapa = 0;
    static uint8_t recebido = 0;

    uint8_t erro = UCSR0A & ((1 << FE0) | (1 << DOR0));  /* Ler antes do UDR0 */
    uint8_t dado = UDR0;

    if (erro) {
        etapa = 0;
        return;
    }

    switch (etapa) {
    case 0:
        if (dado == INICIO_QUADRO) {
            etapa = 1;
        }
        break;
    case 1:
        recebido = dado;
        etapa = 2;
        break;
    default:
        if ((dado ^ recebido) == 0xFF) {  /* Todos os bits invertidos */
            g_comando = recebido;
            g_ms_comando = g_ms;
        }
        etapa = 0;
        break;
    }
}

/**
 * @brief Inicia o robô e executa a máquina de estados.
 * @return Não retorna: o laço principal roda enquanto o robô estiver ligado.
 */
int main(void)
{
    configurar();
    reiniciar_jogo();
    sei();

    while (1) {
        if (botao_confirmado()) {
            reiniciar_jogo();
        }

        uint32_t agora = tempo_ms();

        switch (estado) {
        case ESTADO_NORMAL:
            aplicar_comando();
            if (agora - ms_ldr >= INTERVALO_LDR_MS) {
                ms_ldr = agora;
                if (receptor_atingido()) {
                    tratar_acerto();
                }
            }
            break;

        case ESTADO_GIRANDO:
            if (agora - ms_acerto >= TEMPO_GIRO_MS) {
                motores(0, 0);
                estado = (vidas == 0) ? ESTADO_ELIMINADO : ESTADO_PARADO;
            }
            break;

        case ESTADO_PARADO:
            if (agora - ms_acerto >= TEMPO_PARADO_MS) {
                limpar_comando();
                ldr_calibrar();
                estado = ESTADO_NORMAL;
            }
            break;

        case ESTADO_ELIMINADO:
        default:
            motores(0, 0);
            break;
        }
    }
}
