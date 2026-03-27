/* 
 * CS:APP Data Lab 
 * 
 * LuoBJay
 * 
 * bits.c - Source file with your solutions to the Lab.
 *          This is the file you will hand in to your instructor.
 *
 * WARNING: Do not include the <stdio.h> header; it confuses the dlc
 * compiler. You can still use printf for debugging without including
 * <stdio.h>, although you might get a compiler warning. In general,
 * it's not good practice to ignore compiler warnings, but in this
 * case it's OK.  
 */

#if 0
/*
 * Instructions to Students:
 *
 * STEP 1: Read the following instructions carefully.
 */

You will provide your solution to the Data Lab by
editing the collection of functions in this source file.

INTEGER CODING RULES:
 
  Replace the "return" statement in each function with one
  or more lines of C code that implements the function. Your code 
  must conform to the following style:
 
  int Funct(arg1, arg2, ...) {
      /* brief description of how your implementation works */
      int var1 = Expr1;
      ...
      int varM = ExprM;

      varJ = ExprJ;
      ...
      varN = ExprN;
      return ExprR;
  }

  Each "Expr" is an expression using ONLY the following:
  1. Integer constants 0 through 255 (0xFF), inclusive. You are
      not allowed to use big constants such as 0xffffffff.
  2. Function arguments and local variables (no global variables).
  3. Unary integer operations ! ~
  4. Binary integer operations & ^ | + << >>
    
  Some of the problems restrict the set of allowed operators even further.
  Each "Expr" may consist of multiple operators. You are not restricted to
  one operator per line.

  You are expressly forbidden to:
  1. Use any control constructs such as if, do, while, for, switch, etc.
  2. Define or use any macros.
  3. Define any additional functions in this file.
  4. Call any functions.
  5. Use any other operations, such as &&, ||, -, or ?:
  6. Use any form of casting.
  7. Use any data type other than int.  This implies that you
     cannot use arrays, structs, or unions.

 
  You may assume that your machine:
  1. Uses 2s complement, 32-bit representations of integers.
  2. Performs right shifts arithmetically.
  3. Has unpredictable behavior when shifting if the shift amount
     is less than 0 or greater than 31.


EXAMPLES OF ACCEPTABLE CODING STYLE:
  /*
   * pow2plus1 - returns 2^x + 1, where 0 <= x <= 31
   */
  int pow2plus1(int x) {
     /* exploit ability of shifts to compute powers of 2 */
     return (1 << x) + 1;
  }

  /*
   * pow2plus4 - returns 2^x + 4, where 0 <= x <= 31
   */
  int pow2plus4(int x) {
     /* exploit ability of shifts to compute powers of 2 */
     int result = (1 << x);
     result += 4;
     return result;
  }

FLOATING POINT CODING RULES

For the problems that require you to implement floating-point operations,
the coding rules are less strict.  You are allowed to use looping and
conditional control.  You are allowed to use both ints and unsigneds.
You can use arbitrary integer and unsigned constants. You can use any arithmetic,
logical, or comparison operations on int or unsigned data.

You are expressly forbidden to:
  1. Define or use any macros.
  2. Define any additional functions in this file.
  3. Call any functions.
  4. Use any form of casting.
  5. Use any data type other than int or unsigned.  This means that you
     cannot use arrays, structs, or unions.
  6. Use any floating point data types, operations, or constants.


NOTES:
  1. Use the dlc (data lab checker) compiler (described in the handout) to 
     check the legality of your solutions.
  2. Each function has a maximum number of operations (integer, logical,
     or comparison) that you are allowed to use for your implementation
     of the function.  The max operator count is checked by dlc.
     Note that assignment ('=') is not counted; you may use as many of
     these as you want without penalty.
  3. Use the btest test harness to check your functions for correctness.
  4. Use the BDD checker to formally verify your functions
  5. The maximum number of ops for each function is given in the
     header comment for each function. If there are any inconsistencies 
     between the maximum ops in the writeup and in this file, consider
     this file the authoritative source.

/*
 * STEP 2: Modify the following functions according the coding rules.
 * 
 *   IMPORTANT. TO AVOID GRADING SURPRISES:
 *   1. Use the dlc compiler to check that your solutions conform
 *      to the coding rules.
 *   2. Use the BDD checker to formally verify that your solutions produce 
 *      the correct answers.
 */


#endif
//1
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
//2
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
//3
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
//4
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
//float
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
