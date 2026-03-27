这次实验的官方文档写得真够多的，有些细节还是标出来吧。

-----

[toc]

---



# Part A

## 基本要求

![image-20240713210022839](../images/image-20240713210022839.png)

总结一下就是我们的目的  要能够在命令行里，即使把`csim-ref`换成自写的编译后的`csim`文件，也能接收相同输入参数和反馈相同输出。

![image-20240713210211155](../images/image-20240713210211155.png)

然后`traces/`里放了一些**trace文件**，可以理解成里面是一些内存的访问序列，格式包括了有`I:指令加载、L:数据加载、S:数据存储、M:数据修改`，我们将利用这些访问序列作为输入，模拟出CPU访问内存，然后观察`Cache`的hits/misses是否正确反映出来。

![image-20240713210950756](../images/image-20240713210950756.png)

> trace文件里没有`I`指令，而剩下三个指令分别含义是：
>
> `L`：Load，先在Cache访问地址位上的数据，如果不命中则从内存中调并放入合适的line里。
>
> `S`：Store，先将某个数据写进Cache的对应地址位上，如果不命中则从内存中调再进行写入，这里是直写法（在本lab中，其实还是跟Load一样）。
>
> `M`：Modify，有文档中所述，等价于`L`+`S`两个操作，于是分别调用两次函数就行了。

注意到文档中还有这样一段话：

![image-20240717192452015](../images/image-20240717192452015.png)

也就是说，我们可以直接**忽略掉内存访问操作里的size**（因为它一定不越缓存块的界），也**不需要去真正实现数据的写入操作**（本来指令也没给数据），要关心的是每个给定地址位数据**被包含在哪个内存块**（数据保证对齐），每次数据的挪用都是内存块<—>缓存块，从而得到miss/hit情况。

---



以下除了`csim.c`文件是我们最终要写进去以外，其他c文件都是我在中间实现时方便调试分块处理写的。

## 相关数据结构（structure.c）

在这里，将所有的**组(s)**按顺序排成一个数组，因为我们希望能通过组索引快速地访问到某个组，于是整个Cache的结构就是一个关于“组”的数组。

```c
typedef struct cset{		// 每一个组包含的DS
    int cnt;	// 当前已分配的lines数量
    LineNode* head_line;        // 这里的设计是头结点而不是第一个链表结点
    
}CSet;
CSet* CacheArray;       // 表明Cache抽象成一个关于set的数组
```

而在每个组里，文档说了，要求实现**LRU**的置换line机制，那么在这里考虑的使用**双链表**结构，将每个line封装成一个结点。

原因是，我们可以视链表的首个元素结点为**最近一次使用过的line**，而尾结点视为**最近最久未被使用过的line**，也即是从头至尾，每个结点被使用后到现在的**时间距离是递增的**，这样我们不需要考虑一个模拟时间流逝的问题，只要链表不变，每个line结点之间的相对使用顺序就不变。

> **注*：**对于每个line，我们不需要关心它在组里的顺序是怎样的，也就是说可以把它们看成**离散地乱在组里**，只与tag关联。

那么每次访问（新添加）一个line之后，就要马上把这个line结点迁移到首个结点位置，

同理 淘汰一个line时候，只需要移除尾结点就行了，由于频繁地访问尾结点，故使用**带头结点的循环双链表**，画个图看看具体结构：

- 空表（每次创建出的新结点时指针也暂时这样布置）：

