# 基本说明

下载好lab材料后，在终端执行`tar -xvf malloclab-handout.tar`我们得到以下的文件：

![image-20240730172156417](..\images\image-20240730172156417.png)

我们只需要编写的是`mm.c`文件，目的是实现一个动态内存分配器（dynamic storage allocator），文档中提到，这是一个**encouraging**的lab，可以实现自己的设计模式。

![image-20240730172651427](..\images\image-20240730172651427.png)

C文件中包含了四个函数，待我们修改或者实现，同时还有可能要定义新的`private static`函数。

```c
/* The return value should be -1 if there was a problem in performing the initialization, 0 otherwise. */
int   mm_init(void);

/* Returns a 8-byte aligned pointer to an allocated block payload of at least size bytes. The entire allocated block should lie within the heap region and should not overlap with any other allocated chunk. */
void  *mm_malloc(size_t size);

/* Frees the block pointed to by ptr. ptr was returned by an earlier call to mm_malloc or mm_realloc and has not yet been freed */
void  mm_free(void *ptr);

/* 1.if ptr is NULL, the call is equivalent to mm_malloc(size);
2.if size is equal to zero, the call is equivalent to mm_free(ptr);
3.changes the size of the memory block pointed to by ptr (the old block) to size bytes and returns the address of the new block.
4.up to the minimum of the old and new sizes. Everything else is uninitialized.
*/
void  *mm_realloc(void *ptr, size_t size);
```

还有一些我们会用到的例程，直接调用，包含在了`memlib.h`中：

```c
/* Expands the heap by positive non-zero integer incr bytes, returns a generic pointer to the first byte of the newly allocated heap area. */
void *mem_sbrk(int incr);
/* Returns a generic pointer to the first byte in the heap. */
void *mem_heap_lo(void);
/* Returns a generic pointer to the last byte in the heap. */
void *mem_heap_hi(void);
/* Returns the current size of the heap in bytes. */
size_t mem_heapsize(void);
/* Returns the system’s page size in bytes (4K on Linux systems). */
size_t mem_pagesize(void);
```

同时还要求我们要在代码调试阶段出一个**堆一致性检查器**（Heap Consistency Checker）：

这个概念本源于数据结构一致性检查器，而这里的意思是说  当我们在程序堆上实现了一些功能后  编写一下函数来反验证是否符合理论定义   然后把错误信息打印出来以便及时发现，这里给出一些验证点。

![image-20240730201540030](..\images\image-20240730201540030.png)

本次lab的结果测试没有一个`ref`程序参考，而是一套新的评分机制，通过使用驱动程序`./mdriver`可以获取到我们代码产生的结果以及评分，而评分规则为：

> - 违反文档中编码规则或者有bug——>**0**分。
>
> - 正确性（_20 points_）：在输入所有`trace`文件中的操作后得到相应正确结果。
>
> - 性能（_35 points_）：`mdriver`会算出两个性能指标，
>
>   - 空间利用率$U$：就是P591讲的峰值利用率公式，尽量减少碎片化以使这个指标接近于1。
>   - 吞吐量$T$：每秒执行的操作数。
>
>   然后得到一个性能评分$P=\omega U+(1-\omega)min(\frac{T}{T_{libc}})$，为了让$P$尽量接近于1，**我们必须在$U$和$T$之间作出权衡**。
>
> - 代码风格（_10 points_）：尽量在函数、标量数据等之前加上注释解释用法、实现，并让`mm_check`功能够完整。
>
> - 附加分（_10 points_）：好的堆一致性检查器（_5 points_）+ 好的程序结构和注释（_5 points_）。

---



# 实验前的问题解决

因为`mm.c`的原始版本已经是一个"simplest but still functionally correct"的解决方案了，所以我们不妨试试先`make`一遍看看能产生什么样的输出，这里注意要先执行以下命令

```shell
sudo apt-get install gcc-multilib
```

这样可以我们的64位机才可以编译出32位程序（根据`make`产生命令中的`-m32`选项可以看到是将`mdriver.c`编译成32位程序）

然后就显示以下错误：

![image-20240731103409690](..\images\image-20240731103409690.png)

查了一下发现是缺失trace文件并且`TRACEDIR`路径需要修改。

