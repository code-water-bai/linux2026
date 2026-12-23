/* 实验三 (2)：显示当前目录下的所有文件名
 * 用法：./listdir [directory]   省略参数时默认当前目录 "."
 * 说明：标准 C 库没有目录操作接口，目录遍历使用 POSIX 的 <dirent.h>。
 *       d_type 在少数文件系统上为 DT_UNKNOWN，此时用 lstat() 兜底判断类型。
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>

static const char *type_name(const char *path, const struct dirent *ent)
{
    struct stat st;
    char full[4096];

    switch (ent->d_type) {
    case DT_DIR: return "directory";
    case DT_REG: return "regular file";
    case DT_LNK: return "symlink";
    default:     break;
    }

    /* d_type 不可用时（DT_UNKNOWN 等），回退到 lstat */
    if (snprintf(full, sizeof(full), "%s/%s", path, ent->d_name) >= (int)sizeof(full))
        return "other";
    if (lstat(full, &st) != 0)
        return "unknown";
    if (S_ISDIR(st.st_mode))  return "directory";
    if (S_ISREG(st.st_mode))  return "regular file";
    if (S_ISLNK(st.st_mode))  return "symlink";
    return "other";
}

int main(int argc, char *argv[])
{
    const char *path = (argc > 1) ? argv[1] : ".";
    DIR *dir;
    struct dirent *ent;
    int count = 0;

    dir = opendir(path);
    if (dir == NULL) {
        perror("opendir");
        return EXIT_FAILURE;
    }

    printf("Directory listing of \"%s\":\n", path);
    printf("%-4s %-34s %s\n", "No.", "Name", "Type");
    printf("---------------------------------------------------------------\n");

    while ((ent = readdir(dir)) != NULL) {
        /* 跳过 . 与 .. 两个特殊条目，只列出实际文件名 */
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0)
            continue;
        printf("%-4d %-34s %s\n", ++count, ent->d_name, type_name(path, ent));
    }

    if (closedir(dir) != 0) {
        perror("closedir");
        return EXIT_FAILURE;
    }

    printf("---------------------------------------------------------------\n");
    printf("Total: %d entries\n", count);
    return EXIT_SUCCESS;
}
