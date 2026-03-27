前言：由于Linux系统下的中文输入法暂时懒得搞出来，先暂时用英文写注释8，好家伙直接边写代码边复习英语φ(゜▽゜*)♪。

---

[toc]

----



# phase 1：bitXor()

看注释

```c
/* 
 * bitXor - x^y using only ~ and & 
 *   Example: bitXor(4, 5) = 1
 *   Legal ops: ~ &
 *   Max ops: 14
 *   Rating: 1
 */
int bitXor(int x, int y) {
	// According to pg.39
	// Essence: 'x^y' equals '(x & ~y) | (y & ~x)' 
	// Use De Morgan's Law: '() | ()' equals '~(~() & ~())' 
	return ~(~(x & ~y) &  ~(y & ~x));
}
```

---



# phase 2：tmin()

看注释

```c
/* 
 * tmin - return minimum two's complement integer 
 *   Legal ops: ! ~ & ^ | + << >>
 *   Max ops: 4
 *   Rating: 1
 */
int tmin(void) {
	// TMin_32 = 10...0(31*0) = -2e-31
	return 1 << 31;
}
```

---



# phase 3：isTmax()

看注释

```c
/*
 * isTmax - returns 1 if x is the maximum, two's complement number,
 *     and 0 otherwise 
 *   Legal ops: ! ~ & ^ | +
 *   Max ops: 10
 *   Rating: 1
 */
int isTmax(int x) {
	// TMax_32 = 011...1(31*1) = 2e31 - 1
	// '+ 1' => overflow => sign changes from 0 to 1 strictly
	return ((x + 1 >> 31) & 1) & ((x >> 31) ^ 1);
}
```

---



# phase 4：allOddBits()

看注释

```c
/* 
 * allOddBits - return 1 if all odd-numbered bits in word set to 1
 *   where bits are numbered from 0 (least significant) to 31 (most significant)
 *   Examples allOddBits(0xFFFFFFFD) = 0, allOddBits(0xAAAAAAAA) = 1
 *   Legal ops: ! ~ & ^ | + << >>
 *   Max ops: 12
 *   Rating: 2
 */
int allOddBits(int x) {
	// extract x's all odd-numbered bits, if x & 0xAAAAAAAA == 0xAAAAAAAA, x satisfies
	// determine whether x equals y => !(x ^ y) because !0 gives 1, !other gives 0
	return !((x & 0xAAAAAAAA) ^ 0xAAAAAAAA);
}
```

---



# phase 5：negate()

看注释

```c
/* 
 * negate - return -x 
 *   Example: negate(1) = -1.
 *   Legal ops: ! ~ & ^ | + << >>
 *   Max ops: 5
 *   Rating: 2
 */
int negate(int x) {
	return ~x + 1;
}
```

---



# phase 6：isAsciiDigit()

> 观察出一般性的规律 0x30-0x39:
> 110000
> 110001
> 110010
> 110011
> 110100
> 110101
> 110110
> 110111
> ——>110xxx 要求x >> 3的后三位为110（其实就是要求＝110）或者是以下情况：
> 111000
> 111001
> ——>11100x 要求x >> 1的后五位为11100（其实就是要求＝11100）。注意这里110、11100最高位仍然是0哈，只是为了方便略去前面的20多个0。
> 最后将两种情况做一个'|'运算

```c
/* 
 * isAsciiDigit - return 1 if 0x30 <= x <= 0x39 (ASCII codes for characters '0' to '9')
 *   Example: isAsciiDigit(0x35) = 1.
 *            isAsciiDigit(0x3a) = 0.
 *            isAsciiDigit(0x05) = 0.
 *   Legal ops: ! ~ & ^ | + << >>
 *   Max ops: 15
 *   Rating: 3
 */
int isAsciiDigit(int x) {
	// (110)_2 = (6)_10 and (11100)_2 = (28)_10
	int expr1 = !(x >> 3 ^ 6);
	int expr2 = !(x >> 1 ^ 28);
	return expr1 | expr2;
}
```

---



# phase 7：conditional()

看注释

```c
/* 
 * conditional - same as x ? y : z 
 *   Example: conditional(2,4,5) = 4
 *   Legal ops: ! ~ & ^ | + << >>
 *   Max ops: 16
 *   Rating: 3
 */
int conditional(int x, int y, int z) {
	// x plays as a 0/1-flag => y * flag + z * (1 - flag)
	// '* flag': '& 0XFFFFFFFF' or is '& 0x00000000'
	// '!' changes x to 0/1(opposite),  '<< 31 >> 31' gives 0xFFFFFFFF/0x000000000
	int flag = !x << 31 >> 31;
	return (y & ~flag) + (z & flag);
}
```

---



# phase 8：isLessOrEqual()

这里本来已经想到了在一般情况通过判断`y + (~x + 1)`是否`>= 0`(利用符号位的检查)来实现，但还有特例是`x`或者`y`在等于$$TMin_{32}$$时上述式会变得不适用，需针对该情况再寻一个判断式，然后就把自己绕进去了（总想着怎么去解决溢出的问题/(ㄒoㄒ)/）。

于是这里参考了一下别人的思路，其实可以

