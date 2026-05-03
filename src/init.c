#include "init.h"
#include "interface.h"
#include "navigation.h"

void init_ncurses(void)
{
    initscr();
    keypad(stdscr, TRUE);
    cbreak();
    noecho();
    start_color();
    curs_set(0);
    
    init_pair(1, COLOR_CYAN, COLOR_BLACK);
    init_pair(2, COLOR_WHITE, COLOR_BLACK);
    init_pair(3, COLOR_GREEN, COLOR_BLACK);
    init_pair(4, COLOR_MAGENTA, COLOR_BLACK);
    init_pair(5, COLOR_RED, COLOR_BLACK);
    init_pair(6, COLOR_YELLOW, COLOR_BLACK);
    init_pair(7, COLOR_BLACK, COLOR_CYAN);
}

int load_config(AppState *state, const char *config_path)
{
    config_t cfg;
    const char *str_val;
    
    config_init(&cfg);
    
    if (!config_read_file(&cfg, config_path)) {
        config_destroy(&cfg);
        strcpy(state->left_path, "/home");
        strcpy(state->right_path, "/tmp");
        strcpy(state->sort_by, "name");
        state->show_hidden = 0;
        return -1;
    }
    
    if (config_lookup_string(&cfg, "panels.left_path", &str_val)) {
        strncpy(state->left_path, str_val, MAX_PATH - 1);
        state->left_path[MAX_PATH - 1] = '\0';
    } else {
        strcpy(state->left_path, "/home");
    }
    
    if (config_lookup_string(&cfg, "panels.right_path", &str_val)) {
        strncpy(state->right_path, str_val, MAX_PATH - 1);
        state->right_path[MAX_PATH - 1] = '\0';
    } else {
        strcpy(state->right_path, "/tmp");
    }
    
    if (config_lookup_string(&cfg, "settings.sort_by", &str_val)) {
        strncpy(state->sort_by, str_val, 15);
        state->sort_by[15] = '\0';
    } else {
        strcpy(state->sort_by, "name");
    }
    
    config_lookup_bool(&cfg, "settings.show_hidden", &state->show_hidden);
    
    config_destroy(&cfg);
    return 0;
}

void init_panels(AppState *state)
{
    int width = COLS / 2;
    int height = LINES - 3;
    
    if (height < 1) height = 1;
    if (width < 40) width = 40;
    
    state->left.x = 0;
    state->left.y = 1;
    state->left.width = width;
    state->left.height = height;
    state->left.win = newwin(height, width, 1, 0);
    state->left.tab_win = newwin(1, width, 0, 0);
    state->left.tabs = NULL;
    state->left.tab_count = 0;
    state->left.active_tab = 0;
    
    state->right.x = width;
    state->right.y = 1;
    state->right.width = width;
    state->right.height = height;
    state->right.win = newwin(height, width, 1, width);
    state->right.tab_win = newwin(1, width, 0, width);
    state->right.tabs = NULL;
    state->right.tab_count = 0;
    state->right.active_tab = 0;
    
    if (!state->left.win || !state->right.win) {
        endwin();
        fprintf(stderr, "Failed to create windows\n");
        exit(1);
    }
    
    scrollok(state->left.win, FALSE);
    scrollok(state->right.win, FALSE);
    
    wbkgd(state->left.win, COLOR_PAIR(2));
    wbkgd(state->right.win, COLOR_PAIR(2));
    
    wrefresh(state->left.win);
    wrefresh(state->right.win);
}

static Tab* create_tab(const char *path)
{
    Tab *tab = (Tab*)malloc(sizeof(Tab));
    if (!tab) return NULL;
    
    memset(tab, 0, sizeof(Tab));
    strncpy(tab->path, path, MAX_PATH - 1);
    tab->path[MAX_PATH - 1] = '\0';
    tab->cursor_pos = 0;
    tab->scroll_offset = 0;
    tab->files = NULL;
    tab->file_count = 0;
    tab->capacity = 0;
    
    return tab;
}

static void add_tab_to_panel(Panel *panel, Tab *tab)
{
    Tab **new_tabs = (Tab**)realloc(panel->tabs, (panel->tab_count + 1) * sizeof(Tab*));
    if (!new_tabs) return;
    
    panel->tabs = new_tabs;
    panel->tabs[panel->tab_count] = tab;
    panel->tab_count++;
    panel->active_tab = panel->tab_count - 1;
}

void init_default_tabs(AppState *state)
{
    Tab *left_tab = create_tab(state->left_path);
    Tab *right_tab = create_tab(state->right_path);
    
    if (left_tab) {
        load_directory(left_tab, state->left_path, state->show_hidden);
        add_tab_to_panel(&state->left, left_tab);
    }
    
    if (right_tab) {
        load_directory(right_tab, state->right_path, state->show_hidden);
        add_tab_to_panel(&state->right, right_tab);
    }
}

static void free_panel_tabs(Panel *panel)
{
    for (int i = 0; i < panel->tab_count; i++) {
        if (panel->tabs[i]) {
            if (panel->tabs[i]->files) {
                free_files(panel->tabs[i]->files, panel->tabs[i]->file_count);
            }
            free(panel->tabs[i]);
        }
    }
    free(panel->tabs);
    panel->tabs = NULL;
    panel->tab_count = 0;
    panel->active_tab = 0;
}

void cleanup(AppState *state)
{
    free_panel_tabs(&state->left);
    free_panel_tabs(&state->right);
    
    if (state->left.win) delwin(state->left.win);
    if (state->left.tab_win) delwin(state->left.tab_win);
    if (state->right.win) delwin(state->right.win);
    if (state->right.tab_win) delwin(state->right.tab_win);
    
    endwin();
}

void save_state(AppState *state)
{
    config_t cfg;
    config_setting_t *root;
    config_setting_t *panels_setting;
    config_setting_t *setting;
    
    config_init(&cfg);
    root = config_root_setting(&cfg);
    
    panels_setting = config_setting_add(root, "panels", CONFIG_TYPE_GROUP);
    
    setting = config_setting_add(panels_setting, "left_path", CONFIG_TYPE_STRING);
    if (state->left.tab_count > 0 && state->left.tabs[0]) {
        config_setting_set_string(setting, state->left.tabs[0]->path);
    } else {
        config_setting_set_string(setting, "/home");
    }
    
    setting = config_setting_add(panels_setting, "right_path", CONFIG_TYPE_STRING);
    if (state->right.tab_count > 0 && state->right.tabs[0]) {
        config_setting_set_string(setting, state->right.tabs[0]->path);
    } else {
        config_setting_set_string(setting, "/tmp");
    }
    
    config_write_file(&cfg, "config/myfm.conf");
    config_destroy(&cfg);
}

int load_state(AppState *state)
{
    return load_config(state, "config/myfm.conf");
}