#include <sys/ioctl.h>
#include <signal.h>
#include "myfm.h"
#include "init.h"
#include "interface.h"
#include "navigation.h"
#include "file_ops.h"

static volatile int resize_flag = 0;

static void handle_signal(int sig)
{
    if (sig == SIGWINCH) {
        resize_flag = 1;
    }
}

static void handle_input(AppState *state, int ch)
{
    Panel *active;
    Panel *inactive;
    Tab *tab;
    char dst[MAX_PATH];
    char src[MAX_PATH];
    char new_path[MAX_PATH];
    char full_path[MAX_PATH];
    
    if (state->left.tab_count == 0 || state->right.tab_count == 0) return;
    
    active = state->active_panel == 0 ? &state->left : &state->right;
    inactive = state->active_panel == 0 ? &state->right : &state->left;
    tab = active->tabs[active->active_tab];
    
    switch (ch) {
        case KEY_UP:
            if (tab->cursor_pos > 0) {
                tab->cursor_pos--;
                if (tab->cursor_pos < tab->scroll_offset) {
                    tab->scroll_offset = tab->cursor_pos;
                }
            }
            break;
            
        case KEY_DOWN:
            if (tab->cursor_pos < tab->file_count - 1) {
                tab->cursor_pos++;
                if (tab->cursor_pos >= tab->scroll_offset + active->height - 2) {
                    tab->scroll_offset = tab->cursor_pos - active->height + 3;
                }
            }
            break;
            
        case KEY_LEFT:
            go_to_parent(active);
            break;
            
        case KEY_RIGHT:
        case '\n':
            if (tab->file_count > 0 && tab->cursor_pos < tab->file_count) {
                FileEntry *entry = &tab->files[tab->cursor_pos];
                if (entry->type == FILE_TYPE_DIR) {
                    snprintf(new_path, sizeof(new_path), "%s/%s", tab->path, entry->name);
                    change_directory(state, active, new_path);
                } else if (entry->type == FILE_TYPE_EXEC) {
                    snprintf(full_path, sizeof(full_path), "%s/%s", tab->path, entry->name);
                    execute_file(full_path);
                }
            }
            break;
            
        case '\t':
            state->active_panel = !state->active_panel;
            break;
            
        case KEY_F(5):
            if (tab->file_count > 0 && tab->cursor_pos < tab->file_count) {
                snprintf(dst, sizeof(dst), "%s/%s",
                         inactive->tabs[inactive->active_tab]->path,
                         tab->files[tab->cursor_pos].name);
                draw_input_line("Copy to: ", dst, sizeof(dst));
                if (strlen(dst) > 0) {
                    snprintf(src, sizeof(src), "%s/%s", tab->path,
                             tab->files[tab->cursor_pos].name);
                    copy_file(src, dst);
                    refresh_panels(state);
                }
            }
            break;
            
        case KEY_F(6):
            if (tab->file_count > 0 && tab->cursor_pos < tab->file_count) {
                snprintf(dst, sizeof(dst), "%s/%s",
                         inactive->tabs[inactive->active_tab]->path,
                         tab->files[tab->cursor_pos].name);
                draw_input_line("Move to: ", dst, sizeof(dst));
                if (strlen(dst) > 0) {
                    snprintf(src, sizeof(src), "%s/%s", tab->path,
                             tab->files[tab->cursor_pos].name);
                    move_file(src, dst);
                    refresh_panels(state);
                }
            }
            break;
            
        case KEY_F(8):
            if (tab->file_count > 0 && tab->cursor_pos < tab->file_count) {
                if (show_dialog("Confirm", "Delete? y/n") == 'y') {
                    snprintf(full_path, sizeof(full_path), "%s/%s",
                             tab->path, tab->files[tab->cursor_pos].name);
                    if (tab->files[tab->cursor_pos].type == FILE_TYPE_DIR) {
                        delete_directory(full_path);
                    } else {
                        delete_file(full_path);
                    }
                    refresh_panels(state);
                }
            }
            break;
            
        case KEY_F(9):
            {
                char hidden[10];
                snprintf(hidden, sizeof(hidden), "%s", state->show_hidden ? "yes" : "no");
                draw_input_line("Show hidden files (yes/no): ", hidden, sizeof(hidden));
                if (strcmp(hidden, "yes") == 0) {
                    state->show_hidden = 1;
                } else if (strcmp(hidden, "no") == 0) {
                    state->show_hidden = 0;
                }
                refresh_panels(state);
            }
            break;
            
        case KEY_F(10):
        case 'q':
            state->running = 0;
            break;
            
        case KEY_HOME:
            change_directory(state, active, getenv("HOME"));
            break;
            
        default:
            break;
    }
}

static void resize_windows(AppState *state)
{
    int width, height;
    struct winsize ws;
    
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws);
    height = ws.ws_row;
    width = ws.ws_col;
    
    if (height < 5 || width < 40) return;
    
    if (state->left.win) delwin(state->left.win);
    if (state->left.tab_win) delwin(state->left.tab_win);
    if (state->right.win) delwin(state->right.win);
    if (state->right.tab_win) delwin(state->right.tab_win);
    
    state->left.width = width / 2;
    state->left.height = height - 3;
    state->right.width = width / 2;
    state->right.height = height - 3;
    
    state->left.win = newwin(state->left.height, state->left.width, 1, 0);
    state->left.tab_win = newwin(1, state->left.width, 0, 0);
    state->right.win = newwin(state->right.height, state->right.width, 1, state->left.width);
    state->right.tab_win = newwin(1, state->right.width, 0, state->left.width);
    
    refresh_panels(state);
}

int main(int argc, char *argv[])
{
    AppState state;
    int ch;
    
    (void)argc;
    (void)argv;
    
    memset(&state, 0, sizeof(AppState));
    
    signal(SIGWINCH, handle_signal);
    
    init_ncurses();
    load_state(&state);
    init_panels(&state);
    init_default_tabs(&state);
    
    state.active_panel = 0;
    state.running = 1;
    state.copy_dialog_active = 0;
    memset(state.copy_options, 0, sizeof(state.copy_options));
    
    clear();
    refresh();
    
    draw_all(&state);
    
    while (state.running) {
    if (resize_flag) {
        resize_flag = 0;
        endwin();
        refresh();
        clear();
        resize_windows(&state);
    }
    
    draw_all(&state);
    doupdate();
    ch = getch();
    handle_input(&state, ch);
}
    
    save_state(&state);
    cleanup(&state);
    
    return 0;
}