> 1. 对`x`和`y`的符号先直接进行检查，很明显，若它们为`'-'和'+'`的话可直接返回1。
>
> 2. 若符号相同的前提下，则再判断`y + (~x + 1)`是否`>= 0`。
>
> 于是得到表达式`(isDifferSign & signx) | (expr2 & !isDifferSign)`，此时可以惊奇地发现，若`x`和`y`的符号满足`'+'和'-'`的话通过上述表达式运算后返回的是0！则情况考虑完备

```c
/* 
 * isLessOrEqual - if x <= y  then return 1, else return 0 
 *   Example: isLessOrEqual(4,5) = 1.
 *   Legal ops: ! ~ & ^ | + << >>
 *   Max ops: 24
 *   Rating: 3
 */
int isLessOrEqual(int x, int y) {
	// 1.y + (-x) >= 0 ? => check the sign-bit
	// when signx=1, signy=0 => directly returns 1
	// 2.if passes first condition, it says x y conform to 'samesign' or '+ and -'
	// but 'y - x' only fits samesign
	int signx = x >> 31 & 1;
	int signy = y >> 31 & 1;
	int isDifferSign = signx ^ signy;
	int expr2 = !((y + (~x + 1)) >> 31 & 1);
	return (isDifferSign & signx) | (expr2 & !isDifferSign);
}
```

---



# phase 9：logicalNeg()

太菜辣太菜辣  这里头都抓破了硬想不来=>于是参考了一下其他博客，再自己又整理了一下思路QAQ：

由于input 0返回1，input 0以外的数返回0，所以就要求我们找找0能够和其他数区分开来的一个特性——>那就是0的和0的相反数**最高位（符号位）**都是0，而其他数为两种情况1. 与其相反数的符号位分布为一个'0'和一个'1'、2.＝$TMin_{32}$（比较特殊，相反数也是自己）。

于是可以看到，对于`x`，进行`x | (~x + 1)`操作后便可通过符号位知道`x`属于哪一类情况，显然若符号位为0——>判断出`x等于0`，若符号位为1——>判断出`x等于其他数`（也包含了$TMin_{32}$，因为`1...|1...=1...`）。

再就是将该条件转换为0/1，将符号位取出来后（1位）与1进行异或，便实现`sign0 -> 1`、`sign1-> 0`这两种结果，达到输出要求。

```c
/* 
 * logicalNeg - implement the ! operator, using all of 
 *              the legal operators except !
 *   Examples: logicalNeg(3) = 0, logicalNeg(0) = 1
 *   Legal ops: ~ & ^ | + << >>
 *   Max ops: 12
 *   Rating: 4 
 */
int logicalNeg(int x) {
	// determine by sign's change
	return ((x | (~x + 1)) >> 31 & 1) ^ 1;
}
```

---



# phase 10：howManyBits()

> 分析例子：
>
> 12 = 0...1100=01100（5bit）
>
> 298 = 0...100101010 = 0100101010（10bit）
>
> -5=1...1011=1011（4bit）
>
> -1 = 1...1 = 1（1bit）

ok到这就over了，没思路了~~   实现不出来啊啊啊啊啊啊艹😵/(ㄒoㄒ)/... ...

依旧是参考佬们的博客hhhh，下面是自己大概总结出来的一点思路：

> 观察法可得：
>
> 对于正数，假设`idx`表示为`1`的**最高权重**的位置，需要的位数为`idx + 1`。
>
> 而对于负数`x`，将`x`取`'~'`，仍用`idx`表示此时`1`的最高权重的位置，需要的为数仍为`idx + 1`。
>
> 这里`idx`从右到左，1开始。

接下来任务就是找到`idx`，利用二分查找的思想，先判断高16位是否存在1，如果存在1的话，就在高16位上寻找1；如果高16位不存在1，那就去低16位寻找。接着又先在“16位区间”中的高8位寻找，找不到就在低8位寻找...   就这样折半下去，直到区间长度变为1停止。

这个function里很多实现步骤还蛮考细节的，不好描述多看多体会吧。

```c
/* howManyBits - return the minimum number of bits required to represent x in
 *             two's complement
 *  Examples: howManyBits(12) = 5
 *            howManyBits(298) = 10
 *            howManyBits(-5) = 4
 *            howManyBits(0)  = 1
 *            howManyBits(-1) = 1
 *            howManyBits(0x80000000) = 32
 *  Legal ops: ! ~ & ^ | + << >>
 *  Max ops: 90
 *  Rating: 4
 */
int howManyBits(int x) {
	// if pos(x) ^ 00000000 -> x, else neg(x) ^ FFFFFFFF -> ~x
	// cntN: if high N bit contains 1, cntN equals N; else 0
	// x >> cntN: if contains, transfer x into high N range;
	// else not changed, then next steps into low N range
	int cnt16, cnt8, cnt4, cnt2, cnt1, cnt0;
	int sign = x >> 31;
	x = x ^ sign;
	cnt16 = !!(x >> 16) << 4;
	x = x >> cnt16;
	cnt8 = !!(x >> 8) << 3;
	x = x >> cnt8;
	cnt4 = !!(x >> 4) << 2;
	x = x >> cnt4;
	cnt2 = !!(x >> 2) << 1;
	x = x >> cnt2;
	cnt1 = !!(x >> 1);
	x = x >> cnt1;
	cnt0 = x;   	// x now only has 1 effective bits

	return (cnt16 + cnt8 + cnt4 + cnt2 + cnt1 + cnt0) + 1;
}
```