我们可以在这个链接中获取缺失的11个`trace`文件：[MallocLab 完整traces Github 仓库地址][https://github.com/Ethan-Yan27/CSAPP-Labs/tree/master/yzf-malloclab-handout/traces]。

接着再将这些文件移动到自己新建的一个`traces`文件夹里（可选）。

为了使操作统一化，我们将handout里的`short1~2-bal.rep`文件也搬到这个文件夹里，于是

![image-20240730221802010](..\images\image-20240730221802010.png)

相应地再去修改`config.h`里的读取trace文件目录：

```C
#define TRACEDIR "存放所有trace文件的绝对路径"
```

重新编译后执行`./mdriver -V`，可以看到以下结果，这时候就可以正式开始Code了

![image-20240731103722871](..\images\image-20240731103722871.png)

---



# 隐式空闲链表-标准化规定

写这个标题是为了提醒自己编码时容易忽略的点：

- 堆按8字节对齐
- 一个字(word)定义为4字节
- 我们仍然是使用隐式空闲链表来管理堆中的块（以书上的demo为出发点），最小块为16字节（即`2 * DSIZE`），空闲块和已分配块都要有header和footer

![image-20240731124704421](..\images\image-20240731124704421.png)

- header和footer本质当成**1个字**大小整型数据

- 为了方便指针按单字节偏移，大部分时候强转成`char*`，这样指针单次偏移量为1 byte
- 函数内每遇到空闲块或刚释放的块时，都需要`coalesce`一下，从而**降低外部碎片的可能性**
- 每次通过`PUT`宏对`HDRP(bp)`上的`size`进行修改后，影响会传递给`FTRP(bp)`，也就是`FTRP(bp)`得到的指针发生改变。

----



# stage 1. mm_init() & mm_malloc() & mm_free()

## 函数实现

函数里用到的一些宏定义指针运算可以参考书上demo，

- `mm_init()`：

```c
/*
 * bp对应空闲块或刚刚释放的块时候
 * 根据四种情况分别将当前块与前/后块合并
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
        PUT(HDRP(bp), PACK(new_size, 0));       // 这一步后GET_SIZE的值变化引发FTRP变化
        PUT(FTRP(bp), PACK(new_size, 0));
        return bp;
    }
    else if(!prev_alloc && next_alloc){ // case 3, 合并前面
        size_t prev_size = GET_SIZE(FTRP(PREV_BLKP(bp)));
        new_size += prev_size + size;
        // 更新当前块的脚部和前面块的头部
        PUT(FTRP(bp), PACK(new_size, 0));
        PUT(HDRP(PREV_BLKP(bp)), PACK(new_size, 0));
        return PREV_BLKP(bp);
    }
    else{       // case 4, 两面合并
        size_t ne_size = GET_SIZE(HDRP(NEXT_BLKP(bp)));
        size_t prev_size = GET_SIZE(FTRP(PREV_BLKP(bp)));
        new_size += prev_size + size + ne_size;
        // 更新前面块的头部和后面块的脚部
        PUT(HDRP(PREV_BLKP(bp)), PACK(new_size, 0));
        PUT(FTRP(NEXT_BLKP(bp)), PACK(new_size, 0));
        return PREV_BLKP(bp);
    }
}

/*
 * 按words个字来扩展堆，然后返回合并后的块指针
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
```

其中`extend_heap`扩展堆时为了能再次保证双字对齐，用一点trick，也就是下图中的一个原理：

![IMG_20240731_140254_edit_54188007474022](..\images\IMG_20240731_140254_edit_54188007474022.jpg)

- `mm_malloc()`

```c
/*
 * find_fit - 采用首次适配算法, 有合适的(>= asize)的就返回块的bp
 */
static void *find_fit(size_t asize){
    char* hdrp = heap_listp + 3 * WSIZE;        // 第一个块的头部
    while(GET_SIZE(hdrp) != 0){
        if(GET_ALLOC(hdrp) == 0 && GET_SIZE(hdrp) >= asize)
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
        // 后面的块
        PUT(FTRP(ptr), PACK(blk_size - asize, 0));
        PUT(HDRP(ptr + asize), PACK(blk_size - asize, 0));
        // 前asize的块
        PUT(HDRP(ptr), PACK(asize, 1));
        PUT(FTRP(ptr), PACK(asize, 1));
        // 合并切割出来的空闲块
        coalesce(ptr + asize);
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
    extendsize = MAX(asize, CHUNCKSIZE);
    if((bp = extend_heap(extendsize / WSIZE)) == NULL)
        return NULL;
    else{
        place(bp, asize);
        return bp;
    }
}
```

- `mm_free()`：

```c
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
```

## stage 1 性能测试

前面trace0~8只有`malloc`和`free`两类操作，针对测试可以看到没问题，再接着写`realloc`

![image-20240731171659764](..\images\image-20240731171659764.png)

---



# stage 2. realloc()

## 函数实现

**semantics**：

先将size转换—>`round_size=ALIGN(size)`，因为在堆上进行操作，保持转换后仍双字对齐，

可以分析出，对于当前块，如果还有一些内部碎片，使得即使扩展到size也不会超出块的话(max_payload_size >= round_size)，

考虑**减轻内部碎片化**，根据max_payload_size和round_size之间的差距：

> 1. 如果太大(差距>=最小块的大小)，后边剩下的空间可以单独成空闲块，切割下来，并`coalesce`一下。就像下面：
>
>    ![IMG_20240731_205034_edit_66207393754479](..\images\IMG_20240731_205034_edit_66207393754479.jpg)
>
> 2. 如果差距为8~16，如果有next块且为空闲块的话，这后边剩下的空间可以切出**双字**来，将这**双字移给next块**，就像下图这样，能减少外部碎片的严重程度，但next块为已分配块的话，什么也不做。
>
>    ![image-20240731211057807](..\images\image-20240731211057807.png)
>
> 3. 如果差距过小(<8)，什么也做不了，任其成内部碎片。

-----

而如果明显块已经支撑不了size空间了(max_payload_size < round_size)，就需要进行附近扩充或者分配新块，

> 1. 如果`ptr`前后面的块均是已分配块，那么无法就地扩充，因为由计算知前面块的内部碎片(<8)不足以给当前块需要的扩充量(8的倍数)使用，而后面的块开头就有数据，不能占据，故**分配新块**。
> 2. 如果前后面块中至少一个是空闲块，考虑加上这个（些）空闲块，能达到`round_size`则按**附近扩充**；否则又是**分配新块**。
>

感觉如此分析也没啥问题，**既把$util$分数给提升了，也免去`find_fit`新块带来的时间开销，进而提升$thru$分数**，可就是实现出来一直显示错误`"mm_realloc did not preserve the data from old block"`，最后也没调试出使之功能正确（空悲切）😓😓...

还是贴上该情况下映射出来的代码吧：

```c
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

//realloc
    if ...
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
...
```

----

最后优化还是改为...





# (~~不算行的~~)评分测试

得到以下结果：



