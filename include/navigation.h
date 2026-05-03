#ifndef NAVIGATION_H
#define NAVIGATION_H

#include "myfm.h"

int load_directory(Tab *tab, const char *path, int show_hidden);
int change_directory(AppState *state, Panel *panel, const char *path);
int go_to_parent(Panel *panel);
void sort_files(FileEntry *files, int count, const char *sort_by);
void free_files(FileEntry *files, int count);
const char *get_file_type_char(FileType type);
void get_file_size_str(off_t size, char *buf, size_t buf_size);

#endif