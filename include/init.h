#ifndef INIT_H
#define INIT_H

#include "myfm.h"

void init_ncurses(void);
int load_config(AppState *state, const char *config_path);
void init_panels(AppState *state);
void init_default_tabs(AppState *state);
void cleanup(AppState *state);
void save_state(AppState *state);
int load_state(AppState *state);

#endif