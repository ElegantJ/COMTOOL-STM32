#include <stdlib.h>
/* Real LVGL widgets, software renderer, firmware UI and a fake asynchronous service. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../Core/UI/COM_UI.c"
/* MinGW's assert can open a Windows dialog even with _OUT_TO_STDERR. */
#undef assert
#define assert(condition) do { if(!(condition)) { fprintf(stderr,"Assertion failed: %s (%s:%d)\n",#condition,__FILE__,__LINE__); exit(1); } } while(0)
static lv_color_t pixels[480*320], draw_buffer[480*10];
static ComResult results[COM_BUS_COUNT];
static ComConfig configured;
static uint8_t sent[64];
static uint16_t sent_len;
static unsigned last_bus,last_operation,sequence,requests;
static int reject;
static size_t peak;
uint32_t com_request_config(ComBus b,const ComConfig *cfg) {
    if(reject) return 0; configured=*cfg; last_bus=b; last_operation=COM_OP_CONFIG; ++requests; return ++sequence;
}
uint32_t com_request_send(ComBus b,const uint8_t *data,uint16_t len) {
    if(reject) return 0; assert(len<=64); memcpy(sent,data,len); sent_len=len; last_bus=b; last_operation=COM_OP_SEND; ++requests; return ++sequence;
}
uint32_t com_request_response(ComBus b,const uint8_t *data,uint16_t len) {
    if(reject) return 0; assert(len<=64); if(len) memcpy(sent,data,len); sent_len=len; last_bus=b; last_operation=COM_OP_RESPONSE; ++requests; return ++sequence;
}
int com_result(ComBus b,uint32_t ticket,ComResult *out) {
    if(results[b].ticket!=ticket) return 0; *out=results[b]; return 1;
}
static void flush(lv_disp_drv_t *driver,const lv_area_t *area,lv_color_t *color_p) {
    int x,y; for(y=area->y1;y<=area->y2;++y) for(x=area->x1;x<=area->x2;++x) {
        if(x>=0&&x<480&&y>=0&&y<320) pixels[y*480+x]=*color_p; ++color_p;
    } lv_disp_flush_ready(driver);
}
static void memory(void) {
    lv_mem_monitor_t monitor; lv_mem_monitor(&monitor);
    if(monitor.total_size-monitor.free_size>peak) peak=monitor.total_size-monitor.free_size;
    assert(monitor.free_biggest_size>2048); assert(lv_mem_test()==LV_RES_OK);
}
static void pump(void) { lv_tick_inc(55); lv_timer_handler(); lv_obj_update_layout(ui->screen); memory(); }
static void keyboard_bounds(void) {
    lv_area_t area; lv_obj_update_layout(ui->screen); lv_obj_get_coords(lv_obj_get_child(ui->overlay,-1),&area);
    assert(area.x1==0 && area.x2==479 && area.y1==104 && area.y2==319);
}
static void page(Page p) { lv_event_send(ui->navigation[p],LV_EVENT_CLICKED,NULL); pump(); }
static void choose(unsigned f,unsigned value) {
    lv_dropdown_set_selected(ui->fields[f],value); lv_event_send(ui->fields[f],LV_EVENT_VALUE_CHANGED,NULL);
}
static void complete(unsigned status) {
    results[last_bus].ticket=sequence; results[last_bus].status=status; results[last_bus].operation=last_operation; pump();
}
static void apply(void) { lv_event_send(ui->send,LV_EVENT_CLICKED,NULL); assert(active()->ticket); }
static void snap(const char *name) {
    char path[80]; FILE *file; unsigned i; snprintf(path,sizeof(path),"%s.ppm",name);
    lv_obj_add_flag(ui->notice,LV_OBJ_FLAG_HIDDEN); lv_obj_invalidate(ui->screen); lv_refr_now(NULL);
    file=fopen(path,"wb"); assert(file); fprintf(file,"P6\n480 320\n255\n");
    for(i=0;i<480*320;++i) { lv_color32_t c; c.full=lv_color_to32(pixels[i]); fputc(c.ch.red,file); fputc(c.ch.green,file); fputc(c.ch.blue,file); }
    fclose(file);
}
static void type_id(const char *text) {
    lv_obj_t *kb; open_keyboard(1); lv_textarea_set_text(ui->key_input,text);
    kb=lv_obj_get_child(ui->overlay,-1); lv_event_send(kb,LV_EVENT_READY,NULL); pump();
}
int main(void) {
#ifdef _WIN32
 _set_error_mode(_OUT_TO_STDERR);
#endif
    lv_disp_draw_buf_t buf; lv_disp_drv_t driver; unsigned i,b,p,before; lv_mem_monitor_t initial,final;
    lv_init(); lv_disp_draw_buf_init(&buf,draw_buffer,NULL,480*10); lv_disp_drv_init(&driver);
    driver.hor_res=480; driver.ver_res=320; driver.draw_buf=&buf; driver.flush_cb=flush;
    assert(lv_disp_drv_register(&driver)); com_ui_init(); pump();
    assert(ui->screen && !active()->valid); page(PAGE_CONFIG); choose(3,2); apply();
    assert(configured.uart.wordlength==UART_WORDLENGTH_9B && configured.uart.parity==UART_PARITY_EVEN);
    assert(!active()->valid && lv_obj_has_state(ui->send,LV_STATE_DISABLED));
    complete(HAL_OK); assert(active()->valid&&!active()->dirty); snap("uart-config");
    lv_dropdown_open(ui->fields[1]); pump(); snap("uart-options"); lv_dropdown_close(ui->fields[1]);
    page(PAGE_SEND); snap("uart-send");
    strcpy(active()->input,"GG"); before=requests; send_request(); assert(requests==before);
    memset(active()->input,'A',65); active()->input[65]=0; active()->ascii=1; send_request(); assert(requests==before);
    strcpy(active()->input,"hello"); active()->ending=1; send_request(); assert(sent_len==7 && sent[5]==13 && sent[6]==10); complete(HAL_OK);
    page(PAGE_CONFIG); choose(0,1); apply(); complete(HAL_OK); page(PAGE_SEND);
    assert(slave()); send_request(); assert(last_operation==COM_OP_RESPONSE&&!active()->armed); complete(HAL_OK); assert(active()->armed);
    lv_event_send(ui->secondary,LV_EVENT_CLICKED,NULL); assert(sent_len==0); complete(HAL_OK); assert(!active()->armed);
    open_keyboard(0); pump(); keyboard_bounds(); snap("ascii-keyboard"); close_overlay(NULL); page(PAGE_CONFIG); choose(0,0); apply(); complete(HAL_OK);
    page(PAGE_SEND); active()->cycle=1; active()->next_send=lv_tick_get(); pump(); before=requests; pump(); assert(requests==before); complete(HAL_OK);
    com_ui_show(COM_SPI); assert(!ui->bus[COM_UART].cycle); page(PAGE_CONFIG); choose(0,0); choose(1,3); apply();
    assert(configured.spi.cpol==SPI_POLARITY_HIGH&&configured.spi.cpha==SPI_PHASE_2EDGE); complete(HAL_OK); page(PAGE_SEND);
    send_request(); assert(sent_len==4&&sent[0]==0x9F); complete(HAL_OK); snap("spi-send");
    page(PAGE_CONFIG); choose(0,1); apply(); complete(HAL_OK); page(PAGE_SEND); send_request(); complete(HAL_BUSY); assert(!active()->armed);
    send_request(); complete(HAL_OK); assert(active()->armed); snap("spi-slave");
    com_ui_show(COM_I2C); page(PAGE_CONFIG); type_id("78"); before=requests; lv_event_send(ui->send,LV_EVENT_CLICKED,NULL); assert(requests==before);
    type_id("13"); choose(3,19); apply(); assert(configured.i2c.address==0x26 && configured.i2c.len==20); complete(HAL_OK);
    page(PAGE_SEND); send_request(); assert(sent_len==6&&sent[0]==0&&sent[1]==0x26&&sent[2]==1); complete(HAL_OK);
    active()->read=1; render(); send_request(); assert(sent_len==2&&sent[0]==1&&sent[1]==0x26); complete(HAL_OK); snap("i2c-read");
    page(PAGE_CONFIG); choose(0,1); apply(); complete(HAL_OK); page(PAGE_SEND); send_request(); assert(last_operation==COM_OP_RESPONSE&&sent_len==4); complete(HAL_OK);
    com_ui_show(COM_CAN); page(PAGE_CONFIG); type_id("800"); before=requests; lv_event_send(ui->send,LV_EVENT_CLICKED,NULL); assert(requests==before);
    type_id("7FF"); choose(3,1); choose(5,8); choose(0,1); apply(); complete(HAL_OK); page(PAGE_SEND); send_request();
    assert(sent_len==8); for(i=0;i<8;++i) assert(sent[i]==0); complete(HAL_OK); snap("can-rtr");
    page(PAGE_CONFIG); snap("can-config"); choose(0,2); apply(); complete(HAL_OK); page(PAGE_SEND); before=requests; send_request(); assert(requests==before && lv_obj_has_state(ui->send,LV_STATE_DISABLED));
    page(PAGE_CONFIG); choose(0,0); choose(3,0); apply(); complete(HAL_OK); page(PAGE_SEND); active()->input[0]=0; send_request(); assert(sent_len==0); complete(HAL_OK);
    page(PAGE_CONFIG); apply(); com_ui_show(COM_UART); complete(HAL_OK); assert(ui->bus[COM_CAN].valid&&!ui->bus[COM_CAN].ticket);
    page(PAGE_MONITOR);
    for(i=0;i<42;++i) { ComEvent e={0}; e.bus=COM_UART; e.kind=COM_EVENT_RX; e.port=2; e.len=4; e.data[0]=i; com_ui_event(&e); }
    pump(); assert(ui->count==40&&ui->overwritten==2); snap("monitor");
    /* Paging a sparse filter must not scroll past the matching rows. */
    ui->filter=1; ui->offset=0;
    lv_event_send(lv_obj_get_child(ui->body,3),LV_EVENT_CLICKED,NULL); assert(ui->offset==0);
    ui->filter=0; render(); pump();
    { char saved[256]; ComEvent e={0}; ui->frozen=1; strcpy(saved,lv_label_get_text(lv_obj_get_child(ui->rows[0],0)));
      e.bus=COM_UART;e.kind=COM_EVENT_RX;e.len=1;e.data[0]=0xFF;com_ui_event(&e);pump();
      assert(!strcmp(saved,lv_label_get_text(lv_obj_get_child(ui->rows[0],0)))); ui->frozen=0;
    }
    ui->page=PAGE_SEND; active()->ascii=0; strcpy(active()->input,"AA 55 01 02"); render(); open_keyboard(0); pump(); keyboard_bounds(); snap("hex-keyboard"); close_overlay(NULL);
    /* Independent glyph lookup: every generated CJK codepoint has a real bitmap. */
    { const lv_font_fmt_txt_dsc_t *d=com_font_14.dsc; const lv_font_fmt_txt_cmap_t *c=&d->cmaps[0];
      for(i=0;i<c->list_length;++i) { lv_font_glyph_dsc_t gd; uint32_t cp=c->range_start+c->unicode_list[i];
        assert(lv_font_get_glyph_dsc(&com_font_14,&gd,cp,0)); assert(gd.box_w&&gd.box_h); assert(lv_font_get_glyph_bitmap(&com_font_14,cp));
      } printf("Font: %u CJK glyphs resolved\n",c->list_length);
    }
    com_ui_show(COM_UART); page(PAGE_SEND); pump(); lv_mem_monitor(&initial);
    for(i=0;i<30;++i) for(b=0;b<4;++b) {
        com_ui_show((ComBus)b); for(p=0;p<3;++p) page((Page)p);
        lv_dropdown_open(ui->fields[0]); pump(); lv_dropdown_close(ui->fields[0]);
        open_keyboard(1); pump(); close_overlay(NULL);
    }
    com_ui_show(COM_UART); page(PAGE_SEND); pump(); lv_mem_monitor(&final);
    assert(final.free_size+128>=initial.free_size);
    printf("UI state: %u bytes; LVGL peak: %u / %u bytes; free after stress: %u; largest block: %u\n",(unsigned)sizeof(*ui),(unsigned)peak,(unsigned)final.total_size,(unsigned)final.free_size,(unsigned)final.free_biggest_size);
    printf("PASS: config confirmations, cross-bus completion, UART parity/response, I2C address/read/write, SPI roles, CAN RTR/limits/silent, bounded logs, UTF-8 fonts, 360 page switches and 120 keyboards\n");
    return 0;
}
