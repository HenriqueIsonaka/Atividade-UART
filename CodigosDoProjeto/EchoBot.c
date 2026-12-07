/*
 * Copyright (c) 2022 Libre Solar Technologies GmbH
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/drivers/gpio.h>

#include <string.h>

/* change this to any other UART peripheral if desired */
#define UART0_DEVICE_NODE DT_CHOSEN(zephyr_shell_uart)
#define UART1_DEVICE_NODE DT_NODELABEL(uart1)

#define MSG_SIZE 32

/* queue to store up to 10 messages (aligned to 4-byte boundary) */
K_MSGQ_DEFINE(uart_msgq0, MSG_SIZE, 10, 4);
K_MSGQ_DEFINE(uart_msgq1, MSG_SIZE, 10, 4);

static const struct device *const uart0_dev = DEVICE_DT_GET(UART0_DEVICE_NODE);
const struct device *const uart1_dev = DEVICE_DT_GET(UART1_DEVICE_NODE);


static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);


/* receive buffer used in UART ISR callback */
static char rx0_buf[MSG_SIZE];
static int rx0_buf_pos;

static char rx1_buf[MSG_SIZE];
static int rx1_buf_pos;


/*
 * Read characters from UART until line end is detected. Afterwards push the
 * data to the message queue.
 */
void serial_cb(const struct device *dev, void *user_data)
{
	uint8_t c;

	uart_irq_update(uart0_dev);

	if (uart_irq_rx_ready(uart0_dev) <= 0) {
		return;
	}

	/* read until FIFO empty */
	while (uart_fifo_read(uart0_dev, &c, 1) == 1) {
		if (c == '\n' || c == '\r') {
			if( rx0_buf_pos > 0) {
			/* terminate string */
				rx0_buf[rx0_buf_pos] = '\0';

			/* if queue is full, message is silently dropped */
				k_msgq_put(&uart_msgq0, &rx0_buf, K_NO_WAIT);

			/* reset the buffer (it was copied to the msgq) */
				rx0_buf_pos = 0;
			}
		} else if (rx0_buf_pos < (sizeof(rx0_buf) - 1)) {
			rx0_buf[rx0_buf_pos++] = c;
		}
		/* else: characters beyond buffer size are dropped */
	}
}


 static void uart1_isr_wrapper(const void *arg)
{
    const struct device *dev = (const struct device *)arg;
    
    if (uart_irq_rx_ready(dev)) {
        uint8_t c;
        /* Esvazia o FIFO */
        while(uart_fifo_read(dev, &c, 1) > 0) {
            if (c == '\n' || c == '\r') {
				if (rx1_buf_pos > 0) {
			/* terminate string */
					rx1_buf[rx1_buf_pos] = '\0';

			/* if queue is full, message is silently dropped */
					k_msgq_put(&uart_msgq1, &rx1_buf, K_NO_WAIT);

			/* reset the buffer (it was copied to the msgq) */
					rx1_buf_pos = 0;
				}
			gpio_pin_toggle_dt(&led);
			} else if (rx1_buf_pos < (sizeof(rx1_buf) - 1)) {
				rx1_buf[rx1_buf_pos++] = c;
			}
        }
    }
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

int main(void)
{
	char tx0_buf[MSG_SIZE];
    char tx1_buf[MSG_SIZE];

	if (!device_is_ready(uart0_dev)) {
		printk("UART device not found!");
		return 0;
	}
    if (!device_is_ready(uart1_dev)) {
		printk("UART device not found!");
		return 0;
	}

	/* configure interrupt and callback to receive data */
	int ret0 = uart_irq_callback_user_data_set(uart0_dev, serial_cb, NULL);

	if (ret0 < 0) {
		if (ret0 == -ENOTSUP) {
			printk("Interrupt-driven UART API support not enabled\n");
		} else if (ret0 == -ENOSYS) {
			printk("UART device does not support interrupt-driven API\n");
		} else {
			printk("Error setting UART callback: %d\n", ret0);
		}
		return 0;
	}
	uart_irq_rx_enable(uart0_dev);

 	if (!gpio_is_ready_dt(&led)) {
        return 0;
    }
    gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE);

	IRQ_CONNECT(UART1_IRQn, 0, uart1_isr_wrapper, uart1_dev, 0);
    irq_enable(UART1_IRQn);

	print_uart("Hello! I'm your echo bot.\r\n");
	print_uart("Tell me something and press enter:\r\n");

	UART1->C2 |= (UART_C2_RIE_MASK);
    while (1) { 
	/* indefinitely wait for input from the user */
        while(k_msgq_get(&uart_msgq0, &tx1_buf, K_NO_WAIT) == 0) {
            transmissao(tx1_buf);
			transmissao("\r\n");
        }
	    while (k_msgq_get(&uart_msgq1, &tx0_buf, K_NO_WAIT) == 0) {
			print_uart("Echo: ");
		    print_uart(tx0_buf);
		    print_uart("\r\n");
	    }
    }
	return 0;
}