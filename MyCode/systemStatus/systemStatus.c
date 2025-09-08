#include "systemStatus.h"

#include "mainPage/mainPage.h"
#include "menuNavPage/menuNavPage.h"
#include "appAlarmPage/appAlarmPage.h"
#include "systemSettingPage/systemSettingPage.h"
#include "configStorage/configStorage.h"
#include "appLightPage/appLightPage.h"
#include "esp8266/esp8266.h"


SystemState *g_current_state = NULL;
SystemState *g_previous_state=NULL;

/******************************************************************************
 * @author xu 
 *  * 函数名称：systemState_init
 *  * 功能描述：系统状态初始化
*******************************************************************************/
void systemState_init()
{
    esp8266_init();
    
    configStorage_init();

    myU8g2_Init(&u8g2);
    u8g2_SetFont(&u8g2, u8g2_font_helvB12_tr);

    mainPage_init();
    menuNavPage_init();
    appAlarmPage_init();
    systemSettings_init();

    g_current_state = &g_mainPage_state;
    g_previous_state = NULL;
    g_current_state->draw();
}

/***********************************************************************************************************************
 * @author xu
 *  * 函数名称：systemState_rollBackOneStep
 *  * 功能描述：系统状态回滚一步
 ***********************************************************************************************************************/
void systemState_rollBackOneStep()
{
    if (g_previous_state != NULL)
    {
        g_current_state = g_previous_state;
    }
}

/***********************************************************************************************************************
 * @author xu
 *  * 函数名称：systemState_trans_Page
 *  * 功能描述：系统状态切换函数
 *  * 输入参数：current_state {type}
 ***********************************************************************************************************************/
void systemState_trans_Page(SystemState *current_state)
{
    g_previous_state = g_current_state;
    g_current_state = current_state;
}
