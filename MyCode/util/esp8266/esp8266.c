#include "esp8266.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <usart.h>
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "cJson/cJSON.h"

#define  ESP8266_RECEIVE_TIMEOUT 10

char esp8266_receive_data[ESP8266_BUFFER_SIZE] = {0};
int esp8266_wifiState = 0;

WEATHER_DATA weatherData;

static SemaphoreHandle_t xATResponseSem = NULL;

/***********************************************************************************************************************
 * @author xu
 *  * 函数名称：esp8266_init
 *  * 功能描述：esp8266初始化
 *  * 返 回 值：HAL_StatusTypeDef
 ***********************************************************************************************************************/
HAL_StatusTypeDef esp8266_init(void)
{
    //网络串口初始化
    esp8266_uart_init();

    // 检查esp8266是否正常工作
    esp8266_init_atCmd("AT");
    if (strstr(esp8266_receive_data, "OK") == NULL)
    {
        return HAL_ERROR;
    }
    //检查wifi是否正常工作
    if(esp8266_wifi_checkandReCon()== HAL_ERROR)
        return HAL_ERROR;

    //获取天气
    esp8266_http_get_weather();
    parse_weather_data();

    return HAL_OK;
}

/***********************************************************************************************************************
 * @author xu
 *  * 函数名称：esp8266_uart_init
 *  * 功能描述：串口初始化
 *  * 返 回 值：HAL_StatusTypeDef
 ***********************************************************************************************************************/
HAL_StatusTypeDef esp8266_uart_init(void)
{
    if (xATResponseSem == NULL)
    {
        xATResponseSem = xSemaphoreCreateBinary();
    }
    __HAL_UART_CLEAR_IDLEFLAG(&huart1);
    __HAL_UART_ENABLE_IT(&huart1, UART_IT_IDLE);
    memset(esp8266_receive_data, 0, ESP8266_BUFFER_SIZE);
    HAL_UARTEx_ReceiveToIdle_DMA(&huart1, (uint8_t *)esp8266_receive_data, ESP8266_BUFFER_SIZE);

    return HAL_OK;
}

/***********************************************************************************************************************
 * @author xu
 *  * 函数名称：HAL_UARTEx_RxEventCallback
 *  * 功能描述：空闲中断回调
 ***********************************************************************************************************************/
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if(huart->Instance == USART1)
    {
       xSemaphoreGiveFromISR(xATResponseSem, NULL);
       HAL_UARTEx_ReceiveToIdle_DMA(&huart1, (uint8_t *)esp8266_receive_data, ESP8266_BUFFER_SIZE);
    }
}

/***********************************************************************************************************************
 * @author xu
 *  * 函数名称：esp8266_wifi_checkandReCon
 *  * 功能描述：wifi检查并尝试重新连接
 *  * 返 回 值：HAL_StatusTypeDef
 ***********************************************************************************************************************/
HAL_StatusTypeDef esp8266_wifi_checkandReCon(void)
{
    int wifiConState = 0;
    // 查询WiFi连接状态
    esp8266_init_atCmd("AT+CWSTATE?");
    // 处于连接状态
    if (strstr(esp8266_receive_data, "OK") != NULL)
    {
        // 解析连接状态并保存
        esp8266_wifiState = esp8266_receive_data[22] - '0';
        return HAL_OK;
    }
    // 如果wifi没有连接，尝试重新连接5次
    if (strstr(esp8266_receive_data, "OK") == NULL)
    {
        wifiConState = 0;
        for (int i = 0; i < 5; i++)
        {
            if (esp8266_wifi_connect() == HAL_OK)
            {
                wifiConState = 1;
                break;
            }
        }
    }

    // 返回重连连接状态
    if (wifiConState == 0)
    {
        return HAL_ERROR;
    }
    // 解析连接状态并保存
    esp8266_wifi_checkandReCon();
    return HAL_OK;
}

/***********************************************************************************************************************
 * @author xu
 *  * 函数名称：esp8266_wifi_connect
 *  * 功能描述：连接WiFi
 *  * 返 回 值：HAL_StatusTypeDef
 ***********************************************************************************************************************/
HAL_StatusTypeDef esp8266_wifi_connect(void)
{
    //设置sta模式
    esp8266_init_atCmd("AT+CWMODE=1");
    if (strstr(esp8266_receive_data, "OK") == NULL)
    {
        return HAL_ERROR;
    }
    //连接wifi
    WIFI_CONNCFG wifiConnCfg;
    strcpy(wifiConnCfg.ssid, "xx");
    strcpy(wifiConnCfg.password, "200600xx");

    char wifiConnCmd[100];
    sprintf(wifiConnCmd, "AT+CWJAP=\"%s\",\"%s\"", wifiConnCfg.ssid, wifiConnCfg.password);

    esp8266_init_atCmd(wifiConnCmd);
    if (strstr(esp8266_receive_data, "OK") == NULL)
    {
        return HAL_ERROR;
    }

    return HAL_OK;
}


/***********************************************************************************************************************
 * @author xu
 *  * 函数名称：esp8266_init_atCmd
 *  * 功能描述：初始化esp8266的AT命令
 *  * 输入参数：data {type}
 *  * 返 回 值：HAL_StatusTypeDef
 ***********************************************************************************************************************/
