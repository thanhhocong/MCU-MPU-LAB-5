/*
 * uartcommu.h
 *
 *  Created on: Nov 9, 2025
 *      Author: Thanh
 */

#ifndef INC_UARTCOMMU_H_
#define INC_UARTCOMMU_H_

#include "main.h"
#include "softwaretimer.h"
#include "stdio.h"
#include "stdlib.h"
#include "global.h"
#include "command.h"

void uart_communiation_fsm(ADC_HandleTypeDef hadc1, UART_HandleTypeDef huart2);

#endif /* INC_UARTCOMMU_H_ */
