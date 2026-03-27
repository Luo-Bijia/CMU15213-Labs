#include "csapp.h"

unsigned int secs = 0;

unsigned int snooze(unsigned int secs){
    unsigned int rc = sleep(secs);      // sleep也会等待中断信号(有点类似Pause), 然后马上返回还剩下的秒数
    printf("Slept for %u of %u secs", secs - rc, secs);
    return rc;
}

void sigint_handler(int sig){
    return ;        // 等待中断信号，当收到时什么也不做，留给snooze打印机会
}

unsigned int get_num(char* s){
    unsigned int sum = 0, w = 1;
    for(int i = strlen(s) - 1;i >= 0;i --){
        sum += (s[i] - '0') * w;
        w *= 10;
    }
    return sum;
}

int main(int argc, char* argv[]){
    secs = get_num(argv[1]);
 
    // 既安装信号处理 又 捕捉错误
    if(signal(SIGINT, sigint_handler) == SIG_ERR)
        unix_error("signal error");

    (void) snooze(secs);        // 等待Ctrl+C
    return 0;
}
