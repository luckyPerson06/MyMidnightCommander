#include "file_ops.h"
#include "interface.h"

static int copy_file_impl(const char *src, const char *dst)
{
    int src_fd, dst_fd;
    char buf[BUFFER_SIZE];
    ssize_t bytes;
    int result = 0;
    
    src_fd = open(src, O_RDONLY);
    if (src_fd < 0) {
        show_error("Cannot open source file");
        return -1;
    }
    
    dst_fd = open(dst, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (dst_fd < 0) {
        show_error("Cannot create destination file");
        close(src_fd);
        return -1;
    }
    
    while ((bytes = read(src_fd, buf, BUFFER_SIZE)) > 0) {
        asm_copy(buf, buf, bytes);
        if (write(dst_fd, buf, bytes) != bytes) {
            show_error("Write error");
            result = -1;
            break;
        }
    }
    
    close(src_fd);
    close(dst_fd);
    return result;
}

static int copy_directory_impl(const char *src, const char *dst)
{
    DIR *dir;
    struct dirent *entry;
    struct stat st;
    char src_path[MAX_PATH];
    char dst_path[MAX_PATH];
    int result = 0;
    
    if (mkdir(dst, 0755) != 0 && errno != EEXIST) {
        show_error("Cannot create directory");
        return -1;
    }
    
    dir = opendir(src);
    if (!dir) {
        show_error("Cannot open source directory");
        return -1;
    }
    
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        snprintf(src_path, sizeof(src_path), "%s/%s", src, entry->d_name);
        snprintf(dst_path, sizeof(dst_path), "%s/%s", dst, entry->d_name);
        
        if (lstat(src_path, &st) != 0) continue;
        
        if (S_ISDIR(st.st_mode)) {
            copy_directory_impl(src_path, dst_path);
        } else {
            copy_file_impl(src_path, dst_path);
        }
    }
    
    closedir(dir);
    return result;
}

int copy_file(const char *src, const char *dst)
{
    struct stat st;
    
    if (stat(src, &st) != 0) {
        show_error("Source does not exist");
        return -1;
    }
    
    if (S_ISDIR(st.st_mode)) {
        return copy_directory_impl(src, dst);
    } else {
        return copy_file_impl(src, dst);
    }
}

int copy_directory(const char *src, const char *dst)
{
    return copy_directory_impl(src, dst);
}

int move_file(const char *src, const char *dst)
{
    if (rename(src, dst) == 0) {
        return 0;
    }
    
    if (copy_file(src, dst) == 0) {
        if (S_ISDIR(src[0] ? 0 : 0)) {
            delete_directory(src);
        } else {
            delete_file(src);
        }
        return 0;
    }
    
    show_error("Move failed");
    return -1;
}

int delete_file(const char *path)
{
    if (unlink(path) != 0) {
        show_error("Cannot delete file");
        return -1;
    }
    return 0;
}

int delete_directory(const char *path)
{
    DIR *dir;
    struct dirent *entry;
    struct stat st;
    char full_path[MAX_PATH];
    
    dir = opendir(path);
    if (!dir) {
        show_error("Cannot open directory");
        return -1;
    }
    
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        snprintf(full_path, sizeof(full_path), "%s/%s", path, entry->d_name);
        
        if (lstat(full_path, &st) != 0) continue;
        
        if (S_ISDIR(st.st_mode)) {
            delete_directory(full_path);
        } else {
            delete_file(full_path);
        }
    }
    
    closedir(dir);
    
    if (rmdir(path) != 0) {
        show_error("Cannot remove directory");
        return -1;
    }
    
    return 0;
}

int create_hardlink(const char *target, const char *linkname)
{
    struct stat st;
    
    if (stat(target, &st) != 0) {
        show_error("Target does not exist");
        return -1;
    }
    
    if (S_ISDIR(st.st_mode)) {
        show_error("Cannot create hard link to directory");
        return -1;
    }
    
    if (link(target, linkname) != 0) {
        show_error("Cannot create hard link");
        return -1;
    }
    
    return 0;
}

int create_symlink(const char *target, const char *linkname)
{
    if (symlink(target, linkname) != 0) {
        show_error("Cannot create symbolic link");
        return -1;
    }
    return 0;
}

int execute_file(const char *path)
{
    pid_t pid;
    int status;
    char *argv[2];
    char *envp[] = { "TERM=xterm-256color", NULL };
    
    pid = fork();
    if (pid == 0) {
        endwin();
        argv[0] = (char*)path;
        argv[1] = NULL;
        execve(path, argv, envp);
        exit(1);
    } else if (pid > 0) {
        waitpid(pid, &status, 0);
        refresh();
        return 0;
    }
    
    show_error("Cannot execute file");
    return -1;
}