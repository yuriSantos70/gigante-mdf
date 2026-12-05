/**
 * @file teste_hardware.c
 * @brief Teste da placa Gigantes de MDF (ATmega328P, cristal de 16 MHz).
 *
 * Feito só com registradores, sem a API do Arduino.
 *
 * O botão passa para o próximo teste. Ao entrar em um teste, os 3 LEDs
 * piscam o número dele:
 *
 * 1. LEDs: acendem um por vez (0,5 s cada) e depois todos juntos.
 * 2. LDR: quanto mais luz no sensor, mais LEDs acendem.
 * 3. Laser: 1 s apagado e 1 s aceso. O LED1 acompanha o laser.
 * 4. Motor esquerdo (M3): frente 2 s, para 1 s, ré 2 s, para 1 s.
 * 5. Motor direito (M4): mesma sequência, com o LED3 aceso.
 *
 * Nos testes 4 e 5: LED1 = frente, LED2 = ré.
 * Depois do teste 5, o botão volta ao teste 1.
 *
 * Se cada LED do teste 1 ficar aceso por cerca de 8 s, o ATmega está a 1 MHz:
 * faltam os fuses do cristal de 16 MHz. Nesse caso, segure o botão por 1 s.
 *
 * Compilar:
 *   avr-gcc -mmcu=atmega328p -DF_CPU=16000000UL -std=c11 -Os -Wall -Wextra \
 *           teste_hardware.c -o teste_hardware.elf
 *   avr-objcopy -O ihex -R .eeprom teste_hardware.elf teste_hardware.hex
 */
#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>

/* ---------- Ajustes ---------- */
#define VELOCIDADE        200    /**< PWM dos motores no teste (0 a 255). */
#define TEMPO_LED_MS      500U   /**< Tempo de cada passo no teste dos LEDs. */
#define TEMPO_LASER_MS    1000U  /**< Tempo do laser em cada estado. */
#define TEMPO_BOTAO_MS    20U    /**< Tempo para confirmar o botão. */
#define TEMPO_PISCA_MS    150U   /**< Tempo aceso e apagado ao piscar. */
#define QUEDA_LED1        50U    /**< Queda no ADC que acende o LED1. */
#define QUEDA_LED2        100U   /**< Queda no ADC que acende o LED2. */
#define QUEDA_LED3        150U   /**< Igual ao QUEDA_LASER do firmware final. */

/* ---------- Pinos (conferidos no KiCad) ---------- */
#define PINO_M3_RE        PB1    /**< OC1A -> L293D 4A. */
#define PINO_M4_FRENTE    PB2    /**< OC1B -> L293D 1A. */
#define PINO_M4_RE        PB3    /**< OC2A -> L293D 2A. */
#define PINO_M3_FRENTE    PD3    /**< OC2B -> L293D 3A. */
#define PINO_LDR          PC0    /**< Receptor: mais luz diminui a tensão. */
#define PINO_LASER        PC5    /**< Base do BC337: nível alto liga o laser. */
#define PINO_BOTAO        PD2    /**< INT0: nível baixo com o botão apertado. */

#define LED1              (1 << PC2)  /**< Bit do LED1 no PORTC. */
#define LED2              (1 << PC3)  /**< Bit do LED2 no PORTC. */
#define LED3              (1 << PC4)  /**< Bit do LED3 no PORTC. */
#define TODOS_LEDS        (LED1 | LED2 | LED3)  /**< Bits dos 3 LEDs. */

/** @brief Testes, na ordem em que o botão avança. */
typedef enum {
    TESTE_LEDS,            /**< Teste 1: LEDs. */
    TESTE_LDR,             /**< Teste 2: receptor (LDR). */
    TESTE_LASER,           /**< Teste 3: laser. */
    TESTE_MOTOR_ESQUERDO,  /**< Teste 4: motor esquerdo (M3). */
    TESTE_MOTOR_DIREITO,   /**< Teste 5: motor direito (M4). */
    TOTAL_TESTES           /**< Quantidade de testes (não é um teste). */
} teste_t;

