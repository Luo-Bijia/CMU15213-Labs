#include "csapp.h"

int main(){
    pid_t pid;
    if((pid = Fork()) == 0){
        Pause();        // 等待一个信号
        printf("这段话永远不会被打印出来\n");
        exit(0);
    }
    
    // 在父进程这里pid是>0的子进程pid
    Kill(pid, SIGKILL);
    exit(0);    
}


