#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  // sleep 需要一个参数：暂停的 tick 数
  if (argc != 2) {
    fprintf(2, "Usage: sleep <ticks>\n");
    exit(1);
  }

  // 把字符串参数转为整数
  int ticks = atoi(argv[1]);
  printf("sleep: pausing for %d ticks...\n", ticks);

  // 调用 pause() 系统调用，暂停指定的 tick 数
  pause(ticks);

  printf("sleep: done\n");
  exit(0);
}
