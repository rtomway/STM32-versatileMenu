#include "appLightPage.h"

#include "u8g2/u8g2.h"
#include "myU8g2/myU8g2.h"
#include "menuNavPage/menuNavPage.h"


SystemState g_appLightPage_state =
    {
        .handle_confirm = appLightPage_confirm_handler,
        .handle_cancel = appLightPage_cancle_handler,
        .handle_next = appLightPage_next_handler,
        .handle_back = appLightPage_back_handler,
        .draw = appLightPage_draw,
};


/******************************************************************************
 * @author xu
 *  * 函数名称：appLightPage_init
 *  * 功能描述：灯光应用初始化函数
 ******************************************************************************/
void appLightPage_init()
{

}

/******************************************************************************
 * @author xu
 *  * 函数名称：appLightPage_draw
 *  * 功能描述：灯光应用面绘制函数
 *******************************************************************************/
void appLightPage_draw()
{
    u8g2_ClearBuffer(&u8g2);
    // 绘制一个填充整个屏幕的矩形（全亮）
    u8g2_SetDrawColor(&u8g2, 1); // 设置绘制颜色为1（亮）
    u8g2_DrawBox(&u8g2, 0, 0, u8g2_GetDisplayWidth(&u8g2), u8g2_GetDisplayHeight(&u8g2));

    u8g2_SendBuffer(&u8g2);
}

/******************************************************************************
 * @author xu
 *  * 函数名称：appLightPage_confirm_handler
 *  * 功能描述：灯光应用按键处理函数
 *******************************************************************************/
void appLightPage_confirm_handler()
{
    systemState_trans_Page(&g_menuNavPage_state);
}

/******************************************************************************
 * @author xu
 *  * 函数名称：appLightPage_cancle_handler
 *  * 功能描述：灯光应用按键处理函数
 *******************************************************************************/
void appLightPage_cancle_handler()
{
    systemState_trans_Page(&g_menuNavPage_state);
}

/******************************************************************************
 * @author xu
 *  * 函数名称：appLightPage_next_handler
 *  * 功能描述：灯光应用按键处理函数
 *******************************************************************************/
void appLightPage_next_handler()
{
    systemState_trans_Page(&g_menuNavPage_state);
}

/******************************************************************************
 * @author xu
 *  * 函数名称：appLightPage_back_handler
 *  * 功能描述：灯光应用按键处理函数
 *******************************************************************************/
void appLightPage_back_handler()
{
    systemState_trans_Page(&g_menuNavPage_state);
}


