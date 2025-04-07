#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/dma.h"
#include "hardware/rtc.h"
#include "hardware/adc.h"
#include "hardware/irq.h"
#include "pico/sleep.h"
#include "f_util.h"
#include "ff.h"

#include "hw_config.h"
#include "i2s_microphone.pio.h"
#include "set_rtc.h"

#define BATTERY_ADC3 3

// For pin configuration of the sd card reader module see hw_config.c
#define I2S_SD_PIN 22            // I2S serial data (SD)
#define I2S_SCK_PIN 26           // I2S serial clock / bit clock, (SCK) / (BCLK)
#define I2S_WS_PIN 27            // I2S word select/ left rigth clock, (WS) / (LRCLK)


#define DMA_CHANNEL_TRANSFER_SIZE DMA_SIZE_16 // The value has to be consistent with the BIT_DEPTH
#define BIT_DEPTH 16
#define SAMPLE_RATE 32000
#define BUFFER_SIZE 48000

#define RP_PICO_CLOCK_SPEED_MHZ 125

uint16_t buffer_A[BUFFER_SIZE];     // The data type has to be consistent with the BIT_DEPTH
int dma_channel_A;
volatile bool buffer_A_full = false;

uint16_t buffer_B[BUFFER_SIZE];     // The data type has to be consistent with the BIT_DEPTH
int dma_channel_B;
volatile bool buffer_B_full = false;

volatile bool make_new_file = true;    // Flags the close of the current file and the opening of a new one

void dma_irq_handler(){
    if (dma_channel_get_irq0_status(dma_channel_A)){
        dma_channel_acknowledge_irq0(dma_channel_A);
        buffer_A_full = true;
        // starting the channel B
        dma_channel_set_write_addr(dma_channel_B, buffer_B, true);
    }

    if (dma_channel_get_irq0_status(dma_channel_B)){
        dma_channel_acknowledge_irq0(dma_channel_B);
        buffer_B_full = true;
        // starting the channel A
        dma_channel_set_write_addr(dma_channel_A, buffer_A, true);
    }
}

void setup_dma_double_buffer(PIO pio, uint state_machine) {
    dma_channel_A = dma_claim_unused_channel(true);
    dma_channel_B = dma_claim_unused_channel(true);
    
    // Configuring the DMA Channel A to read from the rx fifo of the state machine 
    // and write to the buffer_A array
    dma_channel_config dma_channel_A_cfg = dma_channel_get_default_config(dma_channel_A);
    channel_config_set_transfer_data_size(&dma_channel_A_cfg, DMA_CHANNEL_TRANSFER_SIZE);
    channel_config_set_read_increment(&dma_channel_A_cfg, false);
    channel_config_set_write_increment(&dma_channel_A_cfg, true);
    channel_config_set_dreq(&dma_channel_A_cfg, pio_get_dreq(pio, state_machine, false));

    dma_channel_configure(
        dma_channel_A,
        &dma_channel_A_cfg,
        buffer_A,
        &pio->rxf[state_machine],
        BUFFER_SIZE,
        true
    );

    // Configuring the DMA Channel B to read from the rx fifo of the state machine 
    // and write to the buffer_B array
    dma_channel_config dma_channel_B_cfg = dma_channel_get_default_config(dma_channel_B);
    channel_config_set_transfer_data_size(&dma_channel_B_cfg, DMA_CHANNEL_TRANSFER_SIZE);
    channel_config_set_read_increment(&dma_channel_B_cfg, false);
    channel_config_set_write_increment(&dma_channel_B_cfg, true);
    channel_config_set_dreq(&dma_channel_B_cfg, pio_get_dreq(pio, state_machine, false));

    dma_channel_configure(
        dma_channel_B,
        &dma_channel_B_cfg,
        buffer_B,
        &pio->rxf[state_machine],
        BUFFER_SIZE,
        false
    );

    // Enable DMA interrupts
    dma_channel_set_irq0_enabled(dma_channel_A, true);
    dma_channel_set_irq0_enabled(dma_channel_B, true);
    irq_set_exclusive_handler(DMA_IRQ_0, dma_irq_handler);
    irq_set_enabled(DMA_IRQ_0, true);
}

static void alarm_callback(void){
    make_new_file = true;
    datetime_t alarm ={0};
    rtc_get_datetime(&alarm);
    alarm.min += 5;
    rtc_set_alarm(&alarm, &alarm_callback);
}

int main() {
    stdio_init_all();
    sleep_ms(1000 *300); //wait for 5 minutes
    
    set_rtc();
    adc_init();
    adc_gpio_init(PICO_VSYS_PIN);
    adc_select_input(BATTERY_ADC3);
    const float conversion_factor = 3.3f / (1 << 12) * 3;
    
    PIO pio;
    uint state_machine;
    uint offset; 
    
    // The i2s_microphone state machine program takes 128 clock cycles to complete.
    // 128 cylcles 44100 times each second
    float clkdiv = (RP_PICO_CLOCK_SPEED_MHZ  * 1000 * 1000) / (SAMPLE_RATE * 128);
    
    FATFS fs;
    FRESULT fr = f_mount(&fs, "", 1);
    if (FR_OK != fr) {
        panic("f_mount error: %s (%d)\n", FRESULT_str(fr), fr);
    }
    // Set an alarm
    datetime_t alarm ={0};
    rtc_get_datetime(&alarm);
    alarm.min += 5;
    rtc_set_alarm(&alarm, &alarm_callback);
    
    bool success = pio_claim_free_sm_and_add_program( &i2s_microphone_program, &pio, &state_machine, &offset);
    hard_assert(success);
    
    setup_dma_double_buffer(pio, state_machine);
    // Running the PIO program
    i2s_microphone_program_init(pio, state_machine, offset, I2S_SD_PIN, I2S_SCK_PIN, I2S_WS_PIN, BIT_DEPTH, clkdiv);
    
    uint btw = BUFFER_SIZE * (BIT_DEPTH / 8);  // number of bytes to write
    uint bw ;
    char filename[32] = "";
    FIL fil;
    
    while (true){
        if (make_new_file){
            if (strlen(filename) != 0) {
                fr = f_close(&fil);
                if (FR_OK != fr) {
                    printf("f_close error: %s (%d)\n", FRESULT_str(fr), fr);
                }
                // The file needs to be closed before dormant
                if (adc_read() * conversion_factor < 3.3){
                    sleep_run_from_xosc();
                    sleep_goto_dormant_until_edge_high(PICO_DEFAULT_LED_PIN);
                }
            }
            datetime_t t = {0};
            rtc_get_datetime(&t);
            sprintf(filename, "%d%02d%02dT%02d%02d%02d.bin", t.year, t.month, t.day, t.hour, t.min, t.sec);
            printf("%s \n", filename);
            fr = f_open(&fil, filename, FA_OPEN_APPEND | FA_WRITE);
            make_new_file = false;
            if (FR_OK != fr && FR_EXIST != fr) {
                make_new_file = true;
                printf("f_open (%s) error: %s (%d)\n", filename, FRESULT_str(fr), fr);
            }
        }

        if (buffer_A_full && !make_new_file) {
            fr = f_write(&fil, buffer_A, btw, &bw);
            if (FR_OK != fr) {
                printf("f_write(%s) error: %s (%d)\n", filename, FRESULT_str(fr), fr);
                make_new_file = true;
            }
            buffer_A_full = false;
        }
    
        if (buffer_B_full && !make_new_file) {
            fr = f_write(&fil, buffer_B, btw, &bw);
            if (FR_OK != fr) {
                make_new_file = true;
            }
            buffer_B_full = false;
        }
    }
}