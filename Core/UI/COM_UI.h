#ifndef COM_UI_H
#define COM_UI_H
#include "lvgl.h"
#include "com_types.h"
void com_ui_init(void);
void com_ui_show(ComBus bus);
void com_ui_event(const ComEvent *event);
void com_ui_status(const char *text);
#endif
