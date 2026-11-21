#include "calculator_ui.h"
#include "screen_manager.h"
#include "esp_log.h"
#include "bsp/esp-bsp.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

LV_FONT_DECLARE(font_ru_32);

static const char *TAG = "CALC_UI";
static lv_obj_t *s_screen = NULL;
static lv_obj_t *s_input_label = NULL;   // Верхняя строка (ввод)
static lv_obj_t *s_result_label = NULL;  // Нижняя строка (результат)

static char s_input_str[64] = "";
static bool s_show_result = false;

static void update_display(void) {
    bsp_display_lock(0);
    lv_label_set_text(s_input_label, strlen(s_input_str) ? s_input_str : "0");
    if (!s_show_result) {
        lv_label_set_text(s_result_label, "");
    }
    bsp_display_unlock();
}

static void gesture_cb(lv_event_t *e) {
    lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
    if (dir == LV_DIR_RIGHT) {
        screen_manager_switch(SCREEN_MENU);
    }
}

// Простой парсер выражения (поддерживает +, -, x, /)
static float evaluate_expression(const char *expr) {
    float result = 0;
    float current_num = 0;
    char current_op = '+';
    bool has_decimal = false;
    float decimal_mult = 0.1f;
    
    for (int i = 0; i <= strlen(expr); i++) {
        char c = expr[i];
        
        if (c >= '0' && c <= '9') {
            if (has_decimal) {
                current_num += (c - '0') * decimal_mult;
                decimal_mult /= 10.0f;
            } else {
                current_num = current_num * 10 + (c - '0');
            }
        } else if (c == '.') {
            has_decimal = true;
            decimal_mult = 0.1f;
        } else if (c == '+' || c == '-' || c == 'x' || c == '/' || c == '\0') {
            // Применяем предыдущую операцию
            if (current_op == '+') result += current_num;
            else if (current_op == '-') result -= current_num;
            else if (current_op == 'x') result *= current_num;
            else if (current_op == '/') {
                if (current_num != 0) result /= current_num;
                else return 0; // Деление на 0
            }
            
            // Готовимся к следующему числу
            current_op = c;
            current_num = 0;
            has_decimal = false;
        }
    }
    return result;
}

static void input_btn_cb(lv_event_t *e) {
    const char *txt = lv_label_get_text(lv_obj_get_child(lv_event_get_target(e), 0));
    
    if (s_show_result) {
        // Если показан результат, начинаем новое вычисление
        strcpy(s_input_str, txt);
        s_show_result = false;
    } else {
        // Просто добавляем символ
        if (strlen(s_input_str) < 30) {
            // Заменяем "*" и "/" на "x" и "/" для единообразия
            if (txt[0] == '*') strcat(s_input_str, "x");
            else strcat(s_input_str, txt);
        }
    }
    update_display();
}

static void eq_btn_cb(lv_event_t *e) {
    if (strlen(s_input_str) == 0) return;
    
    float res = evaluate_expression(s_input_str);
    
    // Форматируем результат
    char buf[32];
    snprintf(buf, sizeof(buf), "%.4f", res);
    // Убираем лишние нули
    char *dot = strchr(buf, '.');
    if (dot) {
        char *end = buf + strlen(buf) - 1;
        while (end > dot && *end == '0') { *end = '\0'; end--; }
        if (end == dot) *end = '\0';
    }
    
    bsp_display_lock(0);
    lv_label_set_text(s_result_label, buf);
    bsp_display_unlock();
    
    s_show_result = true;
}

static void clear_btn_cb(lv_event_t *e) {
    s_input_str[0] = '\0';
    s_show_result = false;
    bsp_display_lock(0);
    lv_label_set_text(s_result_label, "");
    bsp_display_unlock();
    update_display();
}

static void back_btn_cb(lv_event_t *e) {
    if (s_show_result) {
        s_input_str[0] = '\0';
        s_show_result = false;
        bsp_display_lock(0);
        lv_label_set_text(s_result_label, "");
        bsp_display_unlock();
    } else if (strlen(s_input_str) > 0) {
        s_input_str[strlen(s_input_str) - 1] = '\0';
    }
    update_display();
}

