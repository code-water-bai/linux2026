# Linux 实验报告（实验三：C 程序设计实验）

**学号：** B24040509　　**姓名：** 白耀文  
**课程：** GNU/Linux 操作系统　　**实验日期：** 2026-12-09  
**环境：** VMware Ubuntu 虚拟机（Ubuntu 25.10，内核 6.17.0-41，IP 192.168.85.128），物理机通过 SSH（PuTTY / Xshell）远程连接操作  
**工具链：** gcc 15.2.0、GNU Make 4.4.1

---

## 实验目的

进一步巩固 C 程序设计语言基本语法，加深对所学知识的理解；同时掌握用 `make` 管理「编译 → 链接」两步流程，理解 `.o` 中间文件的作用与清理方法。

## 实验要求

1. 编写一 C 程序，采用标准 I/O 库显示文本文件的内容。该程序的编译和链接用 `make` 工具实现，要求**先产生 `.o` 文件，再产生可执行文件**，并且 makefile 中具备**删除中间文件（`.o`）**的功能。
2. 编写一 C 程序，显示当前目录下的所有文件名。编译链接要求同上。
3. 编写一个 C 程序，改变当前进程的工作目录。编译链接要求同上。

## 实验目录结构

三道题各自独立成一个子目录，每道题都有自己的源文件与 Makefile，便于分别演示 `make` 的两步构建和 `clean`：

```
~/exp3_c/
├── 01_showfile/   showfile.c    Makefile    → showfile
├── 02_listdir/    listdir.c     Makefile    → listdir
└── 03_chdir/      chdir_demo.c  Makefile    → chdir_demo
```

> 说明：三份 Makefile 结构完全一致，只有 `TARGET` / `OBJS` / 源文件名不同，因此三者可以互相印证；第 (4) 节用 `showfile` 演示 make 的依赖行为。

---

## 一、第 (1) 题：采用标准 I/O 库显示文本文件内容

### 1.1 设计思路

- 用 `<stdio.h>` 的 `fopen()` 以只读方式打开文件，`fgets()` 逐行读入缓冲区，`fputs()` 写到标准输出，`fclose()` 关闭——全程只用**标准 I/O 库**，不调用 `open/read/write` 等系统调用。
- 用 `ferror(fp)` 区分「正常读到 EOF」和「读取过程中出错」：如果只判断 `fgets()` 返回 NULL，两者会被混为一谈。
- 命令行参数给出文件名；文件打不开时用 `perror()` 输出具体原因（如 `No such file or directory`），而不是直接崩溃。

**为什么逐行而不是一次性读入整个文件？** `fgets()` + 固定缓冲区使内存占用与文件大小无关，可以正确显示任意大的文本文件；若用 `fread()` 一次性读入，就必须先 `fseek/ftell` 求长度再分配内存，遇到管道、设备文件还会失效。

### 1.2 源程序 `showfile.c`

```c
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
```

### 1.3 Makefile（先 `.o`，再可执行文件，带 `clean`）

```makefile
# 实验三 (1) 的 Makefile
# 要求：先编译产生 .o 中间文件，再链接产生可执行文件；clean 能删除 .o
CC      = gcc
CFLAGS  = -Wall -Wextra -O2
TARGET  = showfile
OBJS    = showfile.o

all: $(TARGET)

# 链接阶段：由 .o 生成可执行文件
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

# 编译阶段：由 .c 生成 .o（中间文件）
$(OBJS): showfile.c
	$(CC) $(CFLAGS) -c -o $@ $<

# 删除中间文件 .o（可执行文件保留）
clean:
	rm -f $(OBJS)

# 删除中间文件及可执行文件
cleanall: clean
	rm -f $(TARGET)

.PHONY: all clean cleanall
```

**依赖链说明：** `all → $(TARGET) → $(OBJS) → showfile.c`。make 发现 `showfile.o` 不存在或比 `showfile.c` 旧时，先执行 `gcc -c` 生成 `.o`；随后发现目标 `showfile` 需要该 `.o`，再执行 `gcc -o` 链接。这样就把「编译」和「链接」拆成了两条显式规则，满足题目「先产生 .o，再产生可执行文件」的要求。

