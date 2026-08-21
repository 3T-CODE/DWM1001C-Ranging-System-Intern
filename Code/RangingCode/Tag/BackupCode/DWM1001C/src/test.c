#include "../lib/test.h"
#include <zephyr/sys/printk.h>

/* Định nghĩa chức năng của hàm */
void print_custom_message(void) {
    printk("Hello from my_custom_lib!\r\n");
}