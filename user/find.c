#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"
#include "kernel/fcntl.h"
#include "kernel/param.h"

// -exec 模式全局变量
int exec_mode = 0;           // 0 = 打印匹配文件名, 1 = 对每个文件执行命令
char *exec_argv[MAXARG];     // exec 用的 argv 数组
int exec_argc = 0;           // 命令及其固定参数的个数（不含文件路径和 NULL）

void
find(char *dir, char *name, char *pathbuf)
{
  int fd;
  struct dirent de;
  struct stat st;
  char *p;

  if((fd = open(dir, O_RDONLY)) < 0){
    fprintf(2, "find: cannot open %s\n", dir);
    return;
  }

  if(fstat(fd, &st) < 0){
    fprintf(2, "find: cannot stat %s\n", dir);
    close(fd);
    return;
  }

  if(st.type != T_DIR){
    fprintf(2, "find: %s is not a directory\n", dir);
    close(fd);
    return;
  }

  if(strlen(dir) + 1 + DIRSIZ + 1 > 512){
    fprintf(2, "find: path too long\n");
    close(fd);
    return;
  }

  strcpy(pathbuf, dir);
  p = pathbuf + strlen(pathbuf);
  *p++ = '/';

  while(read(fd, &de, sizeof(de)) == sizeof(de)){
    if(de.inum == 0)
      continue;

    memmove(p, de.name, DIRSIZ);
    p[DIRSIZ] = 0;

    if(stat(pathbuf, &st) < 0){
      fprintf(2, "find: cannot stat %s\n", pathbuf);
      continue;
    }

    switch(st.type){
    case T_FILE:
      if(strcmp(de.name, name) == 0){
        if(exec_mode){
          // fork + exec: 对匹配文件执行命令
          // exec_argv = {cmd, arg1, ..., file_path, NULL}
          exec_argv[exec_argc] = pathbuf;
          exec_argv[exec_argc + 1] = 0;

          if(fork() == 0){
            exec(exec_argv[0], exec_argv);
            fprintf(2, "find: exec %s failed\n", exec_argv[0]);
            exit(1);
          }
          wait(0);
        } else {
          printf("%s\n", pathbuf);
        }
      }
      break;

    case T_DIR:
      if(strcmp(de.name, ".") != 0 && strcmp(de.name, "..") != 0)
        find(pathbuf, name, pathbuf);
      break;
    }
  }

  close(fd);
}

int
main(int argc, char *argv[])
{
  char pathbuf[512];
  int i, exec_idx;

  // 查找 -exec 标志的位置
  exec_idx = 0;
  for(i = 1; i < argc; i++){
    if(strcmp(argv[i], "-exec") == 0){
      exec_idx = i;
      break;
    }
  }

  if(exec_idx){
    // find <dir> <name> -exec <cmd> [args...]
    // exec_idx 之前必须有 dir 和 name 两个参数
    if(exec_idx < 3){
      fprintf(2, "Usage: find <dir> <name> -exec <cmd> [args...]\n");
      exit(1);
    }
    // -exec 之后必须有至少一个参数（命令名）
    if(exec_idx + 1 >= argc){
      fprintf(2, "find: -exec requires a command\n");
      exit(1);
    }

    exec_mode = 1;
    // 把命令及其所有固定参数填入 exec_argv
    // 留两个位置：一个给文件路径，一个给 NULL
    for(i = exec_idx + 1; i < argc && exec_argc < MAXARG - 2; i++){
      exec_argv[exec_argc++] = argv[i];
    }
    find(argv[1], argv[2], pathbuf);
  } else {
    // find <dir> <name>
    if(argc != 3){
      fprintf(2, "Usage: find <dir> <name>\n");
      exit(1);
    }
    find(argv[1], argv[2], pathbuf);
  }

  exit(0);
}