> 备选方案：也可以把 `showfile` 直接写成 `gcc -o showfile showfile.c`（一步生成），但那样不会留下 `.o`，无法演示中间文件，也无法在多源文件项目中做到「改一个 .c 只重编一个 .o」。所以本实验刻意分两步。
>
> 常见坑：Makefile 的命令行必须以 **Tab** 开头，用空格会得到 `missing separator` 错误；`clean` 用 `rm -f` 而不是 `rm`，避免文件不存在时报错中断。

### 1.4 编译与运行结果

先准备测试文本文件 `sample.txt`，然后：

```bash
$ make cleanall && make
rm -f showfile.o
rm -f showfile
gcc -Wall -Wextra -O2 -c -o showfile.o showfile.c
gcc -Wall -Wextra -O2 -o showfile showfile.o

$ ls -l showfile.o showfile   (intermediate .o exists)
-rwxrwxr-x 1 ubuntu ubuntu 16472 Dec  9 23:10 showfile
-rw-rw-r-- 1 ubuntu ubuntu  2912 Dec  9 23:10 showfile.o

$ ./showfile sample.txt
GNU/Linux Experiment 3
Student: B24040509  Bai Yaowen
This text is displayed by showfile using standard I/O (fopen/fgets/fputs).
Line 4: make builds showfile.o first, then links the executable showfile.

$ ./showfile no_such_file.txt   (error handling)
fopen: No such file or directory

$ make clean                   (delete intermediate .o)
rm -f showfile.o
$ ls -l                      (showfile kept, showfile.o removed)
total 32
-rw-rw-r-- 1 ubuntu ubuntu   598 Dec  9 23:10 Makefile
-rw-rw-r-- 1 ubuntu ubuntu   203 Dec  9 23:10 sample.txt
-rwxrwxr-x 1 ubuntu ubuntu 16472 Dec  9 23:10 showfile
-rw-rw-r-- 1 ubuntu ubuntu   901 Dec  9 23:10 showfile.c
```

![题1 编译、运行与 clean](screenshots/01_exp3_showfile.png)

### 1.5 结果分析

`make` 的输出顺序是先 `gcc -c` 后 `gcc -o`，且 `ls` 证实 `showfile.o` 与 `showfile` 同时存在，说明两步构建生效；`make clean` 后 `.o` 消失而可执行文件仍在，说明 `clean` 确实只删除中间文件（题目要求的正是这一点）。程序输出与 `sample.txt` 原文完全一致，错误处理分支也给出了正确的系统错误说明。编译加了 `-Wall -Wextra` 但没有任何警告。

---

## 二、第 (2) 题：显示当前目录下的所有文件名

### 2.1 设计思路

- **标准 C 库本身没有目录操作接口**，`fopen()` 只能打开普通文件流，不能读目录。因此目录遍历必须使用 POSIX 的 `<dirent.h>`：`opendir()` → `readdir()` → `closedir()`。这是本题与第 (1) 题最本质的区别，也是必须写进报告的一个知识点。
- 默认列出当前目录 `"."`；也允许通过 `argv[1]` 指定其它目录（本实验用 `/etc` 做了第二组验证）。
- `readdir()` 会返回 `.` 和 `..` 两个伪条目，用 `strcmp` 跳过，只列出真正的文件名。
- 用 `d_type` 顺带显示文件类型；考虑到部分文件系统（如某些网络/旧式文件系统）会返回 `DT_UNKNOWN`，此时回退用 `lstat()` + `S_ISDIR/S_ISREG/S_ISLNK` 判断，避免类型显示错误。

### 2.2 源程序 `listdir.c`

```c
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
```

### 2.3 Makefile

与第 (1) 题结构相同，仅替换目标名与源文件名：

