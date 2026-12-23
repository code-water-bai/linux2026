/* 实验三 (3)：改变当前进程的工作目录
 * 用法：./chdir_demo <target-directory>
 * 说明：用 getcwd() 打印改变前后的 cwd，用 chdir() 改变本进程工作目录，
 *       再在新目录下创建文件，证明 cwd 确实已改变。
 *       注意：cwd 是进程私有属性，本程序结束后父 shell 的 cwd 不受影响。
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <limits.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

int main(int argc, char *argv[])
{
    char cwd[PATH_MAX];
    const char *target;
    FILE *fp;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <target-directory>\n", argv[0]);
        return EXIT_FAILURE;
    }
    target = argv[1];

    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        perror("getcwd (before)");
        return EXIT_FAILURE;
    }
    printf("Before chdir(): cwd = %s\n", cwd);

    /* 改变当前进程的工作目录 */
    if (chdir(target) != 0) {
        fprintf(stderr, "chdir(\"%s\") failed: %s\n", target, strerror(errno));
        return EXIT_FAILURE;
    }

    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        perror("getcwd (after)");
        return EXIT_FAILURE;
    }
    printf("After  chdir(): cwd = %s\n", cwd);

    /* 相对路径 "chdir_proof.txt" 会落在新的工作目录下 */
    fp = fopen("chdir_proof.txt", "w");
    if (fp == NULL) {
        perror("fopen (in new cwd)");
        return EXIT_FAILURE;
    }
    fputs("This file was created in the new working directory.\n", fp);
    fclose(fp);
    printf("Created \"chdir_proof.txt\" in the new cwd.\n");

    return EXIT_SUCCESS;
}
