/* 实验三 (1)：采用标准 I/O 库显示文本文件的内容
 * 用法：./showfile <text-file>
 * 说明：只使用 <stdio.h> 提供的 fopen / fgets / fputs / fclose 等标准 I/O 函数。
 */
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    FILE *fp;
    char buf[1024];

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <text-file>\n", argv[0]);
        return EXIT_FAILURE;
    }

    fp = fopen(argv[1], "r");
    if (fp == NULL) {
        perror("fopen");
        return EXIT_FAILURE;
    }

    /* 逐行读取并写到标准输出，直到 EOF */
    while (fgets(buf, sizeof(buf), fp) != NULL) {
        fputs(buf, stdout);
    }

    /* 区分「正常读到 EOF」和「读取过程中出错」 */
    if (ferror(fp)) {
        perror("fgets");
        fclose(fp);
        return EXIT_FAILURE;
    }

    fclose(fp);
    return EXIT_SUCCESS;
}
