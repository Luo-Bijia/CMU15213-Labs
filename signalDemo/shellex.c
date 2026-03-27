#include "csapp.h"
#define MAXARGS 128

void eval(char* cmdline);
int parseline(char* buffer, char** argv);
int builtin_command(char* argv[]);

int main(){
    char cmdline[MAXARGS];
    
    while(1){
        printf("> ");
        Fgets(cmdline, MAXLINE, stdin);
        if(feof(stdin))
            exit(0);

        eval(cmdline);
    }

}

void eval(char* cmdline){
    char* argv[MAXARGS];
    char buf[MAXLINE];
    int bg;
    pid_t pid;

    strcpy(buf, cmdline);
    bg = parseline(buf, argv);
    if(argv[0] == NULL)     // 忽视空命令行
        return;

    if(!builtin_command(argv)){
        if((pid = Fork()) == 0){    // 子进程执行
            if(execve(argv[0], argv, environ) < 0){     // returns -1
                printf("%s: Command not found.\n", argv[0]);
                return ;
            }
        }

        if(!bg){            // fg, 父进程要等待子进程的执行
            int status;
            if(waitpid(pid, &status, 0) < 0){
                printf("waitfg: waitpid error.\n");
            }
        }
        else
            printf("%d %s", pid, cmdline);
    }

    return ;
}


int builtin_command(char* argv[]){
    if(!strcmp(argv[0], "quit"))
        exit(0);
    if(!strcmp(argv[0], "&"))
        return 1;
    return 0;       // 不是一个内置命令
}

int parseline(char* buf, char* argv[]){
    char* delim;        // 指向空格的字符指针
    int argc;
    int bg;
    buf[strlen(buf) - 1] = ' ';         // 将Enter换成空格  方便下面统一操作
    while(*buf && (*buf == ' '))
        buf ++;         // 忽视掉前面的所有空格
    
    // 构造参数列表（参数串数组）
    argc = 0;
    while((delim = strchr(buf, ' '))){      // delim指向的空格字符地址不为空
        argv[argc ++] = buf;
        *delim = '\0';
        buf = delim + 1;
        while(*buf && (*buf == ' '))
            buf ++;        
    }
    argv[argc] = NULL;
    if(argc = 0)
        return 1;
    if((bg = (*argv[argc - 1] == '&')) != 0)
        argv[-- argc] = NULL;
    return bg;
}

