#include "navigation.h"

static FileType get_file_type(mode_t mode)
{
    if (S_ISDIR(mode)) return FILE_TYPE_DIR;
    if (S_ISLNK(mode)) return FILE_TYPE_LINK;
    if (mode & (S_IXUSR | S_IXGRP | S_IXOTH)) return FILE_TYPE_EXEC;
    if (S_ISREG(mode)) return FILE_TYPE_REG;
    return FILE_TYPE_UNKNOWN;
}

static int compare_by_name(const void *a, const void *b)
{
    return strcmp(((FileEntry*)a)->name, ((FileEntry*)b)->name);
}

static int compare_by_size(const void *a, const void *b)
{
    off_t diff = ((FileEntry*)a)->size - ((FileEntry*)b)->size;
    if (diff < 0) return -1;
    if (diff > 0) return 1;
    return 0;
}

static int compare_by_date(const void *a, const void *b)
{
    time_t diff = ((FileEntry*)a)->mtime - ((FileEntry*)b)->mtime;
    if (diff < 0) return -1;
    if (diff > 0) return 1;
    return 0;
}

void sort_files(FileEntry *files, int count, const char *sort_by)
{
    if (strcmp(sort_by, "size") == 0) {
        qsort(files, count, sizeof(FileEntry), compare_by_size);
    } else if (strcmp(sort_by, "date") == 0) {
        qsort(files, count, sizeof(FileEntry), compare_by_date);
    } else {
        qsort(files, count, sizeof(FileEntry), compare_by_name);
        if (strcmp(sort_by, "name") != 0) {
            strcpy((char*)sort_by, "name");
        }
    }
}

static void expand_file_array(FileEntry **files, int *capacity)
{
    if (*capacity == 0) {
        *capacity = 64;
        *files = (FileEntry*)malloc(*capacity * sizeof(FileEntry));
    } else {
        *capacity *= 2;
        *files = (FileEntry*)realloc(*files, *capacity * sizeof(FileEntry));
    }
}

int load_directory(Tab *tab, const char *path, int show_hidden)
{
    DIR *dir;
    struct dirent *entry;
    struct stat st;
    char full_path[MAX_PATH];
    
    dir = opendir(path);
    if (!dir) return -1;
    
    if (tab->files) {
        free_files(tab->files, tab->file_count);
        tab->files = NULL;
        tab->file_count = 0;
        tab->capacity = 0;
    }
    
    while ((entry = readdir(dir)) != NULL) {
        if (!show_hidden && entry->d_name[0] == '.') {
            if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0) {
                continue;
            }
        }
        
        snprintf(full_path, sizeof(full_path), "%s/%s", path, entry->d_name);
        
        if (lstat(full_path, &st) != 0) continue;
        
        if (tab->file_count >= tab->capacity) {
            expand_file_array(&tab->files, &tab->capacity);
            if (!tab->files) {
                closedir(dir);
                return -1;
            }
        }
        
        strncpy(tab->files[tab->file_count].name, entry->d_name, MAX_NAME - 1);
        tab->files[tab->file_count].name[MAX_NAME - 1] = '\0';
        tab->files[tab->file_count].mtime = st.st_mtime;
        tab->files[tab->file_count].mode = st.st_mode;
        tab->files[tab->file_count].type = get_file_type(st.st_mode);
        
        if (S_ISDIR(st.st_mode)) {
            tab->files[tab->file_count].size = 0;
        } else {
            tab->files[tab->file_count].size = st.st_size;
        }
        
        tab->file_count++;
    }
    
    closedir(dir);
    
    sort_files(tab->files, tab->file_count, "name");
    
    strncpy(tab->path, path, MAX_PATH - 1);
    tab->path[MAX_PATH - 1] = '\0';
    tab->cursor_pos = 0;
    tab->scroll_offset = 0;
    
    return 0;
}

int change_directory(AppState *state, Panel *panel, const char *path)
{
    char resolved_path[MAX_PATH];
    Tab *tab = panel->tabs[panel->active_tab];
    
    (void)state;
    
    if (path[0] == '/') {
        strncpy(resolved_path, path, MAX_PATH - 1);
    } else if (path[0] == '~') {
        const char *home = getenv("HOME");
        if (home) {
            snprintf(resolved_path, sizeof(resolved_path), "%s%s", home, path + 1);
        } else {
            strncpy(resolved_path, path, MAX_PATH - 1);
        }
    } else {
        snprintf(resolved_path, sizeof(resolved_path), "%s/%s", tab->path, path);
    }
    resolved_path[MAX_PATH - 1] = '\0';
    
    if (load_directory(tab, resolved_path, state->show_hidden) == 0) {
        return 0;
    }
    
    return -1;
}

int go_to_parent(Panel *panel)
{
    Tab *tab = panel->tabs[panel->active_tab];
    char *last_slash;
    
    if (strcmp(tab->path, "/") == 0) {
        return -1;
    }
    
    last_slash = strrchr(tab->path, '/');
    if (last_slash == tab->path) {
        strcpy(tab->path, "/");
    } else if (last_slash) {
        *last_slash = '\0';
    }
    
    if (load_directory(tab, tab->path, 0) != 0) {
        return -1;
    }
    
    return 0;
}

void free_files(FileEntry *files, int count)
{
    (void)count;
    free(files);
}

const char *get_file_type_char(FileType type)
{
    switch (type) {
        case FILE_TYPE_DIR: return "/";
        case FILE_TYPE_LINK: return "@";
        case FILE_TYPE_EXEC: return "*";
        default: return " ";
    }
}

void get_file_size_str(off_t size, char *buf, size_t buf_size)
{
    if (size < 1024) {
        snprintf(buf, buf_size, "%ld B", (long)size);
    } else if (size < 1024 * 1024) {
        snprintf(buf, buf_size, "%.1f KB", (double)size / 1024.0);
    } else if (size < 1024 * 1024 * 1024) {
        snprintf(buf, buf_size, "%.1f MB", (double)size / (1024.0 * 1024.0));
    } else {
        snprintf(buf, buf_size, "%.1f GB", (double)size / (1024.0 * 1024.0 * 1024.0));
    }
}