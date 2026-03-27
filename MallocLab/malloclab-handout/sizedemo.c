#include <stdio.h>
#define ALIGNMENT 8
#define ALIGN(size) (((size) + (ALIGNMENT-1)) & ~0x7)
#define SIZE_T_SIZE (ALIGN(sizeof(size_t)))

int main(){
    printf("%zu", SIZE_T_SIZE);
    return 0;
}