HAL_StatusTypeDef esp8266_init_atCmd(char *data)
{
    memset(esp8266_receive_data, 0, ESP8266_BUFFER_SIZE);
    printf("%s\r\n", data);
    // 3. 等待信号量（超时阻塞）
    if (xSemaphoreTake(xATResponseSem, pdMS_TO_TICKS(1000)) != pdTRUE)
    {
        return HAL_TIMEOUT;
    }
    return HAL_OK;
}

/***********************************************************************************************************************
 * @author xu
 *  * 函数名称：esp8266_http_get_weather
 *  * 功能描述：获取天气数据
 *  * 返 回 值：HAL_StatusTypeDef
 ***********************************************************************************************************************/
HAL_StatusTypeDef esp8266_http_get_weather(void)
{
    char cmd[256];
    char httpReq[512];

    memset(esp8266_receive_data, 0, ESP8266_BUFFER_SIZE);

    // 1. 设置透传模式
    esp8266_init_atCmd("AT+CIPMODE=1");
    if (strstr(esp8266_receive_data, "OK") == NULL)
        return HAL_ERROR;

    // 2. 建立 TCP 连接
    sprintf(cmd, "AT+CIPSTART=\"TCP\",\"api.seniverse.com\",80");
    esp8266_init_atCmd(cmd);
    if (strstr(esp8266_receive_data, "OK") == NULL)
        return HAL_ERROR;

    // 3. 构造 HTTP GET 请求报文
    sprintf(httpReq,
            "GET /v3/weather/now.json?key=Sa0EkkKeurKXn6ru3&location=shenzhen&language=en&unit=c HTTP/1.1\r\n"
            "Host: api.seniverse.com\r\n"
            "Connection: close\r\n\r\n");

    // 4. 通知 ESP8266 将发送长度
    sprintf(cmd, "AT+CIPSEND=%d", strlen(httpReq));
    esp8266_init_atCmd(cmd);
    if (strstr(esp8266_receive_data, ">") == NULL)
        return HAL_ERROR; // 等待 ">" 提示

    // 5. 发送 HTTP 请求内容
    printf("%s", httpReq);
    if (xSemaphoreTake(xATResponseSem, pdMS_TO_TICKS(5000)) != pdTRUE)
        return HAL_TIMEOUT;

    // 6. 检查返回数据中是否包含 HTTP 200 OK
    if (strstr(esp8266_receive_data, "200 OK") != NULL)
    {
        return HAL_OK;
    }

    return HAL_ERROR;
}

/***********************************************************************************************************************
 * @author xu
 *  * 函数名称：parse_weather_data
 *  * 功能描述：解析天气数据
 ***********************************************************************************************************************/
void parse_weather_data()
{
    char *json_start = NULL;
    char *ipd_ptr = strstr(esp8266_receive_data, "+IPD,");
    if (ipd_ptr)
    {
        json_start = strchr(ipd_ptr, ':');
        if (json_start)
            json_start++; 
    }
    else
    {
        // 如果没有 +IPD 前缀，直接查找 HTTP body
        json_start = strstr(esp8266_receive_data, "\r\n\r\n");
        if (json_start)
            json_start += 4;
    }

    if (!json_start)
    {
        printf("No JSON data found!\r\n");
        return;
    }

    // 解析 JSON
    cJSON *root = cJSON_Parse(json_start);
    if (!root)
    {
        printf("JSON parse error!\r\n");
        return;
    }

    // 获取 now 对象
    cJSON *now = cJSON_GetObjectItem(root, "now");
    if (!now)
    {
        printf("No 'now' object in JSON!\r\n");
        cJSON_Delete(root);
        return;
    }

    // 提取字段
    cJSON *tmp = NULL;

    tmp = cJSON_GetObjectItem(now, "text");
    if (cJSON_IsString(tmp) && tmp->valuestring)
        strncpy(weatherData.weather, tmp->valuestring, sizeof(weatherData.weather) - 1);

    tmp = cJSON_GetObjectItem(now, "temp");
    if (cJSON_IsString(tmp) && tmp->valuestring)
        strncpy(weatherData.temperature, tmp->valuestring, sizeof(weatherData.temperature) - 1);
    else if (cJSON_IsNumber(tmp))
        snprintf(weatherData.temperature, sizeof(weatherData.temperature), "%.0f", tmp->valuedouble);

    tmp = cJSON_GetObjectItem(now, "humidity");
    if (cJSON_IsString(tmp) && tmp->valuestring)
        strncpy(weatherData.humidity, tmp->valuestring, sizeof(weatherData.humidity) - 1);
    else if (cJSON_IsNumber(tmp))
        snprintf(weatherData.humidity, sizeof(weatherData.humidity), "%.0f", tmp->valuedouble);

    cJSON_Delete(root);
}

/***********************************************************************************************************************
 * @author xu
 *  * 函数名称：get_weather_data
 *  * 功能描述：获取天气数据
 *  * 返 回 值：weatherData
 ***********************************************************************************************************************/
WEATHER_DATA get_weather_data()
{
    return weatherData;
}
