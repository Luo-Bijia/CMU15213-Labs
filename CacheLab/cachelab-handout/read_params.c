#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define DEFAULT_MSG 0 
#define VERBOSE_MSG 1
#define FILE_LINES 100

/* 一些全局变量 */
unsigned s, E, b;
char* file_trace;
int mode;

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

int get_file_lines(char** accesses){		// 文件转换到字符串数组
    FILE* fp = fopen(file_trace, "r");
    char buffer[50];
    if(fp == NULL){
	    perror("Error opening file!");
	    exit(-1);
    }
    int cnt = 0;
    while(fgets(buffer, sizeof buffer, fp) != NULL){
	    if (buffer[strcspn(buffer, "\n")] != 0)
		buffer[strcspn(buffer, "\n")] = 0; // 去除换行符
	    accesses[cnt ++] = strdup(buffer);
    }
    fclose(fp);
    // for(int i = 0;i < cnt;i ++){
    // 	printf("Line[%d]: %s\n", i + 1, accesses[i]);
    // 	free(accesses[i]);
    // }
    return cnt;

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

void handle_trace(){	// 处理trace文件中的每条指令并可能打印详细信息
    char* accesses[FILE_LINES];
    int cnt_lines = get_file_lines(accesses);
    for(int i = 0;i < cnt_lines;i ++){
	    char acc_type;
	    unsigned long addr;
	    int scale;
	    parse_access(accesses[i], &acc_type, &addr, &scale);
	    // printf("Type: %c, Address: %lu, Scale-bytes: %d\n", acc_type, addr, scale);
	    // TODO: 已将命令的每部分按数据类型切割出来，接下来根据acc_type的具体类型进行相应的Cache操作
    }

}


int main(int argc, char* argv[]){
    get_params(argv + 1);
    handle_trace();
    return 0;
}