```makefile
CC      = gcc
CFLAGS  = -Wall -Wextra -O2
TARGET  = listdir
OBJS    = listdir.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

$(OBJS): listdir.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS)

cleanall: clean
	rm -f $(TARGET)

.PHONY: all clean cleanall
```

### 2.4 编译与运行结果

```bash
$ make cleanall && make
rm -f listdir.o
rm -f listdir
gcc -Wall -Wextra -O2 -c -o listdir.o listdir.c
gcc -Wall -Wextra -O2 -o listdir listdir.o

$ ls -l listdir.o listdir
-rwxrwxr-x 1 ubuntu ubuntu 16472 Dec  9 23:10 listdir
-rw-rw-r-- 1 ubuntu ubuntu  4536 Dec  9 23:10 listdir.o

$ ./listdir                     (default: current directory)
Directory listing of ".":
No.  Name                               Type
---------------------------------------------------------------
1    listdir.o                          regular file
2    listdir                            regular file
3    Makefile                           regular file
4    listdir.c                          regular file
---------------------------------------------------------------
Total: 4 entries

$ ./listdir /etc | head -12     (another directory, first 12 lines)
Directory listing of "/etc":
No.  Name                               Type
---------------------------------------------------------------
1    logrotate.d                        directory
2    gnutls                             directory
3    wgetrc                             regular file
4    gprofng.rc                         regular file
5    protocols                          regular file
6    usb_modeswitch.d                   directory
7    fstab                              regular file
8    sysstat                            directory
9    modules-load.d                     directory

$ make clean && ls -l
rm -f listdir.o
total 28
-rw-rw-r-- 1 ubuntu ubuntu   595 Dec  9 23:10 Makefile
-rwxrwxr-x 1 ubuntu ubuntu 16472 Dec  9 23:10 listdir
-rw-rw-r-- 1 ubuntu ubuntu  2118 Dec  9 23:10 listdir.c
```

![题2 编译、运行与 clean](screenshots/02_exp3_listdir.png)

### 2.5 结果分析

默认参数下列出了当前目录的 4 个文件（含刚生成的 `listdir.o`，证明 `.o` 是真实存在的中间文件），传入 `/etc` 时能正确列出系统目录内容并区分目录与普通文件。跳过了 `.` 和 `..`，统计数与实际条目一致。

> 备选方案：直接 `system("ls -1")` 也能列出文件名，但那是调用外部命令而不是用 C 程序完成，无法体现目录 I/O 的编程接口，也不可移植。因此采用 `opendir/readdir`。

---

## 三、第 (3) 题：改变当前进程的工作目录

### 3.1 设计思路

- 用 `getcwd()` 打印改变前的工作目录，用 `chdir(argv[1])` 改变**当前进程**的工作目录，再用 `getcwd()` 打印改变后的目录，形成前后对比。
- 为了证明 chdir 真的生效，而不是只改了一个字符串变量，程序接着用**相对路径** `fopen("chdir_proof.txt", "w")` 创建文件；相对路径是以进程 cwd 为基准解析的，文件落在 `/tmp` 就证明 cwd 已经改变。
- 失败时用 `strerror(errno)` 给出原因（如目标目录不存在）。

**重要概念：工作目录是进程私有属性。** 子进程（本程序）的 `chdir()` 只影响自己，父 shell 的 cwd 不会变化；这也是为什么在 shell 里执行 `cd` 必须由 shell 自己实现（内建命令），而不能做成一个外部程序。本实验在程序前后各执行一次 `pwd` 来验证这一点。

### 3.2 源程序 `chdir_demo.c`

```c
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
```

### 3.3 Makefile

```makefile
CC      = gcc
CFLAGS  = -Wall -Wextra -O2
TARGET  = chdir_demo
OBJS    = chdir_demo.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

$(OBJS): chdir_demo.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS)

cleanall: clean
	rm -f $(TARGET)

.PHONY: all clean cleanall
```

### 3.4 编译与运行结果

