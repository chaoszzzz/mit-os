#include "kernel/types.h"
#include "user/user.h"
#include "kernel/fcntl.h"

void memdump(char *fmt, char *data);

int
main(int argc, char *argv[])
{
  if(argc == 1){
    printf("Example 1:\n");
    int a[2] = { 61810, 2025 };
    memdump("ii", (char*) a);
    
    printf("Example 2:\n");
    memdump("S", "a string");
    
    printf("Example 3:\n");
    char *s = "another";
    memdump("s", (char *) &s);

    struct sss {
      char *ptr;
      int num1;
      short num2;
      char byte;
      char bytes[8];
    } example;
    
    example.ptr = "hello";
    example.num1 = 1819438967;
    example.num2 = 100;
    example.byte = 'z';
    strcpy(example.bytes, "xyzzy");
    
    printf("Example 4:\n");
    memdump("pihcS", (char*) &example);
    
    printf("Example 5:\n");
    memdump("sccccc", (char*) &example);
  } else if(argc == 2){
    // format in argv[1], up to 512 bytes of data from standard input.
    char data[512];
    int n = 0;
    memset(data, '\0', sizeof(data));
    while(n < sizeof(data)){
      int nn = read(0, data + n, sizeof(data) - n);
      if(nn <= 0)
        break;
      n += nn;
    }
    memdump(argv[1], data);
  } else {
    printf("Usage: memdump [format]\n");
    exit(1);
  }
  exit(0);
}

void
memdump(char *fmt, char *data)
{
  for (int i = 0; fmt[i] != '\0'; i++) {
    char ch = fmt[i];

    switch (ch) {
      case 'i':
        // 读 4 字节，作为 32 位有符号整数（十进制）
        printf("%d\n", *(int*)(data));
        data += 4;
        break;

      case 'p':
        // 读 8 字节，作为 64 位整数（十六进制，不带 0x 前缀）
        printf("%lx\n", *(uint64*)(data));
        data += 8;
        break;

      case 'h':
        // 读 2 字节，作为 16 位有符号整数（十进制）
        printf("%d\n", *(short*)(data));
        data += 2;
        break;

      case 'c':
        // 读 1 字节，作为 ASCII 字符
        printf("%c\n", *(char*)(data));
        data += 1;
        break;

      case 's':
        // 读 8 字节，这 8 字节是一个指针，打印它指向的字符串
        printf("%s\n", *(char**)(data));
        data += 8;
        break;

      case 'S':
        // 把 data 剩余部分当作 C 字符串打印，然后结束
        printf("%s\n", data);
        data += strlen(data) + 1;
        break;
    }
  }
}