![image-20210805101757894](https://img-blog.csdnimg.cn/img_convert/c9592a0eb4054f8553d95b21093739b2.png)

- 常规状态下的链表：

![image-20240717200340522](../images/image-20240717200340522.png)

不太熟悉的可以看看这篇：[数据结构之带头结点的循环双向链表详细图片+文字讲解](https://blog.csdn.net/attemptendeavor/article/details/119520836)。

接下来是实现，Line结点：

```c
typedef struct block{
    unsigned long addrLow;      // 块的起始字节地址
    unsigned long addrHigh;     // 块的截止字节地址
}Block;

typedef struct node{
    bool valid;
    unsigned long tag;
    Block blk;
    
    struct node* prev;
    struct node* next;
}LineNode;
```

除了链表部分，`Block`的抽象表示就是用一对在内存块（迁移后就叫缓存块了）里的起始地址和截止地址确定下来的，因为块本质上也是一个区间，而且本lab并不在意块里到底存了什么数据，所以仅用区间的两个端点表示。

部分操作：

```c
LineNode* create_new_node(){
    LineNode* tNode = (LineNode*) malloc(sizeof(LineNode));
    tNode -> valid = false;
    // tag此时不管
    tNode -> next = tNode;
    tNode -> prev = tNode;
    return tNode;

}
bool isEmpty(LineNode* head){
    return (head -> next == head) && (head -> prev == head);
}

void insert_list(LineNode* head, LineNode* p){      // p插入到链表里，利用头插法（为了适应LRU的策略）
    LineNode* ne = head -> next;
    p -> next = head -> next;
    p -> prev = head;
    ne -> prev = p;
    head -> next = p;
}

void query(CSet* set, unsigned long addr, char* res){      // addr放在set组里查询，查询过程放到res里
    LineNode* pLine = set -> head_line -> next;     // 第一个line结点
    
    while(pLine != set -> head_line){     // 首次cache查找
        if(pLine -> valid && checkTag(pLine -> tag, addr)){
            // hit了，只需要维护LRU规则(修改链表)，将这个line结点移动到第一个结点位置
            if(pLine != set -> head_line -> next){      // 当pLine非第一个line结点时才去操作
                // 逻辑上从链表中移除
                pLine -> prev -> next = pLine -> next;
                pLine -> next -> prev = pLine -> prev;
                // 再插回头部
                insert_list(set -> head_line, pLine);
            }
            strcat(res, hit_str);
            return;
        }
        pLine = pLine -> next;
    }
 
    LineNode* Ltmp = create_new_node();
    Ltmp -> valid = true;
    Ltmp -> tag = addr >> (s + b);
    unsigned long blkL, blkR;
    get_block(addr, &blkL, &blkR);
    Ltmp -> blk.addrLow = blkL;
    Ltmp -> blk.addrHigh = blkR;
    
    if(set -> cnt < E){     // cold-miss
        insert_list(set -> head_line, Ltmp);
        set -> cnt ++;
        strcat(res, miss_str);     // 记入一个单独的miss就行了
        return;
    }
    else if(set -> cnt == E){       // 冲突性miss
        // 根据LRU需要先移除尾结点
        LineNode* tail = set -> head_line -> prev;
        tail -> prev -> next = set -> head_line;
        set -> head_line -> prev = tail -> prev;
        free(tail);
        
        // 再将新line结点插到头部
        insert_list(set -> head_line, Ltmp);
        strcpy(res, miss_str);
        strcat(res, evict_str);     // 记入miss + eviction
    }
}
```

---



## 处理输入参数（read_params.c）

- 在这里我把`-v`也就是verbose模式下的输入也实现了出来，思路是从`main`函数接收的`argv[]`数组里  把第一个参数是`-v`还是`-s`确定下来，然后对后面的参数进行对应赋值：

```c
#define DEFAULT_MSG 0 
#define VERBOSE_MSG 1
#define FILE_LINES 100

/* 一些全局变量 */
unsigned s, E, b;
char* file_trace;
int mode;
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

unsigned long str2num(char c){
    if(c >= '0' && c <= '9')        return (c - '0');
    else if(c >= 'a' && c <= 'f')   return (c - 'a') + 10;
    else if(c >= 'A' && c <= 'F')   return (c - 'A') + 10;
    else return -1;
}

void parse_access(char* str_access, char* pacc_type, unsigned long* paddr, int* pscale){
    // 解析每条内存访问命令并将值存到acc_type, addr, scale
    *pacc_type = str_access[1];
    unsigned long w = 1;
    unsigned long sum = 0;
    // 显然地址在字符串中的范围为[3, len - 3] (这里不考虑指令访问'I')
    for(int t = strlen(str_access) - 3;t > 2;t --){
        sum += str2num(str_access[t]) * w;
        w *= 16;
    }
    *paddr = sum;
    *pscale = str_access[strlen(str_access) - 1] - '0';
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
        // TODO: 根据不同的访问Type做相应的操作然后把结果字符串存到acc_res里

        if(mode == VERBOSE_MSG)     // "-v"模式下打印详细信息
            printf("%s%s", &buffer[1], acc_res);       // 去掉buffer[0]空格：直接从[1]开始；res字符串的开头自带空格
        
        cnt_accesses ++;
    }
    
    fclose(fp);
}
```

---



## csim.c

将上面代码整合到一起做些改动，再加入具体的Data_Load、Data_Store、Data_Modify处理，就可以写出完整的simulator：

```c
#include "cachelab.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define DEFAULT_MSG 0 
#define VERBOSE_MSG 1
#define FILE_LINES 100
#define str_size 50
// 获取中间s位的掩码
#define s_mask (( (1 << s) - 1 ) << b)

/* 数据结构 */
typedef struct block{
    unsigned long addrLow;      // 块的起始地址
    unsigned long addrHigh;     // 块的截止地址
}Block;

typedef struct node{        // 将组里每一个line看成一个结点  lines就对应一个双链表
    bool valid;
    unsigned long tag;
    Block blk;

    struct node* prev;
    struct node* next;
}LineNode;

typedef struct cset{        // 每一个组包含的DS
    int cnt;    // 当前已分配的lines数量
    LineNode* head_line;        // 这里的设计是头结点而不是第一个链表结点

}CSet;

/* 一些全局变量 */
unsigned s, E, b;
char* file_trace;
int mode;
CSet* CacheArray;       // 表明Cache抽象成一个关于set的数组
char miss_str[] = " miss";
char hit_str[] = " hit";
char evict_str[] = " eviction";
int total_hits, total_misses, total_evictions;

void get_params(char* argv[]){      // 读入命令行的参数并赋值
    if(!strcmp("-v", argv[0])){
    mode = VERBOSE_MSG;
    s = *(argv[2]) - '0';
    E = *(argv[4]) - '0';
    b = *(argv[6]) - '0';
    file_trace = argv[8];       // 把文件字符串地址拷给指针
    }
    else if (!strcmp("-s", argv[0])){
    mode = DEFAULT_MSG;
    s = *(argv[1]) - '0';
    E = *(argv[3]) - '0';
    b = *(argv[5]) - '0';
    file_trace = argv[7];
    }
}

unsigned long str2num(char c){
    if(c >= '0' && c <= '9')        return (c - '0');
    else if(c >= 'a' && c <= 'f')   return (c - 'a') + 10;
    else if(c >= 'A' && c <= 'F')   return (c - 'A') + 10;
    else return -1;
}

void parse_access(char* str_access, char* pacc_type, unsigned long* paddr, int* pscale){
    // 解析每条内存访问命令并将值存到acc_type, addr, scale
    *pacc_type = str_access[1];
    unsigned long w = 1;
    unsigned long sum = 0;
    // 显然地址在字符串中的范围为[3, len - 3] (这里不考虑指令访问'I')
    for(int t = strlen(str_access) - 3;t > 2;t --){
        sum += str2num(str_access[t]) * w;
        w *= 16;
    }
    *paddr = sum;
    *pscale = str_access[strlen(str_access) - 1] - '0';
}

LineNode* create_new_node(){
    LineNode* tNode = (LineNode*) malloc(sizeof(LineNode));
    tNode -> valid = false;
    // tag此时不管
    tNode -> next = tNode;
    tNode -> prev = tNode;
    return tNode;
}

bool isEmpty(LineNode* head){
    return (head -> next == head) && (head -> prev == head);
}

void insert_list(LineNode* head, LineNode* p){      // p插入到链表里，利用头插法（为了适应LRU的>策略）
    LineNode* ne = head -> next;
    p -> next = head -> next;
    p -> prev = head;
    ne -> prev = p;
    head -> next = p;
}

void init_cache(){      // 根据参数动态分配cache里的数据结构
    CacheArray = (CSet*) malloc((1 << s) * sizeof(CSet));
    for(int i = 0;i < (1 << s);i ++){
        CacheArray[i].cnt = 0;
        CacheArray[i].head_line = create_new_node();
    }
}

bool checkTag(unsigned long tag, unsigned long addr){
    // 判断查询地址的高t位和tag是否能匹配
    return ( (addr >> (s + b)) == tag );
}

void get_block(unsigned long addr, unsigned long* L, unsigned long* R){
    // 根据内存地址，获取到它所在内存块（缓存块）的左右端点
    *L = (addr >> b) << b;
    *R = *L | ((1 << b) - 1);
}

void query(CSet* set, unsigned long addr, char* res){      // addr放在set组里查询，查询过程放到res里
    LineNode* pLine = set -> head_line -> next;     // 第一个line结点

    while(pLine != set -> head_line){     // 首次cache查找
        if(pLine -> valid && checkTag(pLine -> tag, addr)){
            // hit了，只需要维护LRU规则(修改链表)，将这个line结点移动到第一个结点位置
            if(pLine != set -> head_line -> next){      // 当pLine非第一个line结点时才去操作
                // 逻辑上从链表中移除
                pLine -> prev -> next = pLine -> next;
                pLine -> next -> prev = pLine -> prev;
                // 再插回头部
                insert_list(set -> head_line, pLine);
            }

            strcat(res, hit_str);
            total_hits += 1;
            return;
        }
        pLine = pLine -> next;
    }

    LineNode* Ltmp = create_new_node();
    Ltmp -> valid = true;
    Ltmp -> tag = addr >> (s + b);
    unsigned long blkL, blkR;
    get_block(addr, &blkL, &blkR);
    Ltmp -> blk.addrLow = blkL;
    Ltmp -> blk.addrHigh = blkR;

    if(set -> cnt < E){     // cold-miss
        insert_list(set -> head_line, Ltmp);
        set -> cnt ++;
        strcat(res, miss_str);     // 记入一个单独的miss就行了
        total_misses += 1;
        return;
    }
    else if(set -> cnt == E){       // 冲突性miss
        // 根据LRU需要先移除尾结点
        LineNode* tail = set -> head_line -> prev;
        tail -> prev -> next = set -> head_line;
        set -> head_line -> prev = tail -> prev;
        free(tail);

        // 再将新line结点插到头部
        insert_list(set -> head_line, Ltmp);
        strcpy(res, miss_str);
        strcat(res, evict_str);     // 记入miss + eviction
        total_misses += 1;
        total_evictions += 1;
    }
}

void Data_Load(unsigned long addr, int scale, char* res){
    /* 加载数据，本质就是一个query */
    unsigned long idxS = (addr & s_mask) >> b;      // 组索引
    query(&CacheArray[idxS], addr, res);
}

void Data_Store(unsigned long addr, int scale, char* res){
    /* 存储数据，与load类似 */
    Data_Load(addr, scale, res);
    // 本来这里还应该有一些写入操作...
}

void Data_Modify(unsigned long addr, int scale, char* res){
    /* 修改数据，根据官方文档 ——> a data load follwed by a data store */
    char res_t[2 * str_size];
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
        else if(acc_type == 'M'){
            Data_Modify(addr, scale, acc_res);
        }
        
        if(mode == VERBOSE_MSG)     // "-v"模式下打印详细信息
            printf("%s%s\n", &buffer[1], acc_res);       // 去掉buffer[0]空格：直接从[1]开始，结
果字符串自带空格开头

        cnt_accesses ++;
    }

    fclose(fp);
}

int main(int argc, char* argv[])            // main函数的两个参数这时不能省了
{
    total_hits = 0, total_misses = 0, total_evictions = 0;
    get_params(argv + 1);		//跳过程序名，从实际的参数开始
    init_cache();
    handle_trace();
    printSummary(total_hits, total_misses, total_evictions);        // 按照要求打印
    return 0;
}
```

---



## 对比测试

![image-20240718143126354](../images/image-20240718143126354.png)

![image-20240718143306792](../images/image-20240718143306792.png)

可以看到，上面对三个指令操作的猜想是对的，得到完全一样的结果！



### 原来是dave.trace的锅！！

随后，用官方的autograding程序`test-csim`来对写的代码进行评分，得到以下结果：

![image-20240718152007120](../images/image-20240718152007120.png)

好家伙，为什么偏偏是在测试dave文件时出现了统计错误呢，其他包括最后那个大文件的Points都拿满了，说明我的代码逻辑上应该没有问题，接着尝试一下单独输入参数测试：

![image-20240718152325662](../images/image-20240718152325662.png)

在我红线标出来的那里，为啥无缘无故多了个空格呢？？我对于每一行的命中过程打印格式都是`printf("%s%s\n", &buffer[1], acc_res)`，也就说明这个空格只来自于文件，带着猜想进入`dave.trace`文件：

![image-20240718152726305](../images/image-20240718152726305.png)

sooooooooooga，果不其然在文件里看到第一行访问指令的末尾多了个空格（不该有），那么这会导致什么问题呢，回到`parse_line`函数，我是从指令字符串的末尾往前读入 然后计算地址的，而多这个空格会使得我把字符`','`也涵盖在内，进一步引发雪崩.....进而导致这次的lab编撰人该打pp了哟(⌓‿⌓)~

```c
// 显然地址在字符串中的范围为[3, len - 3] (这里不考虑指令访问'I')
    for(int t = strlen(str_access) - 3;t > 2;t --){
        sum += str2num(str_access[t]) * w;
        w *= 16;
    }
    *paddr = sum;
```



因此仅仅只需要把这个多余的空格删掉后，再次执行`test-csim`：

![image-20240718153618542](../images/image-20240718153618542.png)

可以发现，最终就对辣！

---



# Part B

## 基本要求

文档说得很明确了，就是在`transpose_submit`函数里实现一个`A`矩阵的转置，存到`B`里去，不过有一个主旨是尽量减少cache的miss次数，而且这个cache的参数是固定的：$（s=5,E=1,b=4）$。

![image-20240718154223098](../images/image-20240718154223098.png)

只拿出三种形状的矩阵来对函数进行性能测试，得分就是根据cache的miss次数来的

![image-20240718154538607](../images/image-20240718154538607.png)

因此，我们只需要针对每一种形状进行针对性地转置就行了，

具体讲解看：[深入理解计算机系统-cachelab](https://blog.csdn.net/xbb224007/article/details/81103995)。
