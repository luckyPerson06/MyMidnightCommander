#include "interface.h"
#include "navigation.h"

static int get_color_for_file(FileType type)
{
    switch (type) {
        case FILE_TYPE_DIR: return 1;
        case FILE_TYPE_EXEC: return 3;
        case FILE_TYPE_LINK: return 4;
        default: return 2;
    }
}

void format_time(time_t t, char *buf, size_t buf_size)
{
    struct tm *tm_info;
    time_t now;
    struct tm *now_info;
    char temp[20];
    
    if (t == 0) {
        snprintf(buf, buf_size, "%-20s", "");
        return;
    }
    
    now = time(NULL);
    tm_info = localtime(&t);
    now_info = localtime(&now);
    
    if (tm_info->tm_year == now_info->tm_year) {
        strftime(temp, sizeof(temp), "%b %d %H:%M", tm_info);
        snprintf(buf, buf_size, "%-20s", temp);
    } else {
        strftime(temp, sizeof(temp), "%b %d %Y", tm_info);
        snprintf(buf, buf_size, "%-20s", temp);
    }
}

void format_size(off_t size, char *buf, size_t buf_size)
{
    if (size == 0) {
        snprintf(buf, buf_size, "%-8s", "-DIR");
    } else if (size < 1024) {
        snprintf(buf, buf_size, "%-8ld", (long)size);
    } else if (size < 1024 * 1024) {
        snprintf(buf, buf_size, "%-8.1fK", (double)size / 1024.0);
    } else if (size < 1024 * 1024 * 1024) {
        snprintf(buf, buf_size, "%-8.1fM", (double)size / (1024.0 * 1024.0));
    } else {
        snprintf(buf, buf_size, "%-8.2fG", (double)size / (1024.0 * 1024.0 * 1024.0));
    }
}

void draw_panel_header(Panel *panel, const char *title)
{
    char header[MAX_PATH + 20];
    int max_len;
    
    snprintf(header, sizeof(header), " %s ", title);
    max_len = panel->width - 1;
    if ((int)strlen(header) > max_len) {
        header[max_len] = '\0';
    }
    
    wattron(panel->win, A_REVERSE);
    mvwprintw(panel->win, 0, 0, "%-*s", panel->width, header);
    wattroff(panel->win, A_REVERSE);
}

void draw_panel_content(Panel *panel)
{
    Tab *tab;
    char size_str[16];
    char time_str[25];
    int line = 2;
    int name_width;
    int size_width = 10;
    int time_width = 20;
    
    if (!panel->win || panel->tab_count == 0) return;
    
    name_width = panel->width - size_width - time_width - 5;
    if (name_width < 20) name_width = 20;
    
    tab = panel->tabs[panel->active_tab];
    
    for (int i = 1; i < panel->height - 1; i++) {
        mvwprintw(panel->win, i, 0, "%-*s", panel->width, " ");
    }
    
    draw_panel_header(panel, tab->path);
    
    wattron(panel->win, A_REVERSE);
    mvwprintw(panel->win, 1, 1, "%-*s | %-*s | %-*s", 
              name_width, "Name", 
              size_width, "Size", 
              time_width, "Modify time");
    wattroff(panel->win, A_REVERSE);
    
    mvwprintw(panel->win, 1, name_width + 3, "|");
    mvwprintw(panel->win, 1, name_width + size_width + 5, "|");
    
    if (tab->file_count == 0) {
        mvwprintw(panel->win, 2, 2, "(empty)");
    }
    
    for (int i = tab->scroll_offset; i < tab->file_count && line < panel->height - 1; i++) {
        FileEntry *entry = &tab->files[i];
        int color = get_color_for_file(entry->type);
        const char *prefix = "";
        char display_name[MAX_NAME + 3];
        int max_name_len = name_width - 2;
        struct stat st;
        char full_path[MAX_PATH];
        
        if (entry->type == FILE_TYPE_DIR) {
            prefix = "/";
        } else if (entry->type == FILE_TYPE_LINK) {
            prefix = "@";
        } else if (entry->type == FILE_TYPE_EXEC) {
            prefix = "*";
        }
        
        snprintf(full_path, sizeof(full_path), "%s/%s", tab->path, entry->name);
        
        if (stat(full_path, &st) == 0) {
            format_time(st.st_mtime, time_str, sizeof(time_str));
            format_size(st.st_size, size_str, sizeof(size_str));
        } else {
            format_time(entry->mtime, time_str, sizeof(time_str));
            format_size(entry->size, size_str, sizeof(size_str));
        }
        
        snprintf(display_name, sizeof(display_name), "%s%s", prefix, entry->name);
        
        if ((int)strlen(display_name) > max_name_len) {
            display_name[max_name_len - 3] = '.';
            display_name[max_name_len - 2] = '.';
            display_name[max_name_len - 1] = '.';
            display_name[max_name_len] = '\0';
        }
        
        wattron(panel->win, COLOR_PAIR(color));
        
        if (i == tab->cursor_pos) {
            wattron(panel->win, A_REVERSE);
        }
        
        mvwprintw(panel->win, line, 1, "%-*s | %-*s | %s", 
                  name_width, display_name, 
                  size_width, size_str, 
                  time_str);
        
        if (i == tab->cursor_pos) {
            wattroff(panel->win, A_REVERSE);
        }
        
        wattroff(panel->win, COLOR_PAIR(color));
        line++;
    }
    
    box(panel->win, 0, 0);
    wrefresh(panel->win);
}

