// código placa que envia quando aperta o botão


#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/drivers/gpio.h>


#include <string.h>


/* change this to any other UART peripheral if desired */
#define UART0_DEVICE_NODE DT_CHOSEN(zephyr_shell_uart)
#define UART1_DEVICE_NODE DT_NODELABEL(uart1)


#define MSG_SIZE 32


#define BUTTON_NODE DT_NODELABEL(user_button_0)
static const struct gpio_dt_spec button = GPIO_DT_SPEC_GET(BUTTON_NODE, gpios);
static struct gpio_callback button_cb_data;


/* queue to store up to 10 messages (aligned to 4-byte boundary) */
K_MSGQ_DEFINE(uart_msgq0, MSG_SIZE, 10, 4);
K_MSGQ_DEFINE(uart_msgq1, MSG_SIZE, 10, 4);

static const struct device *const uart0_dev = DEVICE_DT_GET(UART0_DEVICE_NODE);
const struct device *const uart1_dev = DEVICE_DT_GET(UART1_DEVICE_NODE);

static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);

int volatile botao = 0;


/* receive buffer used in UART ISR callback */
static char rx0_buf[MSG_SIZE];
static int rx0_buf_pos;


static char rx1_buf[MSG_SIZE];
static int rx1_buf_pos;


void button_isr(const struct device *dev, struct gpio_callback *cb, uint32_t pins) {
    botao = 1;
}


void print_uart(char *buf)
{
    int msg_len = strlen(buf);


    for (int i = 0; i < msg_len; i++) {
        uart_poll_out(uart0_dev, buf[i]);
    }
}


void transmissao(char *buf) {
    int tamanho_mensagem = strlen(buf);
    for (int i = 0; i<tamanho_mensagem; i++) {
        uart_poll_out(uart1_dev, buf[i]);
    }
}


void temporecepcao (void *p1, void *p2, void *p3) {
    uint8_t c;
    char tx0_buf[MSG_SIZE];
    while(1) {
        if (botao == 0) {
            if (uart_poll_in(uart1_dev, &c) == 0) {
                if (c == '\n' || c == '\r') {
                    if (rx1_buf_pos > 0) {
            /* terminate string */
                        rx1_buf[rx1_buf_pos] = '\0';
            /* if queue is full, message is silently dropped */
                        k_msgq_put(&uart_msgq1, &rx1_buf, K_NO_WAIT);
            /* reset the buffer (it was copied to the msgq) */
                        rx1_buf_pos = 0;
                        while (k_msgq_get(&uart_msgq1, &tx0_buf, K_NO_WAIT) == 0) {
                            print_uart("Micro2 enviou: ");
                            print_uart(tx0_buf);
                            print_uart("\r\n");
                        }  
                    }
                } else if (rx1_buf_pos < (sizeof(rx1_buf) - 1)) {
                    rx1_buf[rx1_buf_pos++] = c;
                }
            }
        }
    }
}


void tempotransmissao (void *p1, void *p2, void *p3) {
    while (1) {
        if (botao == 1) {
            transmissao("Botao apertado!\r");
			k_msleep(500);
            botao = 0;
        }
    }
}






K_THREAD_DEFINE(RX_sim, 512, temporecepcao, NULL, NULL, NULL, 5, 0, 0);
K_THREAD_DEFINE(TX_sim, 512, tempotransmissao, NULL, NULL, NULL, 5, 0, 0);


int main(void)
{


    if (!device_is_ready(uart0_dev)) {
        printk("UART device not found!");
        return 0;
    }
    if (!device_is_ready(uart1_dev)) {
        printk("UART device not found!");
        return 0;
    }


    /* configure interrupt and callback to receive data */


    int retbutao = gpio_pin_configure_dt(&button, GPIO_INPUT | GPIO_PULL_UP);
    if (retbutao < 0) {
        printk("Error %d: failed to configure LED pin\n", retbutao);
        return;
    }
    if (!gpio_is_ready_dt(&led)) {
        return 0;
    }
    gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE);


    gpio_pin_interrupt_configure_dt(&button, GPIO_INT_EDGE_FALLING);
    gpio_init_callback(&button_cb_data, button_isr, BIT(button.pin));
    gpio_add_callback(button.port, &button_cb_data);
	print_uart("começo micro1");

    while (1) {
        k_sleep(K_FOREVER);
    }
    return 0;
}