static volatile uint32_t g_ms = 0;         /**< Tempo desde que o ATmega ligou, em ms (Timer0). */
static volatile uint8_t g_botao = 0;        /**< 1 quando a INT0 registrou o botão e falta confirmar. */
static volatile uint32_t g_ms_botao = 0;    /**< Momento em que a INT0 registrou o botão, em ms. */

static uint16_t luz_ambiente = 0;           /**< Leitura do LDR no início do teste 2. */

/**
 * @brief Lê o tempo desde que o ATmega ligou, em ms.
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
 * @brief Espera o tempo indicado.
 * @param ms Tempo de espera, em ms.
 */
static void esperar(uint16_t ms)
{
    uint32_t inicio = tempo_ms();
    while (tempo_ms() - inicio < ms) {
    }
}

/**
 * @brief Acende só os LEDs indicados e apaga os demais.
 * @param acesos Combinação de LED1, LED2 e LED3 (0 apaga todos).
 */
static void leds(uint8_t acesos)
{
    PORTC = (uint8_t)((PORTC & ~TODOS_LEDS) | acesos);
}

/**
 * @brief Liga ou desliga o laser.
 * @param ligado 1 para ligar, 0 para desligar.
 */
static void laser(uint8_t ligado)
{
    if (ligado) {
        PORTC |= (1 << PINO_LASER);
    } else {
        PORTC &= (uint8_t)~(1 << PINO_LASER);
    }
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

/**
 * @brief Lê o LDR 16 vezes e tira a média.
 * @return Média das leituras, de 0 a 1023. Mais luz dá um valor menor.
 */
static uint16_t ldr_ler(void)
{
    uint16_t soma = 0;
    for (uint8_t i = 0; i < 16; i++) {
        ADCSRA |= (1 << ADSC);
        while (ADCSRA & (1 << ADSC)) {
        }
        soma += ADC;
    }
    return soma / 16;
}

/**
 * @brief Confirma o botão após TEMPO_BOTAO_MS, para ignorar ruído.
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

/**
 * @brief Desliga tudo, pisca o número do teste e prepara o sensor.
 * @param teste Teste que vai começar.
 */
static void iniciar_teste(teste_t teste)
{
    motores(0, 0);
    laser(0);
    leds(0);
    esperar(300);

    for (uint8_t i = 0; i <= (uint8_t)teste; i++) {
        leds(TODOS_LEDS);
        esperar(TEMPO_PISCA_MS);
        leds(0);
        esperar(TEMPO_PISCA_MS);
    }
    esperar(700);

    if (teste == TESTE_LDR) {
        luz_ambiente = ldr_ler();
    }
    g_botao = 0;  /* Ignora o botão apertado enquanto os LEDs piscavam */
}

/**
 * @brief Teste 1: LED1, LED2, LED3 e depois todos.
 * @param t Tempo desde o início do teste, em ms.
 */
static void testar_leds(uint32_t t)
{
    switch ((t / TEMPO_LED_MS) % 4) {
    case 0:  leds(LED1);       break;
    case 1:  leds(LED2);       break;
    case 2:  leds(LED3);       break;
    default: leds(TODOS_LEDS); break;
    }
}

/** @brief Teste 2: mostra nos LEDs quanto a luz aumentou desde o início. */
static void testar_ldr(void)
{
    uint16_t leitura = ldr_ler();
    uint16_t queda = (luz_ambiente > leitura) ? (luz_ambiente - leitura) : 0;
    uint8_t acesos = 0;

    if (queda >= QUEDA_LED1) acesos |= LED1;
    if (queda >= QUEDA_LED2) acesos |= LED2;
    if (queda >= QUEDA_LED3) acesos |= LED3;
    leds(acesos);
}

/**
 * @brief Teste 3: laser 1 s apagado e 1 s aceso, junto com o LED1.
 * @param t Tempo desde o início do teste, em ms.
 */
static void testar_laser(uint32_t t)
{
    uint8_t ligado = (t / TEMPO_LASER_MS) % 2;
    laser(ligado);
    leds(ligado ? LED1 : 0);
}

/**
 * @brief Testes 4 e 5: frente 2 s, para 1 s, ré 2 s, para 1 s.
 * @param t       Tempo desde o início do teste, em ms.
 * @param direito 0 para o motor esquerdo (M3), 1 para o direito (M4).
 */
static void testar_motor(uint32_t t, uint8_t direito)
{
    uint8_t passo = (t / 1000) % 6;
    uint8_t acesos = direito ? LED3 : 0;
    int16_t velocidade = 0;

    if (passo < 2) {
        velocidade = VELOCIDADE;
        acesos |= LED1;
    } else if (passo == 3 || passo == 4) {
        velocidade = -VELOCIDADE;
        acesos |= LED2;
    }

    if (direito) {
        motores(0, velocidade);
    } else {
        motores(velocidade, 0);
    }
    leds(acesos);
}

/** @brief Configura pinos, PWM, ADC, botão e a base de tempo de 1 ms. */
static void configurar(void)
{
    /* Motores: saídas em nível baixo, depois PWM com duty zero */
    PORTB &= (uint8_t)~((1 << PINO_M3_RE) | (1 << PINO_M4_FRENTE) | (1 << PINO_M4_RE));
    PORTD &= (uint8_t)~(1 << PINO_M3_FRENTE);
    DDRB |= (1 << PINO_M3_RE) | (1 << PINO_M4_FRENTE) | (1 << PINO_M4_RE);
    DDRD |= (1 << PINO_M3_FRENTE);
    motores(0, 0);

    /* PWM Phase Correct de 8 bits, prescaler 64: cerca de 490 Hz */
    TCCR1A = (1 << COM1A1) | (1 << COM1B1) | (1 << WGM10);
    TCCR1B = (1 << CS11) | (1 << CS10);
    TCCR2A = (1 << COM2A1) | (1 << COM2B1) | (1 << WGM20);
    TCCR2B = (1 << CS22);

    /* LEDs e laser: saídas, começam apagados */
    PORTC &= (uint8_t)~(TODOS_LEDS | (1 << PINO_LASER));
    DDRC |= TODOS_LEDS | (1 << PINO_LASER);

    /* LDR: entrada sem pull-up, referência em AVCC, prescaler 128 */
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

    /* Timer0 em CTC: 16 MHz / 64 / 250 = 1000 Hz */
    TCCR0A = (1 << WGM01);
    OCR0A = 249;
    TIMSK0 = (1 << OCIE0A);
    TCCR0B = (1 << CS01) | (1 << CS00);
}

/** @brief Timer0: conta 1 ms. */
ISR(TIMER0_COMPA_vect)
{
    g_ms++;
}

/** @brief INT0: registra o botão para confirmação no programa principal. */
ISR(INT0_vect)
{
    if (!g_botao) {
        g_botao = 1;
        g_ms_botao = g_ms;
    }
}

/**
 * @brief Executa o teste atual e avança quando o botão é apertado.
 * @return Não retorna: o laço principal roda enquanto a placa estiver ligada.
 */
int main(void)
{
    teste_t teste = TESTE_LEDS;

    configurar();
    sei();
    iniciar_teste(teste);
    uint32_t inicio = tempo_ms();

    while (1) {
        if (botao_confirmado()) {
            teste = (teste_t)((teste + 1) % TOTAL_TESTES);
            iniciar_teste(teste);
            inicio = tempo_ms();
        }

        uint32_t t = tempo_ms() - inicio;

        switch (teste) {
        case TESTE_LEDS:           testar_leds(t);     break;
        case TESTE_LDR:            testar_ldr();       break;
        case TESTE_LASER:          testar_laser(t);    break;
        case TESTE_MOTOR_ESQUERDO: testar_motor(t, 0); break;
        case TESTE_MOTOR_DIREITO:  testar_motor(t, 1); break;
        default:                                       break;
        }
    }
}
