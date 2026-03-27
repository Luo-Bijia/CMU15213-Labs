#include <stdio.h>
#include <string.h>

int main(){
    char ms[] = " miss"; 
    char ht[] = " hit";
    char ev[] = " eviction";
    int n = 3;
    
    while(n --){
    char res[100];
    memset(res, 0, sizeof res);
        for(int i = 0;i <= n;i ++){
            if(i < 1){
                strcat(res, ms);
                strcat(res, ht);
            }
            else if(i < 2){
                strcat(res, ms);
                strcat(res, ht);
                strcat(res, ev);
            }
        }

    printf("%s\n", res);
    }

    return 0;
}
