#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "inc/ssd1306.h"

const uint I2C_SDA = 14;
const uint I2C_SCL = 15;

// Registrador 74HC166
#define DATA_PIN 16
#define CLOCK_PIN 17
#define LOAD_PIN 28

#define BUTTON_PIN 6

#define NUM_BITS 8

int main() {
    stdio_init_all();

    // Inicializa I2C OLED
    i2c_init(i2c1, ssd1306_i2c_clock * 1000);
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);

    ssd1306_init();
    struct render_area frame_area = {
        start_column : 0,
        end_column : ssd1306_width - 1,
        start_page : 0,
        end_page : ssd1306_n_pages - 1
    };
    calculate_render_area_buffer_length(&frame_area);
    uint8_t ssd[ssd1306_buffer_length];
    memset(ssd, 0, ssd1306_buffer_length);
    render_on_display(ssd, &frame_area);

    // GPIOs do registrador
    gpio_init(DATA_PIN);  gpio_set_dir(DATA_PIN, GPIO_IN);
    gpio_init(CLOCK_PIN); gpio_set_dir(CLOCK_PIN, GPIO_OUT);
    gpio_init(LOAD_PIN);  gpio_set_dir(LOAD_PIN, GPIO_OUT);

    gpio_put(CLOCK_PIN, 0);
    gpio_put(LOAD_PIN, 1);

    // Botão
    gpio_init(BUTTON_PIN);
    gpio_set_dir(BUTTON_PIN, GPIO_IN);
    gpio_pull_up(BUTTON_PIN);

    bool botao_ativo = false;

    while (true) {
        if (gpio_get(BUTTON_PIN) == 0 && !botao_ativo) {
            botao_ativo = true;

            // Captura síncrona no 74HC166: LOAD deve estar baixo durante pulso de clock
            gpio_put(LOAD_PIN, 0);
            sleep_us(1);
            gpio_put(CLOCK_PIN, 1); // pulso de clock com LOAD baixo
            sleep_us(1);
            gpio_put(CLOCK_PIN, 0);
            sleep_us(1);
            gpio_put(LOAD_PIN, 1); // volta LOAD para alto

            // Leitura dos bits (chave 8 = LSB)
            uint8_t valor = 0;
            for (int i = 0; i < NUM_BITS; i++) {
                int bit = gpio_get(DATA_PIN);
                valor |= (bit << i); // LSB primeiro
                gpio_put(CLOCK_PIN, 1);
                sleep_us(1);
                gpio_put(CLOCK_PIN, 0);
                sleep_us(1);
            }

            // Exibição no display
            memset(ssd, 0, ssd1306_buffer_length);
            char nRegistrado[100];
            sprintf(nRegistrado, "-------%u", valor);
            ssd1306_draw_string(ssd, 5, 32, nRegistrado);
            render_on_display(ssd, &frame_area);
        }

        if (gpio_get(BUTTON_PIN) == 1 && botao_ativo) {
            botao_ativo = false;
        }

        sleep_ms(50);
    }

    return 0;
}