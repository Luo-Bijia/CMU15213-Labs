/*
 * mm-naive.c - The fastest, least memory-efficient malloc package.
 * 
 * In this naive approach, a block is allocated by simply incrementing
 * the brk pointer.  A block is pure payload. There are no headers or
 * footers.  Blocks are never coalesced or reused. Realloc is
 * implemented directly using mm_malloc and mm_free.
 *
 * NOTE TO STUDENTS: Replace this header comment with your own header
 * comment that gives a high level description of your solution.
 */
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <unistd.h>
#include <string.h>
#include <stdbool.h>

#include "mm.h"
#include "memlib.h"

/*********************************************************
 * NOTE TO STUDENTS: Before you do anything else, please
 * provide your team information in the following struct.
 ********************************************************/
team_t team = {
    /* Team name */
    "ateam",
    /* First member's full name */
    "Harry Bovik",
    /* First member's email address */
    "bovik@cs.cmu.edu",
    /* Second member's full name (leave blank if none) */
    "",
    /* Second member's email address (leave blank if none) */
    ""
};

/* single word (4) or double word (8) alignment */
#define ALIGNMENT 8
/* rounds up to the nearest multiple of ALIGNMENT */
#define ALIGN(size) (((size) + (ALIGNMENT-1)) & ~0x7)
#define SIZE_T_SIZE (ALIGN(sizeof(size_t)))

/* 基本常数和宏定义 */
#define WSIZE 4     /* 一个字的字节数 */
#define DSIZE 8     /* 两个字 */
#define CHUNKSIZE (1 << 12)       /* 片：扩展堆时默认的字节数 */

#define MAX(x, y) ((x) > (y) ? (x) : (y)) 
#define MIN(x, y) ((x) < (y) ? (x) : (y))

/* 将块size与分配状态位打包成1个字 */
#define PACK(size, alloc) ((size) | (alloc))

/* 读p指针的引用值(传递完整8字节地址)*/
#define GET(p) (*(unsigned int *)(p))
/* 将p指针的引用值写成val */
#define PUT(p, val) (*(unsigned int*)(p) = (val))

/* 从HDRP或FTRP获取所在块的size以及分配状态 */
#define GET_SIZE(p) (GET(p) & ~0x7)
#define GET_ALLOC(p) (GET(p) & 0x1)

/* 根据块指针bp(指向了块的payload首字节)，返回指向header和footer的指针 */
#define HDRP(bp) ((char*)(bp) - WSIZE)
#define FTRP(bp) ((char*)(bp) + GET_SIZE(HDRP(bp)) - DSIZE)     /* 基于HDRP 对GET_SIZE的改变会影响FTRP的指向 */


/* 根据当前bp，获取到前一个块和后一个块的bp(均是堆上邻接) */
#define NEXT_BLKP(bp) ((char*)(bp) + GET_SIZE(HDRP(bp)))
#define PREV_BLKP(bp) ((char*)(bp) - GET_SIZE((char*)(bp) - DSIZE))

/* 在堆上定义隐式空闲链表的头指针 */
static char *heap_listp = NULL;

/*
 * coalesce - bp对应空闲块或刚刚释放的块时候,根据四种情况分别将当前块与前/后块合并
 */
static void *coalesce(void *bp){
    size_t prev_alloc = GET_ALLOC(FTRP(PREV_BLKP(bp)));
    size_t next_alloc = GET_ALLOC(HDRP(NEXT_BLKP(bp)));
    size_t size = GET_SIZE(HDRP(bp));
    size_t new_size = 0;
    if(prev_alloc && next_alloc){       // case 1, 直接返回
        return bp;
    }
    else if(prev_alloc && !next_alloc){ // case 2, 合并后面
        size_t ne_size = GET_SIZE(HDRP(NEXT_BLKP(bp)));
        new_size += size + ne_size;
        // 更新块头部和脚部
        PUT(HDRP(bp), PACK(new_size, 0));       
        PUT(FTRP(bp), PACK(new_size, 0));
    }
    else if(!prev_alloc && next_alloc){ // case 3, 合并前面
        size_t prev_size = GET_SIZE(FTRP(PREV_BLKP(bp)));
        new_size += prev_size + size;
        // 更新当前块的脚部和前面块的头部
        PUT(FTRP(bp), PACK(new_size, 0));
        PUT(HDRP(PREV_BLKP(bp)), PACK(new_size, 0));
        bp = PREV_BLKP(bp);
    }
    else{       // case 4, 两面合并
        size_t ne_size = GET_SIZE(HDRP(NEXT_BLKP(bp)));
        size_t prev_size = GET_SIZE(FTRP(PREV_BLKP(bp)));
        new_size += prev_size + size + ne_size;
        // 更新前面块的头部和后面块的脚部
        PUT(HDRP(PREV_BLKP(bp)), PACK(new_size, 0));
        PUT(FTRP(NEXT_BLKP(bp)), PACK(new_size, 0));
        bp = PREV_BLKP(bp);
    }
    return bp;
}