----



# phase 11：floatScale2()

- 对于比较一般的情况，即规格化数：由公式$V=(-1)^s×M×2^E$，所以要想$V×2$，最直观地就是让$2^E×2$，也就是让$E+1$，最终的实现就是在$exp$编码上$+1$。
- 对于非规格化数，此时若去动$exp$则**视作规格化处理**，显然不合法，所以需要通过`M << 1`来实现，巧妙的一点是如果$frac$上的1移动到了$exp$上，刚好从非规格化到规格化过渡，且结果合理。
- 对于特殊值，直接返回`uf`自身；如果是因为从规格化数的`uf`在$E+1$后变成特殊值，返回$∞$（注意要跟`uf`同号）。

```c
/* 
 * floatScale2 - Return bit-level equivalent of expression 2*f for
 *   floating point argument f.
 *   Both the argument and result are passed as unsigned int's, but
 *   they are to be interpreted as the bit-level representation of
 *   single-precision floating point values.
 *   When argument is NaN, return argument
 *   Legal ops: Any integer/unsigned operations incl. ||, &&. also if, while
 *   Max ops: 30
 *   Rating: 4
 */
unsigned floatScale2(unsigned uf) {
	// extract s, exp, frac by masked code
	unsigned s = uf & 0x80000000;
	unsigned exp = (uf & 0x7F800000);
	unsigned frac = uf & (~0xFF800000);
	if(exp >> 23 == 255)	return uf;	// special value
	if(exp >> 23 == 254)	return 0x7F800000 | s;	 // same-sign inf
	if(!exp)	return frac << 1 | s;	 // unormalized
	return uf + (1 << 23);	// normalized
}
```

----



# phase 12：floatFloat2Int()

这里真的是炸，又给自己绕进去了，已经是半夜2:35了不想了碎觉了ㄟ( ▔, ▔ )ㄏ...

贴上一个佬的思路吧：[CSAPP实验一：DataLab](https://blog.csdn.net/m0_51171995/article/details/129548381)。等后面有时间了再来细琢磨这道。

```c
/* 
 * floatFloat2Int - Return bit-level equivalent of expression (int) f
 *   for floating point argument f.
 *   Argument is passed as unsigned int, but
 *   it is to be interpreted as the bit-level representation of a
 *   single-precision floating point value.
 *   Anything out of range (including NaN and infinity) should return
 *   0x80000000u.
 *   Legal ops: Any integer/unsigned operations incl. ||, &&. also if, while
 *   Max ops: 30
 *   Rating: 4
 */
int floatFloat2Int(unsigned uf) {
	// Reference to: https://blog.csdn.net/m0_51171995/article/details/129548381
	unsigned s = uf & (1 << 31);
	int exp = (uf & 0x7f800000) >> 23;
	unsigned frac = uf & (~0xff800000);
	
	int E = exp - 127;
	unsigned M = frac | (1 << 23);
	int V = (E > 23 ? M << (E - 23) : M >> (23 - E));

	if(exp == 255 || E > 31) return 0x80000000u;
	if(E < 0) return 0;
	if(s) V *= -1;
	return V;
}
```



# phase 13：floatPower2()

由于可以将$x$视作$E(=e-127)$，很显然有以下关系

- 当$x>127$时，过大超出表示范围，返回$\rightarrow+INF$。

- 当$x$在范围$[-126, 127]$时，通过**调整$exp$的编码**可以表出。
- 当$x<-126$时，过小不能精确表示，返回$\rightarrow0$。

```c
/* 
 * floatPower2 - Return bit-level equivalent of the expression 2.0^x
 *   (2.0 raised to the power x) for any 32-bit integer x.
 *
 *   The unsigned value that is returned should have the identical bit
 *   representation as the single-precision floating-point number 2.0^x.
 *   If the result is too small to be represented as a denorm, return
 *   0. If too large, return +INF.
 * 
 *   Legal ops: Any integer/unsigned operations incl. ||, &&. Also if, while 
 *   Max ops: 30 
 *   Rating: 4
 */
unsigned floatPower2(int x) {
	if(x > 127)		return 0x7F800000;	// +INF
	if(x >= -126)		return (x + 127) << 23;	// normalized
	else		return 0;	// too small

}
```

---



# ❀完结撒花❀

分数：

![63971928f7008b59a7426f14f1ab9201](../images/63971928f7008b59a7426f14f1ab9201.png)

一点总结：

网上试了各种用快捷键在Linux下把vim里面的内容复制到Windows上的方法，但都不行，这里自己试出了另一种方法，即可以先在终端里`cat`一遍文件然后就可以像软件里右键复制即可，这样格式化的文本才会真正到主机上的剪贴板。

![image-20240709032023596](../images/image-20240709032023596.png)