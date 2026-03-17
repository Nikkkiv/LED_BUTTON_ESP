#pragma once

typedef enum {
    UART_CMD_INVALID = 0,
    UART_CMD_GET_PWM,
    UART_CMD_SET_PWM,
} uart_cmd_type_t;

typedef struct {
    uart_cmd_type_t type;
    int value;
} uart_cmd_t;

uart_cmd_t uart_parser_parse_line(const char *line);