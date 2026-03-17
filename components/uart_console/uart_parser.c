#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "uart_parser.h"

static void trim_inplace(char *s)
{
    size_t len = strlen(s);
    size_t start = 0;

    while (s[start] != '\0' && isspace((unsigned char)s[start])) {
        start++;
    }

    while (len > start && isspace((unsigned char)s[len - 1])) {
        len--;
    }

    if (start > 0) {
        memmove(s, s + start, len - start);
    }

    s[len - start] = '\0';
}

uart_cmd_t uart_parser_parse_line(const char *line)
{
    uart_cmd_t cmd = {
        .type = UART_CMD_INVALID,
        .value = 0,
    };

    if (line == NULL) {
        return cmd;
    }

    char buf[256];
    snprintf(buf, sizeof(buf), "%s", line);
    trim_inplace(buf);

    if (strcmp(buf, "GET PWM") == 0) {
        cmd.type = UART_CMD_GET_PWM;
        return cmd;
    }

    int value = 0;
    int consumed = 0;

    if (sscanf(buf, "SET PWM %d %n", &value, &consumed) == 1) {
        if (buf[consumed] == '\0' && value >= 0 && value <= 100) {
            cmd.type = UART_CMD_SET_PWM;
            cmd.value = value;
            return cmd;
        }
    }

    return cmd;
}