/*
 * uartcommu.c
 *
 *  Created on: Nov 9, 2025
 *      Author: Thanh
 */

#include "uartcommu.h"

void uart_communiation_fsm(ADC_HandleTypeDef hadc1, UART_HandleTypeDef huart2) {
	switch(status_uart) {

	case WAIT_RST:
		// If command has completed and command = "RST" -> status = SEND_ADC, flag = 0 and setTimer
		if (command_flag == 1) {
			command_flag = 0;
			if (command[0] == 'R' && command[1] == 'S' && command[2] == 'T' && command[3] == '\0') {
				HAL_UART_Transmit(&huart2, (void*)str, sprintf(str, "\r\n"), 1000);

				// Get ADC value and send immediately
				HAL_ADC_Start(&hadc1);
				ADC_value = HAL_ADC_GetValue(&hadc1);
				HAL_ADC_Stop(&hadc1);
				HAL_UART_Transmit(&huart2, (void*)str, sprintf(str, "!ADC=%lu#\r\n", ADC_value), 1000);

				status_uart = SEND_ADC;
				setTimer(1, 3000);  // Set 3s timer for next transmission
			}
		}
		break;

	case SEND_ADC:
		// Continuously read and send ADC value every 3s
		if(timer_flag[1] == 1) {
			timer_flag[1] = 0;  // Clear the flag

			// Get fresh ADC value
			HAL_ADC_Start(&hadc1);
			ADC_value = HAL_ADC_GetValue(&hadc1);
			HAL_ADC_Stop(&hadc1);

			// Send ADC value
			HAL_UART_Transmit(&huart2, (void*)str, sprintf(str, "!ADC=%lu#\r\n", ADC_value), 1000);
			setTimer(1, 3000);  // Reset timer for next transmission
		}

		// Check if OK command received to stop sending
		if (command_flag == 1) {
			command_flag = 0;
			if (command[0] == 'O' && command[1] == 'K' && command[2] == '\0') {
				HAL_UART_Transmit(&huart2, (void*)str, sprintf(str, "\r\n"), 1000);
				status_uart = WAIT_RST;
				clearTimer(1);
			}
		}
		break;

	case WAIT_OK:
		// This state is no longer used
		break;

	default:
		break;
	}
}
