#include <stdio.h>
#include <string.h>

char h[6] = "hello,";
char w[7] = "world!\n";

int main(){
    int n = 3;
    
    while(n --)
        printf("%s", strcat(h, w));
    
    return 0;
}
