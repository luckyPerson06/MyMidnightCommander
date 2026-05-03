#ifndef MYFM_H
#define MYFM_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <errno.h>
#include <time.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <ncurses.h>
#include <libconfig.h>

#define MAX_PATH 4096
#define BUFFER_SIZE 4096
#define MAX_NAME 256

typedef enum {
    FILE_TYPE_DIR,
    FILE_TYPE_REG,
    FILE_TYPE_EXEC,
    FILE_TYPE_LINK,
    FILE_TYPE_UNKNOWN
} FileType;

typedef struct {
    char name[MAX_NAME];
    off_t size;
    time_t mtime;
    mode_t mode;
    FileType type;
} FileEntry;

typedef struct {
    char path[MAX_PATH];
    int cursor_pos;
    int scroll_offset;
    FileEntry *files;
    int file_count;
    int capacity;
} Tab;

typedef struct {
    Tab **tabs;
    int tab_count;
    int active_tab;
    WINDOW *win;
    WINDOW *tab_win;
    int x;
    int y;
    int width;
    int height;
} Panel;

typedef struct {
    Panel left;
    Panel right;
    int active_panel;
    int copy_dialog_active;
    char copy_source[MAX_PATH];
    char copy_target[MAX_PATH];
    char copy_filename[MAX_NAME];
    int copy_options[4];
    int running;
    int show_hidden;
    char sort_by[16];
    char left_path[MAX_PATH];
    char right_path[MAX_PATH];
} AppState;

extern void asm_copy(char *src, char *dst, int count);

#endif