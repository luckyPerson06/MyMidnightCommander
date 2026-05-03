#ifndef FILE_OPS_H
#define FILE_OPS_H

#include "myfm.h"

void copy_progress_callback(const char *filename, off_t copied, off_t total);
int copy_file(const char *src, const char *dst);
int copy_directory(const char *src, const char *dst);
int move_file(const char *src, const char *dst);
int delete_file(const char *path);
int delete_directory(const char *path);
int create_hardlink(const char *target, const char *link);
int create_symlink(const char *target, const char *link);
int execute_file(const char *path);

#endif