#ifndef AUTONOMOUS_DECISION_H
#define AUTONOMOUS_DECISION_H

#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"

void autonomous_decision_init(void);
void vTaskAutonomousDecision(void *pvParameters);

#endif /* AUTONOMOUS_DECISION_H */
