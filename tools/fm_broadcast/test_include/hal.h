#ifndef DM32_HAL_H
#define DM32_HAL_H

#include <stdbool.h>
#include <stdint.h>

void gpio_output(uint32_t pin, bool level);
uint32_t irq_save(void);
void irq_restore(uint32_t psr);

#endif
