#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fcntl.h"

// 判断字符 c 是否是分隔符（不是数字的组成部分）
// 分隔符：空格 - 回车 制表 换行 . / ,
int
issep(char c)
{
  // strchr 在字符串中查找字符，找到返回非NULL，找不到返回NULL
  return strchr(" -\r\t\n./,", c) != 0;
}

// 处理一个文件：读取其中所有数字，输出是 5 或 6 的倍数的
void
process(int fd)
{
  char buf[512];    // 每次读取的缓冲区
  int num = 0;      // 当前正在累积的数字
  int n;

  while ((n = read(fd, buf, sizeof(buf))) > 0) {
    for (int i = 0; i < n; i++) {
      char c = buf[i];

      if (c >= '0' && c <= '9') {
        // 是数字 → 拼到当前数字末尾
        num = num * 10 + (c - '0');
      } else if (issep(c)) {
        // 是分隔符 → 结算当前数字
        if (num != 0 && (num % 5 == 0 || num % 6 == 0)) {
          printf("%d\n", num);
        }
        num = 0;
      }
      // 其他字符（如字母）：忽略，也不清零 num
      // 例如 "xv6"：读到 'v' 时不清零，读到 '6' 后 num = 6
      // 但 '6' 前面没有分隔符，所以 "xv6" 不会输出 6
    }
  }

  // 文件结束也是隐式分隔符 → 结算最后可能残留的数字
  if (num != 0 && (num % 5 == 0 || num % 6 == 0)) {
    printf("%d\n", num);
  }
}

int
main(int argc, char *argv[])
{
  if (argc < 2) {
    fprintf(2, "Usage: sixfive <file...>\n");
    exit(1);
  }

  // 遍历命令行给出的每个文件
  for (int i = 1; i < argc; i++) {
    int fd = open(argv[i], O_RDONLY);
    if (fd < 0) {
      fprintf(2, "sixfive: cannot open %s\n", argv[i]);
      exit(1);
    }
    process(fd);
    close(fd);
  }

  exit(0);
}
