/*
 * app_log.c
 * Written to follow MISRA C:2023 (not verified with a tool).
 * No stdio functions are used: text and numbers are built by hand.
 */

#include "app_log.h"
#include "app_types.h"
#include <stddef.h>

#define LOG_UART_TIMEOUT_MS  100U
#define LOG_MAX_DIGITS       10U

static osMessageQueueId_t sQueue = NULL;
static UART_HandleTypeDef *sUart = NULL;
static const char kDigits[] = "0123456789";

/* Appends src to dst starting at pos. Stops before the last byte. Returns the new pos. */
static uint8_t prvAppendText(char *dst, uint8_t pos, const char *src)
{
    uint8_t p = pos;
    uint8_t i = 0U;

    while ((src[i] != '\0') && (p < (uint8_t)(LOG_TEXT_LEN - 1U)))
    {
        dst[p] = src[i];
        p++;
        i++;
    }
    return p;
}

/* Appends a decimal number. Returns the new pos. */
static uint8_t prvAppendNumber(char *dst, uint8_t pos, uint32_t value)
{
    char     tmp[LOG_MAX_DIGITS];
    uint8_t  n = 0U;
    uint8_t  p = pos;
    uint32_t v = value;

    do
    {
        tmp[n] = kDigits[v % 10U];
        v = v / 10U;
        n++;
    } while ((v != 0U) && (n < LOG_MAX_DIGITS));

    while ((n > 0U) && (p < (uint8_t)(LOG_TEXT_LEN - 1U)))
    {
        n--;
        dst[p] = tmp[n];
        p++;
    }
    return p;
}

static bool prvPost(const char *label, bool withValue, uint32_t value)
{
    bool     result = false;
    LogMsg_t msg;
    uint8_t  pos = 0U;
    uint8_t  i;

    if ((sQueue != NULL) && (label != NULL))
    {
        for (i = 0U; i < LOG_TEXT_LEN; i++)
        {
            msg.text[i] = '\0';
        }

        pos = prvAppendText(msg.text, pos, label);
        if (withValue)
        {
            pos = prvAppendText(msg.text, pos, "=");
            pos = prvAppendNumber(msg.text, pos, value);
            (void)prvAppendText(msg.text, pos, "\r\n");
        }

        result = (osMessageQueuePut(sQueue, &msg, 0U, 0U) == osOK);
    }
    return result;
}

bool AppLog_Init(osMessageQueueId_t queue, UART_HandleTypeDef *huart)
{
    bool result = false;

    if ((queue != NULL) && (huart != NULL))
    {
        sQueue = queue;
        sUart  = huart;
        result = true;
    }
    return result;
}

bool AppLog_Text(const char *text)
{
    return prvPost(text, false, 0U);
}

bool AppLog_Value(const char *label, uint32_t value)
{
    return prvPost(label, true, value);
}

void AppLog_Run(void)
{
    LogMsg_t msg = {{'\0'}};
    uint8_t  buf[LOG_TEXT_LEN];
    uint8_t  len;

    if ((sQueue != NULL) && (sUart != NULL))
    {
        (void)AppLog_Text("BCM started\r\n");

        for (;;)
        {
            if (osMessageQueueGet(sQueue, &msg, NULL, osWaitForever) == osOK)
            {
                len = 0U;
                while ((len < LOG_TEXT_LEN) && (msg.text[len] != '\0'))
                {
                    buf[len] = (uint8_t)msg.text[len];
                    len++;
                }
                if (len > 0U)
                {
                    (void)HAL_UART_Transmit(sUart, buf, len, LOG_UART_TIMEOUT_MS);
                }
            }
        }
    }
}
