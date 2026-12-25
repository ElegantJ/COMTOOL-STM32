/* 480x320 terminal; one work page + one keyboard. GUI never calls HAL.
 * UTF-8. State and history use the existing LVGL pool, not extra SRAM arrays. */
#include "COM_UI.h"
#include "main.h"
#include "com_service.h"
#include "com_parse.h"
#include <stdio.h>
#include <string.h>
LV_FONT_DECLARE(com_font_14);
#define BG 0x101B23
#define PANEL 0x1A2933
#define EDGE 0x31424D
#define TEXT 0xEDF4F4
#define SUB 0xA4B7C2
#define GREEN 0x6FE3BB
#define BLUE 0x8BBEF9
#define AMBER 0xF1C779
#define RED 0xFF9A94
#define HISTORY 40
#define INPUT_SIZE (COM_DATA_MAX*3+1)
typedef enum { PAGE_SEND, PAGE_MONITOR, PAGE_CONFIG } Page;
typedef struct {
    ComConfig applied, submitted;
    uint32_t ticket, started, next_send, tx, rx, errors;
    uint16_t choice[6];
    char id[9], input[INPUT_SIZE];
    uint8_t valid, dirty, armed, role, submitted_role, dlc, submitted_dlc;
    uint8_t ascii, ending, read, period, cycle, response_size, timed_out;
} BusState;
typedef struct { ComEvent event; uint32_t tick; } LogItem;
typedef struct {
    BusState bus[COM_BUS_COUNT]; LogItem history[HISTORY];
    unsigned head,count,overwritten,offset,filter; ComBus active; Page page;
    uint8_t frozen,logs_dirty,in_render,key_config;
    lv_obj_t *screen,*body,*status,*notice,*notice_text,*protocol[4],*navigation[3],*fields[6];
    lv_obj_t *payload,*send,*secondary,*bytes,*summary,*state,*cycle,*counter,*rows[4],*overlay,*key_input;
    lv_timer_t *timer; uint32_t notice_until;
    lv_style_t surface,button,primary,selected,text,input;
} UI;
static UI *ui;
static const char *const names[]={"UART","SPI","I2C","CAN"};
static const uint32_t uart_rates[]={9600,19200,38400,57600,115200,128000,230400,460800,921600,1000000};
static const uint32_t can_rates[]={50000,100000,125000,250000,500000,1000000};
static const uint32_t can_modes[]={CAN_MODE_NORMAL,CAN_MODE_LOOPBACK,CAN_MODE_SILENT,CAN_MODE_SILENT_LOOPBACK};
static const uint16_t periods[]={1000,500,2000};
static void render(void); static void refresh(void); static void render_logs(void);
static void send_request(void); static void open_keyboard(unsigned config);
static BusState *active(void) { return &ui->bus[ui->active]; }
static int slave(void) {
    BusState *b=active();
    if(!b->valid && ui->active!=COM_CAN) return b->choice[0]!=0;
    if(ui->active==COM_UART) return b->role!=0;
    if(ui->active==COM_SPI) return b->applied.spi.mode==SPI_MODE_SLAVE;
    if(ui->active==COM_I2C) return b->applied.i2c.mode!=0;
    return 0;
}
static void color(lv_obj_t *o,uint32_t c) { lv_obj_set_style_text_color(o,lv_color_hex(c),0); }
static lv_obj_t *box(lv_obj_t *p,int x,int y,int w,int h) {
    lv_obj_t *o=lv_obj_create(p); lv_obj_remove_style_all(o); lv_obj_add_style(o,&ui->surface,0);
    lv_obj_set_pos(o,x,y); lv_obj_set_size(o,w,h); lv_obj_clear_flag(o,LV_OBJ_FLAG_SCROLLABLE); return o;
}
static lv_obj_t *label(lv_obj_t *p,const char *s,int x,int y,int w,uint32_t c) {
    lv_obj_t *o=lv_label_create(p); lv_obj_add_style(o,&ui->text,0); lv_obj_set_pos(o,x,y);
    if(w>0) lv_obj_set_width(o,w); lv_label_set_text(o,s); color(o,c); return o;
}
static lv_obj_t *button(lv_obj_t *p,const char *s,int x,int y,int w,int h,lv_event_cb_t cb,uintptr_t data,int primary) {
    lv_obj_t *o=lv_btn_create(p),*l; lv_obj_remove_style_all(o); lv_obj_add_style(o,&ui->button,0);
    if(primary) lv_obj_add_style(o,&ui->primary,0); lv_obj_add_style(o,&ui->selected,LV_STATE_CHECKED);
    lv_obj_set_style_bg_opa(o,LV_OPA_50,LV_STATE_DISABLED); lv_obj_set_pos(o,x,y); lv_obj_set_size(o,w,h);
    l=label(o,s,0,0,0,primary?BG:TEXT); lv_obj_center(l);
    if(cb) lv_obj_add_event_cb(o,cb,LV_EVENT_CLICKED,(void *)data); return o;
}
static void caption(lv_obj_t *o,const char *s) { lv_obj_t *l=lv_obj_get_child(o,0); lv_label_set_text(l,s); lv_obj_center(l); }
static void disabled(lv_obj_t *o,int off) { if(off) lv_obj_add_state(o,LV_STATE_DISABLED); else lv_obj_clear_state(o,LV_STATE_DISABLED); }
static void notice(const char *s,int error) {
    if(!ui) return; lv_label_set_text(ui->notice_text,s); color(ui->notice_text,error?RED:GREEN);
    lv_obj_clear_flag(ui->notice,LV_OBJ_FLAG_HIDDEN); lv_obj_move_foreground(ui->notice); ui->notice_until=lv_tick_get()+2500;
}
static void append_log(const ComEvent *e) {
    unsigned i=(ui->head+ui->count)%HISTORY;
    if(ui->count==HISTORY) { i=ui->head; ui->head=(ui->head+1)%HISTORY; ++ui->overwritten; } else ++ui->count;
    ui->history[i].event=*e; ui->history[i].tick=lv_tick_get(); ui->logs_dirty=1;
}
void com_ui_status(const char *s) { notice(s,1); }
void com_ui_event(const ComEvent *e) {
    BusState *b; if(!ui||!e||(unsigned)e->bus>=COM_BUS_COUNT) return; b=&ui->bus[e->bus];
    if(e->kind==COM_EVENT_CONFIG) return; /* Configuration confirmed through retained results. */
    if(e->kind==COM_EVENT_ERROR) { ++b->errors; b->cycle=0; }
    if(!e->remote) { if(e->kind==COM_EVENT_TX) b->tx+=e->len; if(e->kind==COM_EVENT_RX) b->rx+=e->len; }
    if(e->bus==ui->active) { append_log(e); if(e->kind==COM_EVENT_ERROR) { notice("总线错误，请检查配置与接线",1); refresh(); } }
}
static void defaults(ComBus bus) {
    BusState *b=&ui->bus[bus]; memset(b->choice,0,sizeof(b->choice));
    if(bus==COM_UART) { b->choice[1]=4; strcpy(b->input,"AA 55 01 00 02 0D 0A"); }
    if(bus==COM_SPI) strcpy(b->input,"9F 00 00 00");
    if(bus==COM_I2C) { strcpy(b->id,"13"); b->choice[3]=7; strcpy(b->input,"01 02 03 04"); }
    if(bus==COM_CAN) { b->choice[1]=4; b->choice[5]=8; strcpy(b->id,"032"); strcpy(b->input,"01 02 03 04 05 06 07 08"); }
    b->dirty=1;
}
static int parse_config(ComConfig *cfg) {
    BusState *b=active(); uint32_t n; memset(cfg,0,sizeof(*cfg));
    switch(ui->active) {
    case COM_UART:
        cfg->uart.baudrate=uart_rates[b->choice[1]];
        cfg->uart.parity=b->choice[3]==0?UART_PARITY_NONE:b->choice[3]==1?UART_PARITY_ODD:UART_PARITY_EVEN;
        cfg->uart.wordlength=b->choice[3]?UART_WORDLENGTH_9B:UART_WORDLENGTH_8B;
        cfg->uart.stopbits=b->choice[4]?UART_STOPBITS_2:UART_STOPBITS_1; break;
    case COM_SPI:
        cfg->spi.mode=b->choice[0]?SPI_MODE_SLAVE:SPI_MODE_MASTER;
        cfg->spi.cpol=b->choice[1]&2?SPI_POLARITY_HIGH:SPI_POLARITY_LOW;
        cfg->spi.cpha=b->choice[1]&1?SPI_PHASE_2EDGE:SPI_PHASE_1EDGE;
        cfg->spi.dataSize=SPI_DATASIZE_8BIT; cfg->spi.baudrate=SPI_BAUDRATEPRESCALER_256; break;
    case COM_I2C:
        if(!com_parse_uint(b->id,16,0x77,&n)||n<8) { notice("地址范围为 08-77，使用七位地址",1); return 0; }
        cfg->i2c.address=(uint8_t)(n<<1); cfg->i2c.mode=b->choice[0]; cfg->i2c.len=b->choice[3]+1; break;
    case COM_CAN:
        if(!com_parse_uint(b->id,16,b->choice[2]?0x1FFFFFFF:0x7FF,&n)) { notice(b->choice[2]?"扩展帧 ID 范围 0-1FFFFFFF":"标准帧 ID 范围 0-7FF",1); return 0; }
        cfg->can.id=n; cfg->can.extended=b->choice[2]; cfg->can.remote=b->choice[3];
        cfg->can.baudrate=can_rates[b->choice[1]]; cfg->can.mode=can_modes[b->choice[0]]; break;
    default: return 0;
    } return 1;
}
static void restore_choices(void) {
    BusState *b=active(); unsigned i; if(!b->valid) { notice("尚无成功配置，请设置后应用",1); return; }
    switch(ui->active) {
    case COM_UART:
        b->choice[0]=b->role; for(i=0;i<10;++i) if(uart_rates[i]==b->applied.uart.baudrate) b->choice[1]=i;
        b->choice[3]=b->applied.uart.parity==UART_PARITY_NONE?0:b->applied.uart.parity==UART_PARITY_ODD?1:2;
        b->choice[4]=b->applied.uart.stopbits==UART_STOPBITS_2; break;
    case COM_SPI:
        b->choice[0]=b->applied.spi.mode==SPI_MODE_SLAVE;
        b->choice[1]=(b->applied.spi.cpol==SPI_POLARITY_HIGH?2:0)+(b->applied.spi.cpha==SPI_PHASE_2EDGE); break;
    case COM_I2C:
        b->choice[0]=b->applied.i2c.mode; b->choice[3]=b->applied.i2c.len-1;
        snprintf(b->id,sizeof(b->id),"%02X",b->applied.i2c.address>>1); break;
    case COM_CAN:
        for(i=0;i<6;++i) if(can_rates[i]==b->applied.can.baudrate) b->choice[1]=i;
        for(i=0;i<4;++i) if(can_modes[i]==b->applied.can.mode) b->choice[0]=i;
        b->choice[2]=b->applied.can.extended; b->choice[3]=b->applied.can.remote; b->choice[5]=b->dlc;
        snprintf(b->id,sizeof(b->id),"%lX",(unsigned long)b->applied.can.id); break;
    default: break;
    } b->dirty=0;
}
static void config_change(lv_event_t *e) {
    unsigned index=(uintptr_t)lv_event_get_user_data(e); BusState *b=active(); if(ui->in_render) return;
    b->choice[index]=lv_dropdown_get_selected(lv_event_get_target(e)); b->dirty=1; b->cycle=0; refresh();
}
static void config_action(lv_event_t *e) {
    BusState *b=active(); ComConfig cfg; if(b->ticket) return;
    if((uintptr_t)lv_event_get_user_data(e)) { restore_choices(); render(); return; }
    if(!parse_config(&cfg)) return; b->ticket=com_request_config(ui->active,&cfg);
    if(!b->ticket) { notice("配置队列已满，请重试",1); return; }
    b->cycle=0; b->submitted=cfg; b->submitted_role=b->choice[0]; b->submitted_dlc=b->choice[5];
    b->started=lv_tick_get(); b->timed_out=0; notice("配置已排队，等待硬件结果",0); refresh();
}
static lv_obj_t *dropdown(unsigned index,const char *title,const char *options,int x,int y) {
    lv_obj_t *o; label(ui->body,title,x,y,220,SUB); o=lv_dropdown_create(ui->body); lv_obj_add_style(o,&ui->input,0);
    lv_obj_set_pos(o,x,y+18); lv_obj_set_size(o,220,30); lv_obj_set_style_pad_top(o,5,0); lv_obj_set_style_pad_bottom(o,3,0);
    lv_dropdown_set_options_static(o,options); lv_dropdown_set_selected(o,active()->choice[index]);
    lv_obj_add_style(lv_dropdown_get_list(o),&ui->input,0); lv_obj_set_style_max_height(lv_dropdown_get_list(o),170,0);
    lv_obj_add_event_cb(o,config_change,LV_EVENT_VALUE_CHANGED,(void *)(uintptr_t)index); ui->fields[index]=o; return o;
}
static void id_click(lv_event_t *e) { (void)e; if(!active()->ticket) open_keyboard(1); }
static void draw_config(void) {
    BusState *b=active(); char address[24];
    if(ui->active==COM_UART) {
        dropdown(0,"工作方式","主动发送\n应答端 (LF)",0,0);
        dropdown(1,"波特率 / baud","9600\n19200\n38400\n57600\n115200\n128000\n230400\n460800\n921600\n1000000",236,0);
        dropdown(2,"有效数据位","8 bit",0,51); dropdown(3,"校验","无\n奇校验\n偶校验",236,51);
        dropdown(4,"停止位","1\n2",0,102); label(ui->body,"USART2 TX / RX",236,127,220,SUB);
    } else if(ui->active==COM_SPI) {
        dropdown(0,"总线角色","主机\n从机",0,0); dropdown(1,"时钟模式 / CPOL CPHA","Mode 0 / 0 0\nMode 1 / 0 1\nMode 2 / 1 0\nMode 3 / 1 1",236,0);
        dropdown(2,"主机时钟分频","/ 256",0,51); dropdown(3,"数据宽度","8 bit",236,51);
        dropdown(4,"位序","MSB 高位优先",0,102); label(ui->body,"PA4 CS 低有效",236,127,220,SUB);
    } else if(ui->active==COM_I2C) {
        dropdown(0,"总线角色","主机\n从机",0,0); label(ui->body,"地址 / 七位 HEX",236,0,220,SUB);
        snprintf(address,sizeof(address),"0x%s",b->id); ui->fields[1]=button(ui->body,address,236,18,220,30,id_click,0,0);
        dropdown(2,"总线速率","100 kHz",0,51); dropdown(3,"主机读取长度 / B","1\n2\n3\n4\n5\n6\n7\n8\n9\n10\n11\n12\n13\n14\n15\n16\n17\n18\n19\n20",236,51);
        label(ui->body,"主机为目标地址",0,112,220,SUB); label(ui->body,"从机为自身地址",236,112,220,SUB);
        label(ui->body,"范围 08-77",0,132,220,SUB); label(ui->body,"从机应答最多 8 B",236,132,220,SUB);
    } else {
        dropdown(0,"节点模式","正常\n回环\n静默\n静默回环",0,0); dropdown(1,"波特率 / kbit/s","50\n100\n125\n250\n500\n1000",236,0);
        dropdown(2,"标识符格式","标准帧\n扩展帧",0,51); dropdown(3,"帧类型","数据帧\n远程帧",236,51);
        label(ui->body,"发送 ID / HEX",0,102,220,SUB); ui->fields[4]=button(ui->body,b->id,0,120,220,30,id_click,0,0);
        dropdown(5,"远程帧 DLC / 数据帧自动","0\n1\n2\n3\n4\n5\n6\n7\n8",236,102);
    }
    ui->secondary=button(ui->body,"撤销修改",0,156,112,32,config_action,1,0);
    ui->send=button(ui->body,"应用配置",120,156,336,32,config_action,0,1);
}
static unsigned data_limit(void) { return ui->active==COM_SPI?32:ui->active==COM_CAN?8:ui->active==COM_I2C?(slave()?8:62):COM_DATA_MAX; }
static int parse_payload(uint8_t *data,uint16_t *len,int ending) {
    BusState *b=active(); unsigned i,n=strlen(b->input),limit=data_limit(); *len=0;
    if(b->ascii) {
        if(n>limit) return 0;
        for(i=0;i<n;++i) { unsigned char ch=b->input[i]; if((ch<32&&ch!='\r'&&ch!='\n'&&ch!='\t')||ch>126) return 0; data[i]=ch; } *len=n;
    } else if(!com_parse_hex(b->input,data,limit,len)) return 0;
    if(ending&&ui->active==COM_UART) {
        unsigned count=b->ending==1?2:b->ending?1:0; if(*len+count>limit) return 0;
        if(b->ending==1||b->ending==3) data[(*len)++]='\r'; if(b->ending==1||b->ending==2) data[(*len)++]='\n';
    } return 1;
}
static void update_count(void) {
    uint8_t data[COM_DATA_MAX]; uint16_t len; char s[40]; if(!ui->bytes) return;
    if(parse_payload(data,&len,1)) { snprintf(s,sizeof(s),"%u / %u B",len,data_limit()); color(ui->bytes,SUB); }
    else { strcpy(s,"格式或长度错误"); color(ui->bytes,RED); } lv_label_set_text(ui->bytes,s);
}
static void payload_changed(lv_event_t *e) {
    if(ui->in_render) return; snprintf(active()->input,sizeof(active()->input),"%s",lv_textarea_get_text(lv_event_get_target(e))); update_count();
}
static void format_click(lv_event_t *e) {
    BusState *b=active(); unsigned ascii=(uintptr_t)lv_event_get_user_data(e),i; uint8_t data[COM_DATA_MAX]; uint16_t len; char *p=b->input;
    if(ascii==b->ascii) return; if(!parse_payload(data,&len,0)) { notice("请先修正格式或长度",1); return; }
    if(ascii) {
        for(i=0;i<len;++i) if((data[i]<32&&data[i]!='\n'&&data[i]!='\r'&&data[i]!='\t')||data[i]>126) { notice("包含不可显示字节，请保留 HEX",1); return; }
        memcpy(p,data,len); p[len]=0;
    } else { for(i=0;i<len;++i) p+=sprintf(p,i?" %02X":"%02X",data[i]); *p=0; }
    b->ascii=ascii; render();
}
static void key_click(lv_event_t *e) { (void)e; open_keyboard(0); }
static void send_click(lv_event_t *e) { (void)e; if(!active()->valid||active()->dirty) { ui->page=PAGE_CONFIG; render(); return; } send_request(); }
static void clear_click(lv_event_t *e) {
    BusState *b=active(); (void)e; if(b->cycle) { b->cycle=0; refresh(); return; } if(b->ticket) return;
    if(b->armed) { b->ticket=com_request_response(ui->active,NULL,0); b->response_size=0; b->started=lv_tick_get(); b->timed_out=0;
        if(!b->ticket) notice("队列已满，请重试",1); refresh(); return; } b->input[0]=0; render();
}
static void option_changed(lv_event_t *e) {
    BusState *b=active(); unsigned type=(uintptr_t)lv_event_get_user_data(e); if(ui->in_render) return;
    if(type==0) { b->cycle=lv_obj_has_state(lv_event_get_target(e),LV_STATE_CHECKED); if(b->cycle) { b->next_send=lv_tick_get(); send_request(); } }
    else if(type==1) b->period=lv_dropdown_get_selected(lv_event_get_target(e));
    else if(type==2) { b->ending=lv_dropdown_get_selected(lv_event_get_target(e)); update_count(); }
    else { b->read=lv_dropdown_get_selected(lv_event_get_target(e)); render(); } refresh();
}
static lv_obj_t *small_select(const char *options,unsigned selected,int x,int w,unsigned action) {
    lv_obj_t *o=lv_dropdown_create(ui->body); lv_obj_add_style(o,&ui->input,0); lv_obj_set_pos(o,x,113); lv_obj_set_size(o,w,30);
    lv_obj_set_style_pad_top(o,5,0); lv_obj_set_style_pad_bottom(o,2,0); lv_dropdown_set_options_static(o,options); lv_dropdown_set_selected(o,selected);
    lv_obj_add_style(lv_dropdown_get_list(o),&ui->input,0); lv_obj_add_event_cb(o,option_changed,LV_EVENT_VALUE_CHANGED,(void *)(uintptr_t)action); return o;
}
static void draw_send(void) {
    BusState *b=active(); char s[80]; int remote=ui->active==COM_CAN&&b->applied.can.remote,read=ui->active==COM_I2C&&!slave()&&b->read;
    const char *title=ui->active==COM_CAN?"CAN 节点":slave()?(ui->active==COM_UART?"应答端 / LF":"从机应答"):"主动发送";
    label(ui->body,title,0,0,180,TEXT); ui->state=label(ui->body,"",320,0,136,GREEN); lv_obj_set_style_text_align(ui->state,LV_TEXT_ALIGN_RIGHT,0);
    ui->summary=label(ui->body,"",0,20,456,SUB); lv_obj_set_style_text_font(ui->summary,&lv_font_montserrat_12,0);
    label(ui->body,slave()?"应答数据":read?"读取事务":remote?"远程请求":"发送数据",0,39,100,SUB);
    if(!remote&&!read) {
        ui->bytes=label(ui->body,"",104,39,210,SUB); button(ui->body,"HEX",326,35,62,25,format_click,0,!b->ascii); button(ui->body,"ASCII",394,35,62,25,format_click,1,b->ascii);
        ui->payload=lv_textarea_create(ui->body); lv_obj_add_style(ui->payload,&ui->input,0); lv_obj_set_pos(ui->payload,0,64); lv_obj_set_size(ui->payload,410,44);
        lv_obj_set_style_pad_all(ui->payload,6,0); lv_textarea_set_max_length(ui->payload,INPUT_SIZE-1); lv_textarea_set_text(ui->payload,b->input);
        lv_obj_add_event_cb(ui->payload,payload_changed,LV_EVENT_VALUE_CHANGED,NULL); lv_obj_add_event_cb(ui->payload,key_click,LV_EVENT_CLICKED,NULL);
        button(ui->body,LV_SYMBOL_KEYBOARD,416,64,40,44,key_click,0,0); update_count();
    } else {
        lv_obj_t *panel=box(ui->body,0,64,456,44); lv_obj_set_style_bg_color(panel,lv_color_hex(PANEL),0);
        if(read) snprintf(s,sizeof(s),"READ  0x%02X  /  %u B",b->applied.i2c.address>>1,b->applied.i2c.len);
        else snprintf(s,sizeof(s),"RTR  ID 0x%lX  /  DLC %u",(unsigned long)b->applied.can.id,b->dlc); label(panel,s,10,12,436,BLUE);
    }
    if(slave()) label(ui->body,ui->active==COM_UART?"完整 LF 请求触发一次应答":"外部时钟；未装载时返回 00",0,120,315,SUB);
    else if(ui->active==COM_I2C) small_select("写入\n读取",b->read,0,120,3);
    else {
        ui->cycle=lv_checkbox_create(ui->body); lv_obj_set_pos(ui->cycle,0,118); lv_obj_add_style(ui->cycle,&ui->text,0); lv_checkbox_set_text(ui->cycle,"循环");
        lv_obj_set_style_bg_color(ui->cycle,lv_color_hex(GREEN),LV_PART_INDICATOR|LV_STATE_CHECKED);
        if(b->cycle) lv_obj_add_state(ui->cycle,LV_STATE_CHECKED); lv_obj_add_event_cb(ui->cycle,option_changed,LV_EVENT_VALUE_CHANGED,(void *)0);
        small_select("1000 ms\n500 ms\n2000 ms",b->period,88,116,1);
    }
    if(ui->active==COM_UART) small_select("无行尾\nCR + LF\nLF\nCR",b->ending,326,130,2);
    ui->secondary=button(ui->body,"清空输入",0,148,112,38,clear_click,0,0); ui->send=button(ui->body,"发送一次",120,148,336,38,send_click,0,1);
}
static void send_request(void) {
    BusState *b=active(); uint8_t data[COM_DATA_MAX]={0}; uint16_t len=0; int response=slave(); if(b->ticket) return;
    if(!b->valid||b->dirty) { b->cycle=0; notice("请先应用配置",1); refresh(); return; }
    if(ui->active==COM_CAN&&b->applied.can.mode==CAN_MODE_SILENT) { b->cycle=0; notice("静默模式仅接收",1); refresh(); return; }
    if(ui->active==COM_CAN&&b->applied.can.remote) len=b->dlc;
    else if(ui->active==COM_I2C&&!response&&b->read) { data[0]=1; data[1]=b->applied.i2c.address; len=2; }
    else {
        if(!parse_payload(data,&len,1)||(!len&&ui->active!=COM_CAN)) { b->cycle=0; notice("输入无效，请检查字节格式与长度",1); refresh(); return; }
        if(ui->active==COM_I2C&&!response) { memmove(data+2,data,len); data[0]=0; data[1]=b->applied.i2c.address; len+=2; }
    }
    b->ticket=response?com_request_response(ui->active,data,len):com_request_send(ui->active,data,len);
    if(!b->ticket) { b->cycle=0; notice("发送队列已满，请重试",1); }
    else { b->started=lv_tick_get(); b->timed_out=0; b->response_size=len; b->next_send=b->started+periods[b->period]; } refresh();
}
static const char *kind(const ComEvent *e) { return e->kind==COM_EVENT_TX?"TX":e->kind==COM_EVENT_RX?"RX":"ERR"; }
static int match(const ComEvent *e) { return !ui->filter||(ui->filter==1&&e->kind==COM_EVENT_TX)||(ui->filter==2&&e->kind==COM_EVENT_RX)||(ui->filter==3&&e->kind==COM_EVENT_ERROR); }
static unsigned visible_indices(unsigned indices[4]) {
    unsigned found=0,skip=0,n;
    for(n=0;n<ui->count&&found<4;++n) { unsigned i=(ui->head+ui->count-1-n)%HISTORY; if(!match(&ui->history[i].event)) continue; if(skip++<ui->offset) continue; indices[found++]=i; } return found;
}
static void close_overlay(lv_event_t *e) { (void)e; lv_obj_del(ui->overlay); ui->overlay=NULL; ui->key_input=NULL; }
static void details_click(lv_event_t *e) {
    unsigned indices[4],count=visible_indices(indices),row=(uintptr_t)lv_event_get_user_data(e),i,offset;
    char s[COM_DATA_MAX*3+120]; const ComEvent *event; lv_obj_t *details;
    if(ui->frozen) { notice("先恢复显示，再查看详情",1); return; } if(row>=count) return;
    event=&ui->history[indices[row]].event; ui->overlay=box(ui->screen,0,0,480,320);
    label(ui->overlay,"数据详情",12,14,250,TEXT); button(ui->overlay,"返回",380,6,88,34,close_overlay,0,0);
    offset=snprintf(s,sizeof(s),"%s  %s  %u B\n",names[event->bus],kind(event),event->len);
    if(event->kind==COM_EVENT_ERROR) offset+=snprintf(s+offset,sizeof(s)-offset,"STATUS 0x%08lX\n",(unsigned long)event->code);
    if(event->bus==COM_CAN) offset+=snprintf(s+offset,sizeof(s)-offset,"%s %s ID %lX DLC %u\n",event->extended?"EXT":"STD",event->remote?"RTR":"DATA",(unsigned long)event->id,event->len);
    if(event->bus==COM_UART) offset+=snprintf(s+offset,sizeof(s)-offset,"USART%u\n",event->port);
    if(!event->remote) for(i=0;i<event->len&&i<COM_DATA_MAX;++i) offset+=snprintf(s+offset,sizeof(s)-offset,"%02X ",event->data[i]);
    details=box(ui->overlay,12,52,456,256); lv_obj_add_flag(details,LV_OBJ_FLAG_SCROLLABLE); label(details,s,0,0,450,TEXT);
}
static void monitor_action(lv_event_t *e) {
    unsigned action=(uintptr_t)lv_event_get_user_data(e); BusState *b=active();
    if(action==0) { ui->filter=lv_dropdown_get_selected(lv_event_get_target(e)); ui->offset=0; ui->frozen=0; }
    if(action==1) { ui->frozen=!ui->frozen; caption(lv_event_get_target(e),ui->frozen?"恢复":"冻结"); }
    if(action==2) { ui->head=ui->count=ui->offset=ui->overwritten=0; b->tx=b->rx=b->errors=0; ui->frozen=0; }
    if(action==3) {
        unsigned n,matched=0;
        for(n=0;n<ui->count;++n) if(match(&ui->history[(ui->head+n)%HISTORY].event)) ++matched;
        if(ui->offset+4<matched) ui->offset+=4; ui->frozen=0;
    }
    if(action==4) { ui->offset=ui->offset>=4?ui->offset-4:0; ui->frozen=0; }
    if(action!=1) { render(); return; } ui->logs_dirty=1; render_logs();
}
static void draw_monitor(void) {
    unsigned i; lv_obj_t *filter=lv_dropdown_create(ui->body); lv_obj_add_style(filter,&ui->input,0); lv_obj_set_pos(filter,0,0); lv_obj_set_size(filter,104,30);
    lv_obj_set_style_pad_top(filter,5,0); lv_dropdown_set_options_static(filter,"全部\nTX 发送\nRX 接收\n错误");
    lv_dropdown_set_selected(filter,ui->filter); lv_obj_add_style(lv_dropdown_get_list(filter),&ui->input,0); lv_obj_add_event_cb(filter,monitor_action,LV_EVENT_VALUE_CHANGED,(void *)0);
    button(ui->body,ui->frozen?"恢复":"冻结",112,0,80,30,monitor_action,1,0); button(ui->body,"清空",200,0,80,30,monitor_action,2,0);
    button(ui->body,LV_SYMBOL_UP,288,0,80,30,monitor_action,3,0); button(ui->body,LV_SYMBOL_DOWN,376,0,80,30,monitor_action,4,0);
    label(ui->body,"时间 / 方向 / 数据   点击行查看详情",0,36,456,SUB);
    for(i=0;i<4;++i) ui->rows[i]=button(ui->body,"",0,57+i*25,456,24,details_click,i,0);
    ui->counter=label(ui->body,"",0,166,456,SUB); lv_obj_set_style_text_font(ui->counter,&lv_font_montserrat_12,0); ui->logs_dirty=1; render_logs();
}
static void render_logs(void) {
    unsigned indices[4],count,i,j,offset; char s[COM_DATA_MAX*3+64]; BusState *b=active(); if(ui->page!=PAGE_MONITOR||!ui->counter) return;
    snprintf(s,sizeof(s),"TX %lu B   RX %lu B   ERR %lu   %u/40  +%u",(unsigned long)b->tx,(unsigned long)b->rx,(unsigned long)b->errors,ui->count,ui->overwritten); lv_label_set_text(ui->counter,s);
    if(ui->frozen||!ui->logs_dirty) return; count=visible_indices(indices);
    for(i=0;i<4;++i) {
        lv_obj_t *l=lv_obj_get_child(ui->rows[i],0);
        if(i>=count) { lv_label_set_text(l,i?"":"暂无匹配数据"); color(l,SUB); }
        else {
            const LogItem *item=&ui->history[indices[i]]; const ComEvent *event=&item->event;
            offset=snprintf(s,sizeof(s),"%05lu %s ",(unsigned long)(item->tick/1000%100000),kind(event));
            if(event->kind==COM_EVENT_ERROR) snprintf(s+offset,sizeof(s)-offset,"0x%08lX",(unsigned long)event->code);
            else {
                if(event->bus==COM_CAN) offset+=snprintf(s+offset,sizeof(s)-offset,"%lX%s ",(unsigned long)event->id,event->remote?" RTR":"");
                if(event->bus==COM_UART) offset+=snprintf(s+offset,sizeof(s)-offset,"U%u ",event->port);
                if(event->remote) snprintf(s+offset,sizeof(s)-offset,"DLC %u",event->len);
                else for(j=0;j<event->len&&j<COM_DATA_MAX;++j) offset+=snprintf(s+offset,sizeof(s)-offset,"%02X ",event->data[j]);
            }
            lv_label_set_text(l,s); color(l,event->kind==COM_EVENT_TX?GREEN:event->kind==COM_EVENT_RX?BLUE:RED);
        }
        lv_obj_set_width(l,440); lv_label_set_long_mode(l,LV_LABEL_LONG_DOT); lv_obj_set_pos(l,4,3);
    } ui->logs_dirty=0;
}
static const char *const hex_map[]={"0","1","2","3","4","5","\n","6","7","8","9","A","B","\n","C","D","E","F"," ",LV_SYMBOL_BACKSPACE,"\n",LV_SYMBOL_CLOSE,LV_SYMBOL_OK,""};
static const lv_btnmatrix_ctrl_t hex_control[]={1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,3,3};
static void keyboard_done(lv_event_t *e) {
    lv_event_code_t code=lv_event_get_code(e); if(code!=LV_EVENT_READY&&code!=LV_EVENT_CANCEL) return;
    if(code==LV_EVENT_READY) {
        BusState *b=active(); const char *s=lv_textarea_get_text(ui->key_input);
        if(ui->key_config) { snprintf(b->id,sizeof(b->id),"%s",s); b->dirty=1; b->cycle=0; } else snprintf(b->input,sizeof(b->input),"%s",s);
    } close_overlay(NULL); render();
}
static void open_keyboard(unsigned config) {
    lv_obj_t *kb; BusState *b=active(); if(ui->overlay) return;
    ui->key_config=config; ui->overlay=box(ui->screen,0,0,480,320);
    label(ui->overlay,config?"地址 / ID 输入":b->ascii?"ASCII 数据输入":"HEX 字节输入",12,10,450,TEXT);
    ui->key_input=lv_textarea_create(ui->overlay); lv_obj_add_style(ui->key_input,&ui->input,0); lv_obj_set_pos(ui->key_input,12,36); lv_obj_set_size(ui->key_input,456,60);
    lv_textarea_set_max_length(ui->key_input,config?(ui->active==COM_I2C?2:8):INPUT_SIZE-1); lv_textarea_set_text(ui->key_input,config?b->id:b->input);
    if(config) lv_textarea_set_accepted_chars(ui->key_input,"0123456789ABCDEFabcdef");
    kb=lv_keyboard_create(ui->overlay); lv_obj_set_align(kb,LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(kb,0,104); lv_obj_set_size(kb,480,216); lv_obj_add_style(kb,&ui->input,0);
    lv_obj_set_style_bg_color(kb,lv_color_hex(PANEL),LV_PART_ITEMS); lv_obj_set_style_text_color(kb,lv_color_hex(TEXT),LV_PART_ITEMS);
    lv_obj_set_style_radius(kb,4,LV_PART_ITEMS); lv_obj_set_style_shadow_width(kb,0,LV_PART_ITEMS); lv_keyboard_set_textarea(kb,ui->key_input);
    if(config||!b->ascii) { lv_keyboard_set_map(kb,LV_KEYBOARD_MODE_USER_1,(const char **)hex_map,hex_control); lv_keyboard_set_mode(kb,LV_KEYBOARD_MODE_USER_1); }
    lv_obj_add_event_cb(kb,keyboard_done,LV_EVENT_ALL,NULL);
}
static void nav_click(lv_event_t *e) {
    unsigned id=(uintptr_t)lv_event_get_user_data(e); if(id<4) { com_ui_show((ComBus)id); return; }
    ui->page=(Page)(id-4); ui->frozen=0; render();
}
static void render(void) {
    unsigned i; ui->in_render=1; lv_obj_clean(ui->body); memset(ui->fields,0,sizeof(ui->fields)); memset(ui->rows,0,sizeof(ui->rows));
    ui->payload=ui->send=ui->secondary=ui->bytes=ui->summary=ui->state=ui->cycle=ui->counter=NULL;
    for(i=0;i<4;++i) { if(i==(unsigned)ui->active) lv_obj_add_state(ui->protocol[i],LV_STATE_CHECKED); else lv_obj_clear_state(ui->protocol[i],LV_STATE_CHECKED); }
    for(i=0;i<3;++i) { if(i==(unsigned)ui->page) lv_obj_add_state(ui->navigation[i],LV_STATE_CHECKED); else lv_obj_clear_state(ui->navigation[i],LV_STATE_CHECKED); }
    if(ui->page==PAGE_SEND) draw_send(); else if(ui->page==PAGE_CONFIG) draw_config(); else draw_monitor(); ui->in_render=0; refresh();
}
static void refresh(void) {
    BusState *b=active(); char s[90]; unsigned i; int silent=ui->active==COM_CAN&&b->applied.can.mode==CAN_MODE_SILENT;
    const char *state=b->ticket?(b->timed_out?"等待总线结束":"处理中"):b->dirty||!b->valid?"待应用配置":b->cycle?"循环发送":b->armed?"等待请求":"就绪";
    lv_label_set_text(ui->status,state);
    if(ui->page==PAGE_CONFIG) {
        for(i=0;i<6;++i) if(ui->fields[i]) disabled(ui->fields[i],b->ticket!=0);
        disabled(ui->send,b->ticket!=0); disabled(ui->secondary,b->ticket!=0); caption(ui->send,b->ticket?"正在应用":b->dirty?"应用配置 *":"应用配置");
    }
    if(ui->page!=PAGE_SEND) return; lv_label_set_text(ui->state,state); color(ui->state,b->valid&&!b->dirty?GREEN:AMBER);
    if(!b->valid) strcpy(s,"CONFIG REQUIRED");
    else if(ui->active==COM_UART) snprintf(s,sizeof(s),"%lu / 8%s%u / USART2",(unsigned long)b->applied.uart.baudrate,b->applied.uart.parity==UART_PARITY_NONE?"N":b->applied.uart.parity==UART_PARITY_ODD?"O":"E",b->applied.uart.stopbits==UART_STOPBITS_2?2:1);
    else if(ui->active==COM_SPI) snprintf(s,sizeof(s),"MODE %u / 8 bit / %s / MSB",(b->applied.spi.cpol==SPI_POLARITY_HIGH?2:0)+(b->applied.spi.cpha==SPI_PHASE_2EDGE),slave()?"EXT CLK":"CLK /256");
    else if(ui->active==COM_I2C) snprintf(s,sizeof(s),"100 kHz / 7-bit 0x%02X / %s",b->applied.i2c.address>>1,slave()?"SLAVE":"MASTER");
    else snprintf(s,sizeof(s),"%lu kbit/s / %s 0x%lX / %s",(unsigned long)(b->applied.can.baudrate/1000),b->applied.can.extended?"EXT":"STD",(unsigned long)b->applied.can.id,silent?"SILENT":b->applied.can.mode==CAN_MODE_NORMAL?"NORMAL":"LOOP");
    lv_label_set_text(ui->summary,s);
    caption(ui->send,!b->valid||b->dirty?"前往配置":b->ticket?"等待结果":slave()?"装载应答":silent?"静默接收":ui->active==COM_I2C&&b->read?"读取数据":"发送一次");
    disabled(ui->send,b->ticket||(silent&&b->valid&&!b->dirty)); caption(ui->secondary,b->cycle?"停止循环":b->armed?(ui->active==COM_UART?"停止应答":"清零应答"):"清空输入");
    disabled(ui->secondary,b->ticket&&!b->cycle);
    if(ui->cycle) { ui->in_render=1; if(b->cycle) lv_obj_add_state(ui->cycle,LV_STATE_CHECKED); else lv_obj_clear_state(ui->cycle,LV_STATE_CHECKED); disabled(ui->cycle,!b->valid||b->dirty||silent); ui->in_render=0; }
}
static void tick(lv_timer_t *timer) {
    unsigned i; uint32_t now=lv_tick_get(); (void)timer;
    for(i=0;i<COM_BUS_COUNT;++i) {
        BusState *b=&ui->bus[i]; ComResult result; if(!b->ticket) continue;
        if(com_result((ComBus)i,b->ticket,&result)) {
            b->ticket=0; b->timed_out=0;
            if(result.status==HAL_OK) {
                if(result.operation==COM_OP_CONFIG) { b->applied=b->submitted; b->role=b->submitted_role; b->dlc=b->submitted_dlc; b->valid=1; b->dirty=0; b->armed=0; }
                if(result.operation==COM_OP_RESPONSE) b->armed=b->response_size!=0;
            } else { b->cycle=0; if(result.operation==COM_OP_CONFIG) { b->valid=0; b->dirty=1; b->armed=0; } }
            if(i==(unsigned)ui->active) {
                if(!ui->overlay&&result.operation==COM_OP_CONFIG) render(); else refresh();
                if(result.status!=HAL_OK) notice(result.status==HAL_BUSY?"总线忙，请在事务结束后重试":"操作失败，请检查配置与接线",1);
                else if(result.operation==COM_OP_CONFIG) notice("硬件配置已生效",0);
                else if(result.operation==COM_OP_RESPONSE) notice(b->armed?"应答已装载，等待外部请求":i==COM_UART?"自动应答已停止":"应答已清零",0);
                else if(!b->cycle) notice("事务已完成，请查看监视",0);
            }
        } else if(!b->timed_out&&(uint32_t)(now-b->started)>3000) { b->timed_out=1; b->cycle=0; if(i==(unsigned)ui->active) { notice("总线超时，等待当前事务结束",1); refresh(); } }
    }
    if(active()->cycle&&!active()->ticket&&(int32_t)(now-active()->next_send)>=0) send_request();
    if(ui->page==PAGE_MONITOR) render_logs(); if((int32_t)(now-ui->notice_until)>=0) lv_obj_add_flag(ui->notice,LV_OBJ_FLAG_HIDDEN);
}
void com_ui_show(ComBus bus) {
    if((unsigned)bus>=COM_BUS_COUNT) return; if(!ui) com_ui_init(); if(ui->overlay) close_overlay(NULL);
    if(bus!=ui->active) { active()->cycle=0; ui->head=ui->count=ui->overwritten=ui->offset=ui->filter=0; ui->frozen=0; ui->active=bus; } render();
}
void com_ui_init(void) {
    unsigned i; lv_obj_t *old; if(ui) { com_ui_show(COM_UART); return; }
    ui=lv_mem_alloc(sizeof(*ui)); LV_ASSERT_MALLOC(ui); if(!ui) return; memset(ui,0,sizeof(*ui));
    lv_style_init(&ui->surface); lv_style_set_bg_opa(&ui->surface,LV_OPA_COVER); lv_style_set_bg_color(&ui->surface,lv_color_hex(BG));
    lv_style_set_text_font(&ui->surface,&com_font_14); lv_style_set_text_color(&ui->surface,lv_color_hex(TEXT));
    lv_style_init(&ui->text); lv_style_set_text_font(&ui->text,&com_font_14); lv_style_set_text_color(&ui->text,lv_color_hex(TEXT));
    lv_style_init(&ui->button); lv_style_set_bg_opa(&ui->button,LV_OPA_COVER); lv_style_set_bg_color(&ui->button,lv_color_hex(PANEL)); lv_style_set_radius(&ui->button,5); lv_style_set_pad_all(&ui->button,4);
    lv_style_init(&ui->primary); lv_style_set_bg_color(&ui->primary,lv_color_hex(GREEN));
    lv_style_init(&ui->selected); lv_style_set_bg_color(&ui->selected,lv_color_hex(0x243831)); lv_style_set_border_color(&ui->selected,lv_color_hex(GREEN)); lv_style_set_border_width(&ui->selected,2); lv_style_set_border_side(&ui->selected,LV_BORDER_SIDE_BOTTOM);
    lv_style_init(&ui->input); lv_style_set_bg_color(&ui->input,lv_color_hex(PANEL)); lv_style_set_bg_opa(&ui->input,LV_OPA_COVER);
    lv_style_set_text_color(&ui->input,lv_color_hex(TEXT)); lv_style_set_text_font(&ui->input,&com_font_14); lv_style_set_border_color(&ui->input,lv_color_hex(EDGE)); lv_style_set_border_width(&ui->input,1);
    lv_style_set_radius(&ui->input,5); lv_style_set_shadow_width(&ui->input,0); lv_style_set_anim_time(&ui->input,0);
    for(i=0;i<COM_BUS_COUNT;++i) defaults((ComBus)i);
    old=lv_scr_act(); ui->screen=box(NULL,0,0,480,320); label(ui->screen,"COMTOOL / BUS TERMINAL",12,5,300,SUB);
    ui->status=label(ui->screen,"",328,5,140,GREEN); lv_obj_set_style_text_align(ui->status,LV_TEXT_ALIGN_RIGHT,0);
    for(i=0;i<4;++i) ui->protocol[i]=button(ui->screen,names[i],8+i*117,28,113,40,nav_click,i,0);
    ui->body=box(ui->screen,12,78,456,188);
    for(i=0;i<3;++i) ui->navigation[i]=button(ui->screen,i==0?"发送":i==1?"监视":"配置",8+i*156,279,152,38,nav_click,i+4,0);
    ui->notice=box(ui->screen,12,228,456,42); lv_obj_set_style_bg_color(ui->notice,lv_color_hex(0x294536),0);
    lv_obj_set_style_border_width(ui->notice,1,0); lv_obj_set_style_border_color(ui->notice,lv_color_hex(EDGE),0); lv_obj_clear_flag(ui->notice,LV_OBJ_FLAG_CLICKABLE);
    ui->notice_text=label(ui->notice,"",8,5,440,GREEN); lv_obj_add_flag(ui->notice,LV_OBJ_FLAG_HIDDEN);
    lv_scr_load(ui->screen); if(old) lv_obj_del(old); render(); ui->timer=lv_timer_create(tick,50,NULL);
}
