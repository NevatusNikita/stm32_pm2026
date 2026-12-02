#include <stdint.h>
#include <stdlib.h>
#include <limits.h>
#include "uart.h"

#define INPUT_SIZE 64

static void UART_WriteString(const char *str)
{
    while (*str)
        UART_Write((uint8_t)*str++);
}

static void UART_WriteInt(int32_t value)
{
    char buffer[12];
    int i = 0;

    if (value < 0) {
        UART_Write('-');
        uint32_t magnitude = (uint32_t)(-(value + 1)) + 1U;
        do { buffer[i++] = '0' + magnitude % 10; magnitude /= 10; } while (magnitude);
    } else {
        uint32_t magnitude = (uint32_t)value;
        do { buffer[i++] = '0' + magnitude % 10; magnitude /= 10; } while (magnitude);
    }

    while (i > 0) UART_Write((uint8_t)buffer[--i]);
}

static void UART_WriteResult(int64_t numerator, int64_t denominator)
{
    if (denominator < 0) { numerator = -numerator; denominator = -denominator; }
    if (numerator < 0)   { UART_Write('-'); numerator = -numerator; }

    int64_t integer_part = numerator / denominator;
    int64_t remainder    = numerator % denominator;

    UART_WriteInt((int32_t)integer_part);
    if (remainder == 0) return;

    UART_Write('.');
    int64_t decimal_part = (remainder * 100) / denominator;
    if (decimal_part < 10) UART_Write('0');
    UART_WriteInt((int32_t)decimal_part);
}


static int is_digit(char c) { return c >= '0' && c <= '9'; }

static int parse_number(const char **str, int32_t *value)
{
    int sign = 1;
    int64_t result = 0;

    if (**str == '-')      { sign = -1; (*str)++; }
    else if (**str == '+') { (*str)++; }

    if (!is_digit(**str)) return 0;

    while (is_digit(**str)) {
        result = result * 10 + (**str - '0');
        if (result > INT32_MAX + 1LL) return 0;
        (*str)++;
    }

    result *= sign;
    if (result < INT32_MIN || result > INT32_MAX) return 0;

    *value = (int32_t)result;
    return 1;
}

static int calculate(const char *str)
{
    int32_t a, b;
    char op;

    const char *p = str;

    if (!parse_number(&p, &a)) {
        UART_WriteString("Error: invalid expression\r\n");
        return 0;
    }

    op = *p++;
    if (op != '+' && op != '-' && op != '*' && op != '/') {
        UART_WriteString("Error: invalid expression\r\n");
        return 0;
    }

    if (!parse_number(&p, &b)) {
        UART_WriteString("Error: invalid expression\r\n");
        return 0;
    }

    if (*p != '\0') {
        UART_WriteString("Error: invalid expression\r\n");
        return 0;
    }

    int64_t result;
    switch (op) {
        case '+': result = (int64_t)a + b; break;
        case '-': result = (int64_t)a - b; break;
        case '*': result = (int64_t)a * b; break;
        case '/':
            if (b == 0) {
                UART_WriteString("Error: division by zero\r\n");
                return 0;
            }
            UART_WriteResult(a, b);
            UART_WriteString("\r\n");
            return 1;
        default:
            UART_WriteString("Error: invalid expression\r\n");
            return 0;
    }

    if (result < INT32_MIN || result > INT32_MAX) {
        UART_WriteString("Error: overflow\r\n");
        return 0;
    }

    UART_WriteInt((int32_t)result);
    UART_WriteString("\r\n");
    return 1;
}

int main(void)
{
    UART_Init();

    UART_WriteString("\r\n");
    UART_WriteString("            UART Calculator (STM32)\r\n");
    UART_WriteString("Введите выражение и закончите его '='.\r\n");
    UART_WriteString("Примеры:  12+5=   10/4=   7*3=   9-2=\r\n");

    char input[INPUT_SIZE];
    uint32_t length = 0;

    while (1)
    {
        UART_WriteString("> ");

        length = 0;
        input[0] = '\0';

        while (1)
        {
            char c = (char)UART_Read();

            if (c == '\r' || c == '\n')
                continue;

            if (c == '=') {
                UART_WriteString("\r\n");

                if (length == 0) {
                    UART_WriteString("Enter an expression and finish it with '='.\r\n");
                    UART_WriteString("Example:  12+5=   10/4=   7*3=   9-2=\r\n");
                } else {
                    calculate(input);
                }
                break;
            }

            if (c == '\b' || c == 127) {
                if (length > 0) {
                    length--;
                    input[length] = '\0';
                    UART_WriteString("\b \b");
                }
                continue;
            }

            if (length < INPUT_SIZE - 1) {
                input[length++] = c;
                input[length]   = '\0';
                UART_Write((uint8_t)c);
            }
        }
    }
}