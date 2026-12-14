#ifndef AUDIO_DRIVER_H
#define AUDIO_DRIVER_H

#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"

void audio_driver_init(void);
void vTaskAudioDriver(void *pvParameters);

#endif /* AUDIO_DRIVER_H */
