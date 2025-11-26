#include <tusb.h>
#include "tusb_config.h"
#include <hardware/gpio.h>
#include <hardware/adc.h>
#include <hardware/dma.h>
#include <hardware/irq.h>

#define ADC_BUFFER_SIZE 2048

int dma0;
int dma1;
dma_channel_config conf0;
dma_channel_config conf1;
uint8_t dma0buf[ADC_BUFFER_SIZE];
uint8_t dma1buf[ADC_BUFFER_SIZE];

volatile int counter = 0;
volatile bool state = false;

void dma0handler() {
    // Reset channel
    dma_channel_acknowledge_irq0(dma0);
    dma_channel_set_write_addr(dma0, dma0buf, false);

    // Copy data to the USB fifo if there is space
    if (tud_vendor_write_available() >= ADC_BUFFER_SIZE) {
        tud_vendor_write(dma0buf, ADC_BUFFER_SIZE);
    }
}

void dma1handler() {
    // Reset channel
    dma_channel_acknowledge_irq0(dma1);
    dma_channel_set_write_addr(dma1, dma1buf, false);

    // Copy data to the USB fifo if there is space
    if (tud_vendor_write_available() >= ADC_BUFFER_SIZE) {
        tud_vendor_write(dma1buf, ADC_BUFFER_SIZE);
    }
}

int main() {
    // Initialize the status LED
    gpio_init(25);
    gpio_set_dir(25, true);
    gpio_put(25, 0);

    // Configure the ADC
    adc_init();
    adc_gpio_init(26);
    adc_select_input(0);
    adc_set_clkdiv(0);
    adc_fifo_setup(true, true, 1, false, true);
    adc_irq_set_enabled(false);

    // Configure DMA
    dma0 = dma_claim_unused_channel(true);
    dma1 = dma_claim_unused_channel(true);
    conf0 = dma_channel_get_default_config(dma0);
    conf1 = dma_channel_get_default_config(dma1);
    channel_config_set_transfer_data_size(&conf0, DMA_SIZE_8);
    channel_config_set_transfer_data_size(&conf1, DMA_SIZE_8);
    channel_config_set_read_increment(&conf0, false);
    channel_config_set_read_increment(&conf1, false);
    channel_config_set_write_increment(&conf0, true);
    channel_config_set_write_increment(&conf1, true);
    channel_config_set_chain_to(&conf0, dma1);
    channel_config_set_chain_to(&conf1, dma0);
    channel_config_set_dreq(&conf0, DREQ_ADC);
    channel_config_set_dreq(&conf1, DREQ_ADC);
    channel_config_set_irq_quiet(&conf0, false);
    channel_config_set_irq_quiet(&conf1, false);
    dma_channel_configure(dma0, &conf0, dma0buf, &adc_hw->fifo, ADC_BUFFER_SIZE, false);
    dma_channel_configure(dma1, &conf1, dma1buf, &adc_hw->fifo, ADC_BUFFER_SIZE, false);
    dma_channel_set_irq0_enabled(dma0, true);
    dma_channel_set_irq0_enabled(dma1, false);
    dma_channel_set_irq1_enabled(dma0, false);
    dma_channel_set_irq1_enabled(dma1, true);

    // Configure IRQ handlers
    irq_set_exclusive_handler(DMA_IRQ_0, dma0handler);
    irq_set_exclusive_handler(DMA_IRQ_1, dma1handler);
    irq_set_enabled(DMA_IRQ_0, true);
    irq_set_enabled(DMA_IRQ_1, true);

    // Start DMA
    dma_channel_start(dma0);

    // Initialize TinyUSB
    tusb_init();

    // Run USB task
    while (true) {
        tud_task();
    }
    return 0;
}

enum Commands {
    CMD_ADC_START,
    CMD_ADC_STOP
};

extern "C"
bool tud_vendor_control_xfer_cb(uint8_t rhport, uint8_t stage, const tusb_control_request_t *request) {
    // Give up if not at data stage
    if (stage != CONTROL_STAGE_SETUP) { return true; };

    if (request->bmRequestType_bit.type == TUSB_REQ_TYPE_VENDOR && request->bmRequestType_bit.recipient == TUSB_REQ_RCPT_DEVICE) {
        switch (request->bRequest) {
        case CMD_ADC_START:
            // Start the ADC
            adc_run(true);

            // Turn on the LED
            gpio_put(25, 1);

            // Success
            tud_control_status(rhport, request);
            return true;

        case CMD_ADC_STOP:
            // Stop the ADC and clear its FIFO
            adc_run(false);
            adc_fifo_drain();

            // Turn off the LED
            gpio_put(25, 0);

            // Success
            tud_control_status(rhport, request);
            return true;
        }
    }

    // If not handled, stall
    return false;
}

#include <class/vendor/vendor_device.h>