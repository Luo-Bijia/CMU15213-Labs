#include "cachelab.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define DEFAULT_MSG 0 
#define VERBOSE_MSG 1
#define FILE_LINES 100

/* 数据结构 */
typedef struct block{
    unsigned long addrLow;      // 块的起始地址
    unsigned long addrHigh;     // 块的截止地址
}Block;

typedef struct node{		// 将组里每一个line看成一个结点  lines就对应一个链表
    bool valid;
    unsigned long tag;
    Block blk;
    
    struct node* next;
}LineNode;

typedef struct set{		// 每一个组包含的DS
    int cnt;	// 当前已分配的lines数量
    LineNode* head_line;
    
}CSet;

/* 一些全局变量 */
unsigned s, E, b;
char* file_trace;
int mode;
CSet* CacheArray;       // 表明Cache抽象成一个关于set的数组
char miss_str[] = " miss";
char hit_str[] = " hit";
char evict_str[] = " eviction";

void get_params(char* argv[]){		// 读入命令行的参数并赋值
    if(!strcmp("-v", argv[0])){
	mode = VERBOSE_MSG;
	s = *(argv[2]) - '0';
	E = *(argv[4]) - '0';
	b = *(argv[6]) - '0';
	file_trace = argv[8];		// 把文件字符串地址拷给指针
    }
    else if (!strcmp("-s", argv[0])){
	mode = DEFAULT_MSG;
	s = *(argv[1]) - '0';
	E = *(argv[3]) - '0';
	b = *(argv[5]) - '0';
	file_trace = argv[7];
    }
		
}
void init_cache(){      // 根据参数动态分配cache里的数据结构
    CacheArray = (CSet*) malloc((1 << s) * sizeof(CSet*));
}

void parse_access(char* str_access, char* pacc_type, unsigned long* paddr, int* pscale){	
    // 解析每条内存访问命令并将值存到acc_type, addr, scale
    *pacc_type = str_access[1];
    unsigned long w = 1;
    unsigned long sum = 0;
    // 显然地址在字符串中的范围为[3, len - 3] (这里不考虑指令访问'I')
    for(int t = strlen(str_access) - 3;t > 2;t --){  
	    sum += (str_access[t] - '0') * w;
	    w *= 16;
    }
    *paddr = sum;
    *pscale = str_access[strlen(str_access) - 1] - '0';
}

void Data_Load(unsigned long addr, int scale, char* res){      
    /* 加载数据，本质就是一个query */
    
}

void Data_Store(unsigned long addr, int scale, char* res){      
    /* 存储数据，与load类似 */
    
}

void Data_Modify(unsigned long addr, int scale, char* res){      
    /* 修改数据，根据官方文档 ——> a data load follwed by a data store */
    char res_t[100];
    memset(res_t, 0, sizeof res_t);
    Data_Load(addr, scale, res);
    Data_Store(addr, scale, res_t);
    strcat(res, res_t);
}


void handle_trace(){	
    FILE* fp = fopen(file_trace, "r");
    char buffer[50];
    if(fp == NULL){
	    perror("Error opening file!");
	    exit(-1);
    }
    int cnt_accesses = 0;
    
    while(fgets(buffer, sizeof buffer, fp) != NULL){
        // 处理trace文件中的每条指令并可能打印详细信息
        if (buffer[strcspn(buffer, "\n")] != 0)
		    buffer[strcspn(buffer, "\n")] = 0; // 去除换行符
	    char acc_type;
	    unsigned long addr;
	    int scale;
	    char acc_res[100];      // 本次访问得到的结果

        parse_access(buffer, &acc_type, &addr, &scale); 
	    // printf("Type: %c, Address: %lu, Scale-bytes: %d\n", acc_type, addr, scale);
        memset(acc_res, 0, sizeof acc_res);
        if(acc_type == 'L'){
            Data_Load(addr, scale, acc_res);
        }
        else if(acc_type == 'S'){
            Data_Store(addr, scale, acc_res);
        }
        else if(acc_type = 'M'){
            Data_Modify(addr, scale, acc_res);
        }

        if(mode == VERBOSE_MSG)     // "-v"模式下打印详细信息
            printf("%s%s", &buffer[1], acc_res);       // 去掉buffer[0]空格：直接从[1]开始，结果字符串自带空格开头
        
        cnt_accesses ++;
    }
    
    fclose(fp);
}


int main(int argc, char* argv[]){
    int total_hits = 0, total_misses = 0, total_evictions = 0;
    get_params(argv + 1);
    init_cache();
    handle_trace(&total_hits, &total_misses, &total_evictions);
    printSummary(total_hits, total_misses, total_evictions);
    return 0;
}
