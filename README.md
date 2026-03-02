# UART Flow & Error Control — STM32F103C6

## Hardware

| Component | Pin / Config |
|---|---|
| STM32F103C6 | Main MCU |
| USART2 TX | PA2 |
| USART2 RX | PA3 |
| ADC1 IN0 | PA0 |
| LED (blinky) | PA5 — GPIO Output |
| Variable resistor (POT-HG, 1kΩ) | Simulates analog sensor |
| Op-amp (voltage follower) | Buffers potentiometer output to PA0 |
| Virtual Terminal | 9600 baud, 8N1 |


## Protocol

```
Terminal  ──── !RST# ────►  STM32       (request sensor data)
STM32     ◄── !ADC=xxxx# ──  STM32      (respond with ADC value)
Terminal  ──── !OK#  ────►  STM32       (acknowledge receipt)
```

- The STM32 waits up to **3 seconds** for `!OK#` after transmitting.
- On timeout, the same packet is **retransmitted** (value unchanged).
- ADC is 12-bit: `0` → 0 V, `4095` → 3.3 V.


## UART Configuration (STM32CubeIDE / STM32CubeMX)

- **Peripheral:** USART2, Asynchronous mode
- **Baud rate:** 9600 bits/s
- **Word length:** 8 bits
- **Parity:** None
- **Stop bits:** 1
- **Interrupt:** USART2 global interrupt enabled (NVIC)


## Firmware Architecture

Two finite state machines (FSMs) run in the main loop:

### 1. Command Parser FSM (`command_parser_fsm`)

Accumulates incoming bytes into a circular buffer (size 30) via the UART Rx interrupt. Parses complete frames delimited by `!` … `#` and sets `command_flag` and `command_data` for the communication FSM.

```c
// UART Rx interrupt — fires on every received byte
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == USART2) {
        buffer[index_buffer++] = temp;
        if (index_buffer == MAX_BUFFER_SIZE) index_buffer = 0;
        buffer_flag = 1;
        HAL_UART_Receive_IT(&huart2, &temp, 1);
    }
}
```

Recognised commands:

| Frame | Meaning |
|---|---|
| `!RST#` | Request ADC sensor reading |
| `!OK#` | Acknowledge last transmitted packet |

### 2. Communication FSM (`uart_communication_fsm`)

| State | Action |
|---|---|
| `IDLE` | Wait for `!RST#` command |
| `SEND` | Read ADC, format `!ADC=xxxx#`, transmit via USART2 |
| `WAIT_ACK` | Wait for `!OK#` — timeout 3 s → retransmit |
| `DONE` | Return to `IDLE` |

### Main Loop

```c
while (1) {
    if (buffer_flag == 1) {
        command_parser_fsm();
        buffer_flag = 0;
    }
    uart_communication_fsm();
}
```


## ADC Reading

```c
uint32_t ADC_value = HAL_ADC_GetValue(&hadc1);
// Format and transmit
HAL_UART_Transmit(&huart2, (void*)str,
    sprintf(str, "!ADC=%lu#\n", ADC_value), 1000);
```

ADC1 is configured in continuous conversion mode, independent channel, right-aligned, 10-sample oversampling.


## Simulation (Proteus 8)

1. Open the Proteus schematic.
2. Add a **Virtual Terminal** (Place → Virtual Instrument) and configure: `9600 baud, 8 data bits, No parity, 1 stop bit`.
3. Add a **POT-HG** potentiometer (1 kΩ default) wired through an **OPAMP** voltage follower to PA0.
4. Load the compiled `.hex` into the STM32F103C6 component.
5. Run simulation, open the terminal window, and type `!RST#` to request a reading.