void draw_status_bar(AppState *state)
{
    Panel *active = state->active_panel == 0 ? &state->left : &state->right;
    Tab *tab = NULL;
    FileEntry *current = NULL;
    char info[512];
    char space_str[64];
    struct statvfs vfs;
    
    if (active->tab_count > 0) {
        tab = active->tabs[active->active_tab];
        if (tab && tab->cursor_pos >= 0 && tab->cursor_pos < tab->file_count) {
            current = &tab->files[tab->cursor_pos];
        }
    }
    
    attron(A_REVERSE);
    mvhline(LINES - 2, 0, ' ', COLS);
    
    if (current) {
        char size_str[16];
        char time_str[25];
        char full_path[MAX_PATH];
        struct stat st;
        
        snprintf(full_path, sizeof(full_path), "%s/%s", tab->path, current->name);
        
        if (stat(full_path, &st) == 0) {
            format_time(st.st_mtime, time_str, sizeof(time_str));
            format_size(st.st_size, size_str, sizeof(size_str));
        } else {
            format_time(current->mtime, time_str, sizeof(time_str));
            format_size(current->size, size_str, sizeof(size_str));
        }
        
        snprintf(info, sizeof(info), " %s %s %s", current->name, size_str, time_str);
        mvprintw(LINES - 2, 1, "%s", info);
    } else if (tab) {
        char short_path[80];
        int max_len = COLS - 50;
        snprintf(short_path, sizeof(short_path), " %s", tab->path);
        if ((int)strlen(short_path) > max_len && max_len > 10) {
            short_path[max_len - 3] = '.';
            short_path[max_len - 2] = '.';
            short_path[max_len - 1] = '.';
            short_path[max_len] = '\0';
        }
        mvprintw(LINES - 2, 1, "%s", short_path);
    } else {
        mvprintw(LINES - 2, 1, " No files");
    }
    
    if (tab && statvfs(tab->path, &vfs) == 0) {
        unsigned long long total = vfs.f_blocks * vfs.f_frsize;
        unsigned long long free = vfs.f_bavail * vfs.f_frsize;
        unsigned long long used = total - free;
        int percent = (total > 0) ? (int)(used * 100 / total) : 0;
        snprintf(space_str, sizeof(space_str), "%lluG/%lluG (%d%%)",
                 used / (1024*1024*1024), total / (1024*1024*1024), percent);
        mvprintw(LINES - 2, COLS - 25, "%s", space_str);
    }
    
    attroff(A_REVERSE);
    refresh();
}

