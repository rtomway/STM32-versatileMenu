#ifndef ESP8266_H
#define ESP8266_H

#include "main.h"

#define ESP8266_BUFFER_SIZE 256

typedef struct WIFI_CONNCFG
{
    char ssid[32]; 
    char password[64]; 
} WIFI_CONNCFG;

typedef struct WEATHER_DATA
{
    char weather[16];
    char temperature[16];
    char humidity[16];
} WEATHER_DATA;

extern char esp8266_receive_data[ESP8266_BUFFER_SIZE];

HAL_StatusTypeDef esp8266_uart_init(void);
HAL_StatusTypeDef esp8266_init(void);
HAL_StatusTypeDef esp8266_init_atCmd(char *data);

HAL_StatusTypeDef esp8266_wifi_connect(void);
HAL_StatusTypeDef esp8266_wifi_checkandReCon(void);

HAL_StatusTypeDef esp8266_http_get_weather(void);
void parse_weather_data();
WEATHER_DATA get_weather_data();

#endif /* ESP8266_H */