lv_obj_t *calculator_ui_create(void) {
    s_screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(s_screen, lv_color_black(), 0);
    lv_obj_set_style_border_width(s_screen, 0, 0);
    lv_obj_add_flag(s_screen, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(s_screen, gesture_cb, LV_EVENT_GESTURE, NULL);

    // Верхняя строка (ввод)
    s_input_label = lv_label_create(s_screen);
    lv_label_set_text(s_input_label, "0");
    lv_obj_set_style_text_color(s_input_label, lv_color_white(), 0);
    lv_obj_set_style_text_font(s_input_label, &font_ru_32, 0);
    lv_obj_align(s_input_label, LV_ALIGN_TOP_RIGHT, -20, 40);
    lv_obj_set_width(s_input_label, 380);
    lv_obj_set_style_text_align(s_input_label, LV_TEXT_ALIGN_RIGHT, 0);

    // Нижняя строка (результат)
    s_result_label = lv_label_create(s_screen);
    lv_label_set_text(s_result_label, "");
    lv_obj_set_style_text_color(s_result_label, lv_color_hex(0x00FF00), 0); // Зеленый результат
    lv_obj_set_style_text_font(s_result_label, &font_ru_32, 0);
    lv_obj_align(s_result_label, LV_ALIGN_TOP_RIGHT, -20, 80);
    lv_obj_set_width(s_result_label, 380);
    lv_obj_set_style_text_align(s_result_label, LV_TEXT_ALIGN_RIGHT, 0);

    // Сетка кнопок (подняли выше)
    const char *keys[5][4] = {
        {"7", "8", "9", "/"},
        {"4", "5", "6", "x"},
        {"1", "2", "3", "-"},
        {"AC", "0", ".", "+"},
        {"=", "<-", "", ""} // Нижний ряд: = и удаление
    };

    int start_y = 130; 
    
    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 4; col++) {
            if (strlen(keys[row][col]) == 0) continue; 

            lv_obj_t *btn = lv_button_create(s_screen);
            
            if (strcmp(keys[row][col], "=") == 0) {
                lv_obj_set_size(btn, 190, 55);
                lv_obj_align(btn, LV_ALIGN_TOP_LEFT, 10, start_y + row * 65);
            } else if (strcmp(keys[row][col], "<-") == 0) {
                lv_obj_set_size(btn, 90, 55);
                lv_obj_align(btn, LV_ALIGN_TOP_LEFT, 210, start_y + row * 65);
            } else {
                lv_obj_set_size(btn, 90, 55);
                if (col == 3) {
                    lv_obj_align(btn, LV_ALIGN_TOP_LEFT, 310, start_y + row * 65);
                } else {
                    lv_obj_align(btn, LV_ALIGN_TOP_LEFT, 10 + col * 100, start_y + row * 65);
                }
            }

            if (strcmp(keys[row][col], "AC") == 0 || strcmp(keys[row][col], "=") == 0 || strcmp(keys[row][col], "<-") == 0) {
                lv_obj_set_style_bg_color(btn, lv_color_hex(0x1A2A40), 0); 
            } else if (strchr("+-x/", keys[row][col][0])) {
                lv_obj_set_style_bg_color(btn, lv_color_hex(0xD36F28), 0); 
            } else {
                lv_obj_set_style_bg_color(btn, lv_color_hex(0x1A2A40), 0); 
            }

            lv_obj_set_style_radius(btn, 10, 0);

            lv_obj_t *lbl = lv_label_create(btn);
            if (strcmp(keys[row][col], "<-") == 0) {
                lv_label_set_text(lbl, "<-"); // Текстовый символ вместо иконки
            } else {
                lv_label_set_text(lbl, keys[row][col]);
            }
            
            lv_obj_set_style_text_color(lbl, lv_color_white(), 0);
            lv_obj_set_style_text_font(lbl, &font_ru_32, 0);
            
            lv_obj_center(lbl);
            lv_obj_clear_flag(lbl, LV_OBJ_FLAG_CLICKABLE);

            if (strcmp(keys[row][col], "AC") == 0) {
                lv_obj_add_event_cb(btn, clear_btn_cb, LV_EVENT_CLICKED, NULL);
            } else if (strcmp(keys[row][col], "=") == 0) {
                lv_obj_add_event_cb(btn, eq_btn_cb, LV_EVENT_CLICKED, NULL);
            } else if (strcmp(keys[row][col], "<-") == 0) {
                lv_obj_add_event_cb(btn, back_btn_cb, LV_EVENT_CLICKED, NULL);
            } else {
                lv_obj_add_event_cb(btn, input_btn_cb, LV_EVENT_CLICKED, NULL);
            }
        }
    }

    return s_screen;
}

lv_obj_t *calculator_ui_get_screen(void) {
    return s_screen;
}