void draw_copy_dialog(AppState *state)
{
    int height = 12;
    int width = 65;
    int y = (LINES - height) / 2;
    int x = (COLS - width) / 2;
    int line = 0;
    WINDOW *win;
    
    if (!state->copy_dialog_active) return;
    
    win = newwin(height, width, y, x);
    box(win, 0, 0);
    
    line++;
    wattron(win, A_BOLD);
    mvwprintw(win, line, 2, "Copy file \"%s\" with source mask:", state->copy_filename);
    wattroff(win, A_BOLD);
    
    line += 2;
    mvwprintw(win, line, 4, "[%c] Using shell patterns", state->copy_options[0] ? 'X' : ' ');
    
    line += 2;
    mvwprintw(win, line, 2, "to:");
    line++;
    mvwprintw(win, line, 4, "%s", state->copy_target);
    
    line += 2;
    mvwprintw(win, line, 4, "[%c] Follow link", state->copy_options[1] ? 'X' : ' ');
    line++;
    mvwprintw(win, line, 4, "[%c] Preserve attributes", state->copy_options[2] ? 'X' : ' ');
    line++;
    mvwprintw(win, line, 4, "[%c] Stable symlinks", state->copy_options[3] ? 'X' : ' ');
    
    line += 2;
    mvwprintw(win, line, 17, "[< OK >] [ Background ] [ Cancel ]");
    
    wrefresh(win);
    delwin(win);
}

void draw_all(AppState *state)
{
    if (state->left.tab_count > 0) {
        draw_panel_content(&state->left);
    }
    if (state->right.tab_count > 0) {
        draw_panel_content(&state->right);
    }
    draw_status_bar(state);
    
    if (state->copy_dialog_active) {
        draw_copy_dialog(state);
    }
    
    refresh();
}

void draw_input_line(const char *prompt, char *buffer, int size)
{
    int y = LINES - 1;
    
    attron(A_REVERSE);
    mvhline(y, 0, ' ', COLS);
    mvprintw(y, 0, "%s", prompt);
    attroff(A_REVERSE);
    
    echo();
    curs_set(1);
    getnstr(buffer, size - 1);
    curs_set(0);
    noecho();
    
    mvhline(y, 0, ' ', COLS);
    refresh();
}

int show_dialog(const char *title, const char *text)
{
    int height = 5;
    int width = strlen(text) + 15;
    int y = (LINES - height) / 2;
    int x = (COLS - width) / 2;
    int ch;
    
    (void)title;
    
    WINDOW *win = newwin(height, width, y, x);
    box(win, 0, 0);
    mvwprintw(win, 1, 2, "%s", text);
    mvwprintw(win, 3, (width - 15) / 2, "[< OK >] [ Cancel ]");
    wrefresh(win);
    
    ch = getch();
    delwin(win);
    refresh();
    
    return ch;
}

void show_message(const char *msg)
{
    int y = LINES - 1;
    
    attron(A_REVERSE);
    mvhline(y, 0, ' ', COLS);
    mvprintw(y, 0, " %s ", msg);
    attroff(A_REVERSE);
    refresh();
    napms(1000);
    mvhline(y, 0, ' ', COLS);
}

void show_error(const char *msg)
{
    int y = LINES - 1;
    
    attron(A_REVERSE | COLOR_PAIR(5));
    mvhline(y, 0, ' ', COLS);
    mvprintw(y, 0, " ERROR: %s ", msg);
    attroff(A_REVERSE | COLOR_PAIR(5));
    refresh();
    napms(1500);
    mvhline(y, 0, ' ', COLS);
}

void refresh_panels(AppState *state)
{
    if (state->left.tab_count > 0) {
        load_directory(state->left.tabs[state->left.active_tab],
                       state->left.tabs[state->left.active_tab]->path,
                       state->show_hidden);
    }
    if (state->right.tab_count > 0) {
        load_directory(state->right.tabs[state->right.active_tab],
                       state->right.tabs[state->right.active_tab]->path,
                       state->show_hidden);
    }
}