/*
 * extend_heap - 按words个字来扩展堆，然后返回合并后的块指针
 */
static void *extend_heap(size_t words){
    char* bp;
    size_t asize;
    // 根据words获取向上舍入8倍的字节数
    asize = (words % 2) ? (words + 1) * WSIZE : words * WSIZE;
    if((long)(bp = mem_sbrk(asize)) == -1)
        return NULL;            // 爆堆了
    
    // 这里有个trick：“扩展前的结尾块头部” 现在变成了“新空闲块的HDRP(bp)”
    PUT(HDRP(bp), PACK(asize, 0));
    PUT(FTRP(bp), PACK(asize, 0));
    // 新的结尾块hdr
    PUT(FTRP(bp) + WSIZE, PACK(0, 1));
    return coalesce(bp);        // 空闲块，需先“合并”一下返回
}


/* 
 * mm_init - initialize the malloc package.
 */
int mm_init(void)
{
    // 堆上分配出4个字来
    if((heap_listp = mem_sbrk(4 * WSIZE)) == (void*) -1)
        return -1;
    // 装填dummy块
    PUT(heap_listp, 0);
    // 序言块头部和脚部
    PUT(heap_listp + WSIZE, PACK(DSIZE, 1));
    PUT(heap_listp + 2 * WSIZE, PACK(DSIZE, 1));
    // 结尾块头部
    PUT(heap_listp + 3 * WSIZE, PACK(0, 1));
    
    if(extend_heap(CHUNKSIZE / WSIZE) == NULL)
        return -1;

    return 0;
}

/*
 * find_fit - 采用首次适配算法, 有合适的(>= asize)的就返回块的bp
 */
static void *find_fit(size_t asize){
    char* hdrp = heap_listp + 3 * WSIZE;        // 第一个块的头部
    while(GET_SIZE(hdrp) != 0){
        // 验证头/脚部一致性，以防有脏数据而误判
        if(GET_ALLOC(hdrp) == 0 && GET_SIZE(hdrp) >= asize && GET_ALLOC(FTRP(hdrp + WSIZE)) == 0)
            return hdrp + WSIZE;        // bp
        hdrp = hdrp + GET_SIZE(hdrp);       // hdrp = hdrp -> next
    }
    return NULL;        // 到结尾块了也没
}

/*
 * place - 将ptr指向的空闲块抽出asize空间装填分配块
 * 如果剩余空间>=最小块大小就分割出来当成另一个空闲块
 * TODO: 前asize装填还是后asize装填呢？哪种方案更优化首次适配？
 */
static void place(void* ptr, size_t asize){
    size_t blk_size = GET_SIZE(HDRP(ptr));      // 原空闲块大小
    if((blk_size - asize) < (2 * DSIZE)){       // 整个块给
        PUT(HDRP(ptr), PACK(blk_size, 1)); 
        PUT(FTRP(ptr), PACK(blk_size, 1));
    }
    else{      // 给起始到asize的空间，然后分割出后面的块
        // 安装后面的块脚部和头部
        PUT(FTRP(ptr), PACK(blk_size - asize, 0));
        PUT(HDRP(ptr + asize), PACK(blk_size - asize, 0));
        // 前asize的块
        PUT(HDRP(ptr), PACK(asize, 1));
        PUT(FTRP(ptr), PACK(asize, 1));
        // 合并切割出来的空闲块
        coalesce(NEXT_BLKP(ptr));
    }
}

/* 
 * mm_malloc - 先在堆中查找是否有空闲块可以分配
 * 如果有，则命中找到的空闲块然后返回块指针
 * 否则就扩展堆，返回新空闲块，如果扩展堆也失败则返回NULL
 */
void *mm_malloc(size_t size)
{
    char* bp;
    size_t asize;
    size_t extendsize;      // 如果没合适的空闲块，要扩展堆的尺寸
    // asize要以块的视角来看，size加上头/脚部的字节数然后向上舍入8倍对齐（size—>payload）
    asize = ALIGN(size + SIZE_T_SIZE);
    
    if((bp = find_fit(asize)) != NULL){     // 在当前堆中找到有合适的空闲块
        place(bp, asize);
        return bp;
    }

    // 新空闲块
    extendsize = MAX(asize, CHUNKSIZE);
    if((bp = extend_heap(extendsize / WSIZE)) == NULL)
        return NULL;
    else{
        place(bp, asize);
        return bp;
    }
}

/*
 * mm_free - 将ptr指向的块释放成空闲状态，然后合并。
 */
void mm_free(void *ptr)
{
    size_t size = GET_SIZE(HDRP(ptr));
    // 更新块边界标记
    PUT(HDRP(ptr), PACK(size, 0));
    PUT(FTRP(ptr), PACK(size, 0));
    coalesce(ptr);
}

/*
 * direct_alloc - 就是原始版的realloc，先malloc 然后搬数据 最后再free
 */
static void *direct_alloc(void *ptr, size_t size){ 
    void *newptr;
    size_t copySize = MIN(size, GET_SIZE(ptr) - DSIZE);
    newptr = mm_malloc(size);
    memcpy(newptr, ptr, copySize);
    mm_free(ptr);
    return newptr;
}