```bash
$ make cleanall && make
rm -f chdir_demo.o
rm -f chdir_demo
gcc -Wall -Wextra -O2 -c -o chdir_demo.o chdir_demo.c
gcc -Wall -Wextra -O2 -o chdir_demo chdir_demo.o

$ ls -l chdir_demo.o chdir_demo
-rwxrwxr-x 1 ubuntu ubuntu 16616 Dec  9 23:10 chdir_demo
-rw-rw-r-- 1 ubuntu ubuntu  4104 Dec  9 23:10 chdir_demo.o

$ pwd                           (parent shell, before)
/home/ubuntu/exp3_c/03_chdir
$ ./chdir_demo /tmp
Before chdir(): cwd = /home/ubuntu/exp3_c/03_chdir
After  chdir(): cwd = /tmp
Created "chdir_proof.txt" in the new cwd.
$ pwd                           (parent shell, after - UNCHANGED)
/home/ubuntu/exp3_c/03_chdir

$ ls -l /tmp/chdir_proof.txt && cat /tmp/chdir_proof.txt
-rw-rw-r-- 1 ubuntu ubuntu 52 Dec  9 23:10 /tmp/chdir_proof.txt
This file was created in the new working directory.

$ ./chdir_demo /no/such/dir       (error handling)
Before chdir(): cwd = /home/ubuntu/exp3_c/03_chdir
chdir("/no/such/dir") failed: No such file or directory

$ make clean && ls -l
rm -f chdir_demo.o
total 28
-rw-rw-r-- 1 ubuntu ubuntu   604 Dec  9 23:10 Makefile
-rwxrwxr-x 1 ubuntu ubuntu 16616 Dec  9 23:10 chdir_demo
-rw-rw-r-- 1 ubuntu ubuntu  1675 Dec  9 23:10 chdir_demo.c
```

![题3 编译、运行与 clean](screenshots/03_exp3_chdir.png)

### 3.5 结果分析

`Before/After` 两行显示 cwd 从 `/home/ubuntu/exp3_c/03_chdir` 变为 `/tmp`；`/tmp/chdir_proof.txt` 被成功创建并读出，说明相对路径确实基于新的 cwd 解析——chdir 生效。程序结束后父 shell 的 `pwd` 仍是原目录，验证了「cwd 是进程私有属性」。传入不存在的目录时程序输出明确的错误原因并失败退出，而不是继续执行后续创建文件的逻辑。

---

## 四、make 的两步构建与依赖行为验证

以第 (1) 题为例，进一步验证 make 的时间戳依赖与 `clean` 语义：

```bash
$ make                          (nothing to do: target is up to date)
make: Nothing to be done for 'all'.

$ touch showfile.c && make     (re-compile .o, then re-link)
gcc -Wall -Wextra -O2 -c -o showfile.o showfile.c
gcc -Wall -Wextra -O2 -o showfile showfile.o

$ make cleanall && ls -l        (cleanall removes .o AND executable)
rm -f showfile.o
rm -f showfile
total 12
-rw-rw-r-- 1 ubuntu ubuntu 598 Dec  9 23:10 Makefile
-rw-rw-r-- 1 ubuntu ubuntu 203 Dec  9 23:10 sample.txt
-rw-rw-r-- 1 ubuntu ubuntu 901 Dec  9 23:10 showfile.c
```

![make 依赖行为验证](screenshots/04_exp3_make_dep.png)

**分析：**

| 操作 | make 的行为 | 原因 |
|:---|:---|:---|
| 首次 `make` | 先 `gcc -c` 生成 `.o`，再 `gcc -o` 链接 | 目标与依赖都不存在，按依赖链自底向上执行 |
| 再次 `make` | `Nothing to be done for 'all'` | 目标时间戳新于所有依赖，无需重建 |
| `touch showfile.c` 后 `make` | 重新编译 `.o` 并重新链接 | `.c` 比 `.o` 新 → 重编 `.o`；`.o` 又比目标新 → 重新链接 |
| `make clean` | 只删 `.o` | 题目要求的「删除中间文件」 |
| `make cleanall` | 删 `.o` 与可执行文件 | 额外提供的完整清理 |

