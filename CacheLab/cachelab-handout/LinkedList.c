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
#define s_mask ((1 << s - 1) << b)

/* 数据结构 */
typedef struct block{
    unsigned long addrLow;      // 块的起始地址
    unsigned long addrHigh;     // 块的截止地址
}Block;

typedef struct node{		// 将组里每一个line看成一个结点  lines就对应一个双链表
    bool valid;
    unsigned long tag;
    Block blk;
    
    struct node* prev;
    struct node* next;
}LineNode;

typedef struct cset{		// 每一个组包含的DS
    int cnt;	// 当前已分配的lines数量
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
    *R = *L | (1 << b - 1);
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

void Data_Load(unsigned long addr, int scale, char* res){      
    /* 加载数据，本质就是一个query */
    unsigned long idxS = (addr & s_mask) >> b;      // 组索引
    query(&CacheArray[idxS], addr, res);
}

void Data_Store(unsigned long addr, int scale, char* res){      
    /* 存储数据，与load类似 */
    
}

void Data_Modify(unsigned long addr, int scale, char* res){      
    /* 修改数据，根据官方文档 ——> a data load follwed by a data store */
    char res_t[2 * str_size];
    memset(res_t, 0, sizeof res_t);
    Data_Load(addr, scale, res);
    Data_Store(addr, scale, res_t);
    strcat(res, res_t);
}

int main(){
    s = 2, E = 1, b = 4;
    int scale = 4;
    char res[str_size];
    init_cache();
    unsigned long addrs[] = {16, 24, 32, 40, 80};
    // 测试dave.trace
    for(int i = 0;i < 5;i ++){
        memset(res, 0, sizeof(res));
        Data_Load(addrs[i], scale, res);
        printf("%s\n", res);
    }

    return 0;
}
