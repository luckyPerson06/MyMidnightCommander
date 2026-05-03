#ifndef INTERFACE_H
#define INTERFACE_H

#include "myfm.h"

void draw_all(AppState *state);
void draw_panel_header(Panel *panel, const char *title);
void draw_panel_content(Panel *panel);
void draw_status_bar(AppState *state);
void draw_copy_dialog(AppState *state);
void draw_input_line(const char *prompt, char *buffer, int size);
int show_dialog(const char *title, const char *text);
void show_message(const char *msg);
void show_error(const char *msg);
void refresh_panels(AppState *state);
void format_time(time_t t, char *buf, size_t buf_size);
void format_size(off_t size, char *buf, size_t buf_size);

#endif