这正是把编译拆成两步的价值：源文件改动只触发受影响的目标文件重编，多源文件项目可以显著减少重复编译。

### 最终重建与源码目录树

```bash
$ find ~/exp3_c -maxdepth 2 -type f | sort
/home/ubuntu/exp3_c/01_showfile/Makefile
/home/ubuntu/exp3_c/01_showfile/sample.txt
/home/ubuntu/exp3_c/01_showfile/showfile
/home/ubuntu/exp3_c/01_showfile/showfile.c
/home/ubuntu/exp3_c/01_showfile/showfile.o
/home/ubuntu/exp3_c/02_listdir/Makefile
/home/ubuntu/exp3_c/02_listdir/listdir
/home/ubuntu/exp3_c/02_listdir/listdir.c
/home/ubuntu/exp3_c/02_listdir/listdir.o
/home/ubuntu/exp3_c/03_chdir/Makefile
/home/ubuntu/exp3_c/03_chdir/chdir_demo
/home/ubuntu/exp3_c/03_chdir/chdir_demo.c
/home/ubuntu/exp3_c/03_chdir/chdir_demo.o
```

在演示完 `clean` / `cleanall` 之后，三个目录都重新 `make` 了一次，最终保留 `.o` + 可执行文件，便于检查。

![最终重建与源码目录树](screenshots/05_exp3_tree.png)

---

## 五、实验中遇到的问题与解决

| 问题 | 原因 | 解决 |
|:---|:---|:---|
| Makefile 命令若用空格缩进会报 `missing separator` | make 要求命令行以 Tab 开头 | 所有配方行统一用 Tab，编译前逐一检查 |
| `rm` 在文件不存在时报错中断 | `make clean` 可能在没有 `.o` 时执行 | 改用 `rm -f`，并把 `clean` / `cleanall` 声明为 `.PHONY` |
| 标准 C 库无法读目录 | `<stdio.h>` 没有目录操作接口 | 改用 POSIX `<dirent.h>`，并对 `DT_UNKNOWN` 用 `lstat()` 兜底 |
| `chdir()` 后父 shell 目录似乎没变 | cwd 是进程私有属性，不是全局变量 | 在程序内用 `getcwd()` 前后对比 + 相对路径创建文件来证明；并在报告里说明这一概念 |
| `readdir()` 会返回 `.` 和 `..` | 这两个是目录伪条目 | 用 `strcmp` 跳过，只统计真实文件名 |
| 需要区分「读到文件尾」和「读出错」 | `fgets()` 返回 NULL 有两种可能 | 用 `ferror(fp)` 判定，并 `perror()` 输出原因 |

此外，三份源码都带中文注释，Ubuntu 下 gcc 以 UTF-8 处理源码，加 `-Wall -Wextra` 编译无任何警告；截图含对齐表格，渲染时选用等宽字体以保证列对齐。

---

## 六、实验小结

1. 三个 C 程序分别覆盖了**标准 I/O 文件读取**、**POSIX 目录遍历**、**进程工作目录**三类 Linux 系统编程基础接口，并都在真实 Ubuntu 虚拟机上编译运行通过。
2. 三份 Makefile 都严格按「`.c` → `.o` → 可执行文件」的依赖链组织，`make` 输出可清楚看到先 `gcc -c` 后 `gcc -o`；`clean` 只删除 `.o`，另设 `cleanall` 做完整清理，满足题目对中间文件的要求。
3. 通过 `make clean && make`、`touch` 后重编、`make` 空转三组对比，直观验证了 make 基于时间戳的增量构建机制，也理解了保留 `.o` 的工程意义。
4. 理解了两个容易混淆的概念：标准 C 库与 POSIX 接口的边界（目录操作属于后者）、进程工作目录的私有性（`cd` 必须是 shell 内建命令）。

**交付物：** 本报告 `Experiment3_B24040509白耀文.md`、HTML 预览 `report.html`、`screenshots/` 下 5 张终端截图，以及虚拟机 `~/exp3_c/` 下的 3 组源程序与 Makefile。
