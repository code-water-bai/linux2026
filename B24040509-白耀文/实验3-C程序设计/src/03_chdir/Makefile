# 实验三 (3) 的 Makefile
# 要求：先编译产生 .o 中间文件，再链接产生可执行文件；clean 能删除 .o
CC      = gcc
CFLAGS  = -Wall -Wextra -O2
TARGET  = chdir_demo
OBJS    = chdir_demo.o

all: $(TARGET)

# 链接阶段：由 .o 生成可执行文件
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

# 编译阶段：由 .c 生成 .o（中间文件）
$(OBJS): chdir_demo.c
	$(CC) $(CFLAGS) -c -o $@ $<

# 删除中间文件 .o（可执行文件保留）
clean:
	rm -f $(OBJS)

# 删除中间文件及可执行文件
cleanall: clean
	rm -f $(TARGET)

.PHONY: all clean cleanall
