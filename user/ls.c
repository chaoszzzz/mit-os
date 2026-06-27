#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"
#include "kernel/fcntl.h"

// 从完整路径中提取纯文件名（去掉目录前缀）
// 例如: "a/aa/b" → "b", "./wc" → "wc"
char*
fmtname(char *path)
{
  static char buf[DIRSIZ+1];  // 静态缓冲区，函数返回后不会销毁
  char *p;

  // 从路径末尾往前扫，找最后一个 '/'
  // path+strlen(path) = 指向字符串末尾 '\0' 的位置
  for(p = path + strlen(path); p >= path && *p != '/'; p--)
    ;  // 空循环体，只是向前找 '/'
  p++;  // p 跳过 '/'，现在指向文件名的第一个字符

  // 如果文件名太长（>=14字符），直接返回原指针（会被截断显示）
  if(strlen(p) >= DIRSIZ)
    return p;

  // 短文件名：复制到静态 buf，剩余位置用空格填充
  // 这是为了让 ls 输出对齐的表格格式
  memmove(buf, p, strlen(p));
  memset(buf + strlen(p), ' ', DIRSIZ - strlen(p));
  buf[sizeof(buf)-1] = '\0';  // 最后一位强制设为字符串结束符
  return buf;
}

// 列出指定路径的文件/目录信息
// 如果是目录，逐个输出其包含的子项
void
ls(char *path)
{
  char buf[512], *p;      // buf 用于拼接路径，最多 512 字节
  int fd;                  // 文件描述符
  struct dirent de;        // 目录项：存一个子文件/子目录的名字和 inode 号
  struct stat st;          // 文件状态：存类型、大小、inode 等信息

  // ① 打开路径
  if((fd = open(path, O_RDONLY)) < 0){
    fprintf(2, "ls: cannot open %s\n", path);
    return;
  }

  // ② 获取文件/目录的元信息（类型、inode、大小）
  // fstat 和 stat 的区别：fstat 用文件描述符，stat 用路径字符串
  if(fstat(fd, &st) < 0){
    fprintf(2, "ls: cannot stat %s\n", path);
    close(fd);
    return;
  }

  // ③ 根据类型处理
  switch(st.type){
  case T_DEVICE:   // 设备文件（如 console），和普通文件一样处理
  case T_FILE:     // 普通文件：直接打印一行信息
    // 格式: 文件名 类型 inode号 文件大小
    printf("%s %d %d %d\n", fmtname(path), st.type, st.ino, (int) st.size);
    break;

  case T_DIR:      // 目录：需要读目录内容，逐个列出子项
    // 检查路径会不会太长：path + "/" + 最长文件名 + "\0" 不能超过 512
    if(strlen(path) + 1 + DIRSIZ + 1 > sizeof buf){
      printf("ls: path too long\n");
      break;
    }

    // 拼接路径模板：buf = "path/"
    // 例如 path="a" → buf="a/"，后面再拼子文件名
    strcpy(buf, path);          // buf = "a"
    p = buf + strlen(buf);      // p 指向 "a" 的末尾
    *p++ = '/';                 // buf = "a/", p 指向 '/' 之后

    // ④ 用 read() 读目录——这是 xv6 的特殊设计
    // 普通文件用 read 读内容，目录文件用 read 读 struct dirent
    // sizeof(de) = 16 字节（2 字节 inum + 14 字节 name）
    while(read(fd, &de, sizeof(de)) == sizeof(de)){
      // inum == 0 表示该目录项对应的文件已被删除，跳过
      if(de.inum == 0)
        continue;

      // ⑤ 把子文件名拼到 "path/" 后面
      // 例如 de.name = "b" → buf = "a/b"
      memmove(p, de.name, DIRSIZ);
      p[DIRSIZ] = 0;  // 确保字符串以 '\0' 结尾

      // ⑥ 获取子文件的详细信息
      // 注意这里用 stat(buf) 而不是 fstat，因为 buf 是完整路径
      if(stat(buf, &st) < 0){
        printf("ls: cannot stat %s\n", buf);
        continue;
      }

      // ⑦ 打印这个子项的信息
      printf("%s %d %d %d\n", fmtname(buf), st.type, st.ino, (int) st.size);
    }
    break;
  }
  close(fd);  // 关闭文件描述符，释放资源
}

int
main(int argc, char *argv[])
{
  int i;

  // 没有参数：列出当前目录 "."
  if(argc < 2){
    ls(".");
    exit(0);
  }

  // 有参数：逐个列出每个参数指定的路径
  for(i = 1; i < argc; i++)
    ls(argv[i]);

  exit(0);
}
