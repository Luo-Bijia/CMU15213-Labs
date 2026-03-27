#include "csapp.h"

int main(){
    char c;
    while(rio_readn(STDIN_FILENO, &c, 1) != 0)
        rio_writen(STDOUT_FILENO, &c, 1);
    exit(0);
}
