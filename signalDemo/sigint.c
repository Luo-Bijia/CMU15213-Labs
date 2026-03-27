#include "csapp.h"

void sigint_handler(){
    printf("Caught SIGINT!\n");
    exit(0);
}

int main(){
    if(signal(SIGINT, sigint_handler) == SIG_ERR)
        unix_error("sigint error");
    
    Pause();        // 等待信号
    return 0;
}
