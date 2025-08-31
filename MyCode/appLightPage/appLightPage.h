#ifndef _APPLIGHTPAGE_H_
#define _APPLIGHTPAGE_H_


#include "systemStatus/systemStatus.h"

extern SystemState g_appLightPage_state;

void appLightPage_init();
void appLightPage_draw();
void appLightPage_confirm_handler();
void appLightPage_cancle_handler();
void appLightPage_next_handler();
void appLightPage_back_handler();

#endif /* _APPLIGHTPAGE_H_ */