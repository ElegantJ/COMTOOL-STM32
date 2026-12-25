/* Native Windows viewer for the unmodified LVGL firmware interface. */
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <stdio.h>
#include <string.h>
#include "COM_UI.h"

enum { W = 480, H = 320 };
static uint32_t pixels[H][W];
static lv_color_t lines[W * 10];
static lv_indev_data_t pointer;
static HWND window;
static lv_indev_t *input;

static void flush(lv_disp_drv_t *d, const lv_area_t *area, lv_color_t *colors)
{
    for (int y = area->y1; y <= area->y2; y++)
        for (int x = area->x1; x <= area->x2; x++)
            pixels[y][x] = lv_color_to32(*colors++);
    if (window && lv_disp_flush_is_last(d)) InvalidateRect(window, NULL, FALSE);
    lv_disp_flush_ready(d);
}

static void read_mouse(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    (void)drv;
    data->point = pointer.point;
    data->state = pointer.state;
}

static void step(unsigned ms)
{
    lv_tick_inc(ms);
    lv_timer_handler();
}

static void click(int x, int y)
{
    pointer.point = (lv_point_t){x, y};
    pointer.state = LV_INDEV_STATE_PRESSED;
    step(60);
    pointer.state = LV_INDEV_STATE_RELEASED;
    step(60);
    step(60);
}

static int contains(lv_obj_t *obj, const char *text)
{
    if (lv_obj_check_type(obj, &lv_label_class) &&
        strstr(lv_label_get_text(obj), text)) return 1;
    for (unsigned i = 0; i < lv_obj_get_child_cnt(obj); i++)
        if (contains(lv_obj_get_child(obj, i), text)) return 1;
    return 0;
}

/* Exercise actual pointer events, including the protocol tab and monitor. */
static int try_bus(ComBus bus, const char *tx, const char *rx)
{
    click(60 + 117 * bus, 48);
    click(400, 298); /* Configuration */
    click(320, 244); /* Apply default configuration */
    step(500);
    click(70, 298);  /* Send page */
    click(320, 244); /* Send */
    step(500);
    click(230, 298); /* Monitor */
    step(100);
    if (!contains(lv_scr_act(), tx) || !pixels[10][10] ||
        (rx ? !contains(lv_scr_act(), rx) : !contains(lv_scr_act(), "RX 0 B"))) {
        fprintf(stderr, "Unexpected simulated traffic on bus %d, expected %s and %s\n",
                (int)bus, tx, rx ? rx : "no RX data");
        return 0;
    }
    return 1;
}

static int smoke_test(void)
{
    step(100);
    if (!try_bus(COM_UART, "TX U2 AA 55", "RX U2 AA 55") ||
        !try_bus(COM_SPI, "TX 9F 00", "RX 9F 00") ||
        !try_bus(COM_I2C, "TX 01 02 03 04", NULL) ||
        !try_bus(COM_CAN, "TX 32 01 02", NULL)) return 1;
    puts("PASS: LVGL pointer input, configuration and monitor on UART, SPI, I2C and CAN");
    return 0;
}

static LRESULT CALLBACK handle(HWND h, UINT msg, WPARAM w, LPARAM l)
{
    static DWORD previous;
    RECT rect;
    switch (msg) {
    case WM_CREATE:
        previous = GetTickCount();
        if (!SetTimer(h, 1, 15, NULL)) return -1;
        return 0;
    case WM_TIMER: {
        DWORD now = GetTickCount();
        step(now - previous);
        previous = now;
        return 0;
    }
    case WM_LBUTTONDOWN:
    case WM_MOUSEMOVE:
    case WM_LBUTTONUP:
        GetClientRect(h, &rect);
        if (rect.right && rect.bottom) {
            pointer.point.x = MulDiv(GET_X_LPARAM(l), W, rect.right);
            pointer.point.y = MulDiv(GET_Y_LPARAM(l), H, rect.bottom);
        }
        if (msg == WM_LBUTTONDOWN) {
            SetCapture(h);
            pointer.state = LV_INDEV_STATE_PRESSED;
            lv_indev_read_timer_cb(input->driver->read_timer);
        } else if (msg == WM_LBUTTONUP) {
            pointer.state = LV_INDEV_STATE_RELEASED;
            lv_indev_read_timer_cb(input->driver->read_timer);
            ReleaseCapture();
        }
        return 0;
    case WM_CAPTURECHANGED:
        pointer.state = LV_INDEV_STATE_RELEASED;
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT paint;
        HDC dc = BeginPaint(h, &paint);
        BITMAPINFO info = {0};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = W;
        info.bmiHeader.biHeight = -H;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        GetClientRect(h, &rect);
        StretchDIBits(dc, 0, 0, rect.right, rect.bottom, 0, 0, W, H,
                      pixels, &info, DIB_RGB_COLORS, SRCCOPY);
        EndPaint(h, &paint);
        return 0;
    }
    case WM_DESTROY:
        KillTimer(h, 1);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, msg, w, l);
}

int main(int argc, char **argv)
{
    lv_disp_draw_buf_t buffer;
    lv_disp_drv_t display;
    lv_indev_drv_t mouse;
    lv_init();
    lv_disp_draw_buf_init(&buffer, lines, NULL, W * 10);
    lv_disp_drv_init(&display);
    display.hor_res = W;
    display.ver_res = H;
    display.draw_buf = &buffer;
    display.flush_cb = flush;
    if (!lv_disp_drv_register(&display)) return 1;
    lv_indev_drv_init(&mouse);
    mouse.type = LV_INDEV_TYPE_POINTER;
    mouse.read_cb = read_mouse;
    input = lv_indev_drv_register(&mouse);
    if (!input) return 1;
    com_ui_init();
    if (argc == 2 && !strcmp(argv[1], "--test")) return smoke_test();

    SetProcessDPIAware();
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = handle;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.lpszClassName = L"COMTOOLSimulator";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    if (!RegisterClassW(&wc)) return 1;
    DWORD style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT outer = {0, 0, W * 2, H * 2};
    AdjustWindowRect(&outer, style, FALSE);
    window = CreateWindowW(wc.lpszClassName, L"COMTOOL / SIMULATOR - virtual buses only",
                           style, CW_USEDEFAULT, CW_USEDEFAULT, outer.right - outer.left,
                           outer.bottom - outer.top, NULL, NULL, wc.hInstance, NULL);
    if (!window) return 1;
    ShowWindow(window, SW_SHOW);
    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