/*
 * merge_blk - 拼接A、B块到A上形成一个大块(必须保证A左邻接于B)，
 * 根据cpFlag决定是否将B中的数据移动到A的起始位，
 * -----Warning-------- 会让大块的中间有一些脏数据（废弃的hdr、ftr）
 * returns: 大块bp指针
 */
static void* merge_blk(void* bpA, void* bpB, size_t size, bool cpFlag){
    size_t copySize;
    size_t blk_sizeA = GET_SIZE(HDRP(bpA)), blk_sizeB = GET_SIZE(HDRP(bpB));
    
    if(cpFlag){
        copySize = MIN(size, blk_sizeB - DSIZE);
        memcpy(bpA, bpB, copySize);
    }

    // 安装大块头脚部
    PUT(HDRP(bpA), PACK(blk_sizeA + blk_sizeB, 1));
    PUT(FTRP(bpA), PACK(blk_sizeA + blk_sizeB, 1));
    
    return bpA;
}

/*
 * mm_realloc - 将ptr指向的已分配块调整到Align(size)大小
 */
void *mm_realloc(void *ptr, size_t size)
{
    if(ptr == NULL)
        return mm_malloc(size);
    if(size == 0){
        mm_free(ptr);
        return NULL;
    }
    size_t round_size = ALIGN(size);     // 注意round_size没包含头脚部
    // 块大小和payload最多可用字节数
    size_t blk_size = GET_SIZE(HDRP(ptr));
    size_t max_payload_size = blk_size - DSIZE;

    if(max_payload_size >= round_size){     // 功能OK
        size_t bias = max_payload_size - round_size;

        if(bias >= 2 * DSIZE)      // 可切割出一块
            place(ptr, round_size + DSIZE);     // 借用place中的else代码，虽然ptr已分配，但并不影响
        else if(bias >= DSIZE){
            bool next_free = (GET_ALLOC(HDRP(NEXT_BLKP(ptr))) == 0) && (GET_SIZE(HDRP(NEXT_BLKP(ptr))) != 0);
            if(next_free){       // 有next块且为空闲块
                char* next_bp = NEXT_BLKP(ptr);
                size_t next_size = GET_SIZE(HDRP(next_bp));
                // 更新next块的bp指针往前移2字
                next_bp = next_bp - DSIZE;
                // 安装新next头部和脚部
                PUT(HDRP(next_bp), PACK(next_size + DSIZE, 0));
                PUT(FTRP(next_bp), PACK(next_size + DSIZE, 0));
                // “缩减”原块到round_size + DSIZE大小
                PUT(HDRP(ptr), PACK(round_size + DSIZE, 1));
                PUT(FTRP(ptr), PACK(round_size + DSIZE, 1));
            }
            // next为分配块 什么也不做
        }

        return ptr;
    }
    else{       // max_payload_size < round_size, 功能不OK，实在改不出来尝试修改fit算法
        bool prev_free = (GET_ALLOC(HDRP(PREV_BLKP(ptr))) == 0) && (GET_SIZE(HDRP(PREV_BLKP(ptr))) != 0);
        bool next_free = (GET_ALLOC(HDRP(NEXT_BLKP(ptr))) == 0) && (GET_SIZE(HDRP(NEXT_BLKP(ptr))) != 0);
        size_t combined_size = 0;       // 块合并后的payload大小
        if(prev_free && !next_free){   // Case:前面空闲后面已分配
            combined_size = GET_SIZE(HDRP(PREV_BLKP(ptr))) + max_payload_size;
            if(combined_size >= round_size){     // 加上前面空闲(整)块则够
                ptr = (char*)merge_blk(PREV_BLKP(ptr), ptr, size, true);
                place(ptr, round_size + DSIZE);       // 大块借用place代码  保证逻辑结构一致 
                return ptr;
            }
        }
        else if(!prev_free && next_free){   // Case:前面已分配后面空闲,与上面类似
            combined_size = GET_SIZE(HDRP(NEXT_BLKP(ptr))) + max_payload_size;
            if(combined_size >= round_size){
                ptr = (char*)merge_blk(ptr, NEXT_BLKP(ptr), size, false);
                place(ptr, round_size + DSIZE);
                return ptr;
            }
        }
        else if(prev_free && next_free){       // Case:前后面均为空闲块
            combined_size += max_payload_size;
            combined_size += GET_SIZE(HDRP(PREV_BLKP(ptr)));
            combined_size += GET_SIZE(HDRP(NEXT_BLKP(ptr)));
            if(combined_size >= round_size){
                // 两次merge，顺序不能乱
                ptr = (char*)merge_blk(ptr, NEXT_BLKP(ptr), size, false);
                ptr = (char*)merge_blk(PREV_BLKP(ptr), ptr, size, true);
                place(ptr, round_size + DSIZE);
                return ptr;
            }
        }
        // return  direct_alloc(ptr, size);        // 无法原地
    }

    return direct_alloc(ptr, size);
}
