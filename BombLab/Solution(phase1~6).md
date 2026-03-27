[toc]

---

# 实验前的准备

在`wget`完实验资源后，打开官方的文档可以看到通篇都是在强调学会用`gdb`调试的重要性

![bab3354352270841b232be9b2bb71ff1](../images/bab3354352270841b232be9b2bb71ff1.png)

自然首先就是下载`gdb`（这里已经安装好了）：

![30b4e4c723d8f0320c03a2ba260c8d08](../images/30b4e4c723d8f0320c03a2ba260c8d08.png)

这里先提一点，不得不说本次lab将数据藏得太深，很多时候需要有自己先有一个预判  这时候就必须得靠`gdb`调试查看藏在寄存器、内存里的变量从而验证后  才能接着进行下一步。

如果对`gdb`调试不熟悉的话可以先看cmu官网上的快速入门手册：[Beej's Quick Guide to GDB](https://beej.us/guide/bggdb/)。



------------------------

我们主要的任务就是进行“拆弹”，所谓“拆弹”实际上就是找到每个`phase`预设的正确字符串，而验证结果就是在执行`bomb`文件通过输入字符串的方式（手动输入or文件输入）。由于还没解密，下面就是一个输入错误使得炸弹引爆的例子：

![334397501a6746b33e6958f0e5d3d422](../images/334397501a6746b33e6958f0e5d3d422.png)

由于`bomb`是个可执行文件（黑盒子），里面是一堆乱码

![image-20240713112632719](../images/image-20240713112632719.png)

为了弄清楚它的程序逻辑，利用命令

```shell
root@ubuntu:/home/lbj/Desktop/labs/BombLab/bomb# objdump -d bomb > bomb.asm
```

将其**反汇编到**`bomb.asm`文件中，`.asm`实际上就是一种汇编语言源文件。

进入查看到以下内容：

![80c8e7fb51f20e6d8ff7c5efee293c2f](../images/80c8e7fb51f20e6d8ff7c5efee293c2f.png)

我们当然关心的是带有例如`main`、`phasexxx`等标识的数据，所以在一般模式下`/phase`查找到了`phase`等源码：

![6f6c78225be59788cdca748451eaab2c](../images/6f6c78225be59788cdca748451eaab2c.png)

----



# phase_1

首先来解读一下`phase_1`的含义：

```assembly
0000000000400ee0 <phase_1>:
  400ee0:       48 83 ec 08             sub    $0x8,%rsp		;栈指针向下移动8字节，用来分配存储空间
  400ee4:       be 00 24 40 00          mov    $0x402400,%esi	;将常数值0x402400存到%esi寄存器里
  400ee9:       e8 4a 04 00 00          callq  401338 <strings_not_equal>	;调用一下strings_not_equal函数，从名字不难看出应该是比较一下两个字符串是否（不）相等
  400eee:       85 c0                   test   %eax,%eax	;测试结果值，可能是上面函数调用后的结果
  400ef0:       74 05                   je     400ef7 <phase_1+0x17>		;if == 0，直接跳转到400ef7也就是add那一段代码
  400ef2:       e8 43 05 00 00          callq  40143a <explode_bomb>		;否则执行explode_bomb函数，估计打印出BOOM！！！就是在这里
  400ef7:       48 83 c4 08             add    $0x8,%rsp		;栈指针向上移动8字节，回收存储空间
  400efb:       c3                      retq		;Return

```

好了，通过注释大概也能理清程序的逻辑了，为了不让`explode_bomb函数`执行，肯定是想让`%rax`里的结果为0，也就是期望`strings_not_equal`的结果返回0。

还可以观察到的一点就是程序为啥要无端往`%esi`（函数第2个参数）里压入一个值呢，那很可能答案就跟这个寄存器有关，而`0x402400`很像一个**内存的地址值**，猜测在内存的某个地方，存着phase1的正确字符串值。

![image-20240709144739237](../images/image-20240709144739237.png)

循着思路，我们可以在第三行指令执行之后，来看看内存地址`0x402400`里到底存了个什么东西，于是调用`gdb`，在第四行指令执行处建立一个断点（因为到这停下时第三行传送数据完毕），利用数据断点`b *<address>`可以在程序地址\<address\>处设置，接着又执行一遍

![image-20240709150153789](../images/image-20240709150153789.png)

可以看到此时程序停止，我们打印出`%esi`所指示地址的内容，看看是不是会有点线索，在这里用到了`gdb`查看**内存某地址处**的内容指令：

> `x/格式 <address>` :   内存储器寻址，访问地址\<address\>处的内容，并以格式打印输出。
>
> 这里的address可以是直接给出的十六进制表示也可以是（假设）存着有效地址值的寄存器（注意`gdb`里用`$`而不用`%`表示寄存器）。
>
> 这里的格式可以是`s`字符串（数组），`d`十进制，`x`十六进制，同时还可以加`b、h、w、g`（分别对应指令的b、w、l、q）来控制字节数，默认为`w`。
>
> 更详细的介绍看：[GDB X命令详解](https://blog.csdn.net/u013985241/article/details/89169007)。

![image-20240709151405393](../images/image-20240709151405393.png)

随后我们惊奇地发现，该地方确实存了一个有意义的字符串`"Border relations with Canada have never been better."`，那么极有可能是正确答案，保存下来。

删除断点，重新执行一遍，将刚刚获取到的字符串输入进去：

![image-20240709151740525](../images/image-20240709151740525.png)

发现结果无意外地对了！打印出跟官方文档Correct answer一样的提示。OK拿下

---



# phase_2

老规矩，又是将`phase_2`源码拉出来先分析一波

```assembly
0000000000400efc <phase_2>:
  400efc:       55                      push   %rbp		;callee saved
  400efd:       53                      push   %rbx		;callee saved
  
  400efe:       48 83 ec 28             sub    $0x28,%rsp	;栈指针下移开辟40字节空间
  400f02:       48 89 e6                mov    %rsp,%rsi	;栈顶地址值传给%rsi
  400f05:       e8 52 05 00 00          callq  40145c <read_six_numbers>	;调用函数read_six_numbers
  400f0a:       83 3c 24 01             cmpl   $0x1,(%rsp)	;比较(%rsp):1
  400f0e:       74 20                   je     400f30 <phase_2+0x34>	;if ==  跳转到400f30处
  400f10:       e8 25 05 00 00          callq  40143a <explode_bomb>	;否则引爆炸弹
  400f15:       eb 19                   jmp    400f30 <phase_2+0x34>	;直接跳转到400f30处
  -----------------------接下来就是一个循环了-----------------------
  400f17:       8b 43 fc                mov    -0x4(%rbx),%eax		;间接寻址到(%rbx-4)处的内容然后放到结果%eax里
  400f1a:       01 c0                   add    %eax,%eax		;把%eax的内容×2
  400f1c:       39 03                   cmp    %eax,(%rbx)		;比较(%rbx):%eax
  400f1e:       74 05                   je     400f25 <phase_2+0x29>	;if ==  跳转到400f25处
  400f20:       e8 15 05 00 00          callq  40143a <explode_bomb>	;否则引爆炸弹
  400f25:       48 83 c3 04             add    $0x4,%rbx		;%rbx里的地址偏移+4
  400f29:       48 39 eb                cmp    %rbp,%rbx	;比较%rbx:%rbp
  400f2c:       75 e9                   jne    400f17 <phase_2+0x1b> 	;if !=  回跳到400f17处
  400f2e:       eb 0c                   jmp    400f3c <phase_2+0x40>	;结束循环条件：%rbx内地址==%rbp指示的那个地址了，退出循环
  -----------------------循环的条件设置-----------------------
  400f30:       48 8d 5c 24 04          lea    0x4(%rsp),%rbx	;地址%rsp+4传给%rbx
  400f35:       48 8d 6c 24 18          lea    0x18(%rsp),%rbp	;地址%rsp+24传给%rbp
  400f3a:       eb db                   jmp    400f17 <phase_2+0x1b>	;直接回跳到400f17处的那条mov指令
  
  400f3c:       48 83 c4 28             add    $0x28,%rsp	;到这就是退出循环了，回收临时空间
  400f40:       5b                      pop    %rbx		;callee saved
  400f41:       5d                      pop    %rbp		;callee saved
  400f42:       c3                      retq		;Return

```

呃...到这来都被绕乱了，先再看看“读取六个数字函数”的源码能不能找到点线索吧：

![image-20240709170618981](../images/image-20240709170618981.png)

前面805~813行主要还是一些存数取数操作，可能跟我们输入数字后有关。

直到第814行有了转机，我们看到又有一个将立即数`0x4025c3`存到寄存器`%esi`（函数第二个参数）的操作，沿用phase_1的思路，在下一行打上断点来看看内存`0x4025c3`存着什么内容：

![image-20240709174900784](../images/image-20240709174900784.png)

可以看到，这并不是答案，而是（能推断）下面`scanf`接收的标准化字符串格式，也就是要求我们输入数据以**6个整数且空格隔开**的格式，那么这一步就是个验证输入格式的步骤。

再回到`phase_2`，调用`read_six_numbers`后紧接着比较了内存中栈顶地址的内容`(%rsp)`与$1$是否相等，如果不等直接引爆炸弹。

据此，可见`(%rsp)`就是检测输入数据的起点，我们输入的整数能够控制`(%rsp)`，（也推测`read_six_numbers`可能把输入流放到了`(%rsp)`开头以及后面），这就要求**第一个数字要能跟$1$匹配**。

接着往下读可以看到是一个循环，终止地址在`%rsp + 24`，每次循环字节数`+ 4`可以看出，确实是需要`int`型变量，转义后能理解到仍然是在做一个**数字检测任务**，寄存器`%rbx`存放着`i`，由下面几行可以看出每次都是判断条件：`2 × M[%rbx - 4]`和`M[%rbx]`的值是否相等。

![image-20240709180741804](../images/image-20240709180741804.png)

也可以翻译成以下C代码：

```c
int nums[6];		// 六整数型数组  刚好6*4=24字节，&nums[0]是%rsp
nums[0] = 1;	//从cmp推断出
int *p = &nums[1], *pend = &nums[5];	//%rsp + 4 -> p，%rsp + 24 -> nend
while(true){
    if(*p != *(p - 1) * 2)		BOOM;		// Compare %eax ×2 : (%rbx - 4)
    p ++;		// 自增%rbx + 4
    if(p == pend)		break;		//if %rbx == %rbp
}
```

显然，最终效果就是判断我们输入的整数序列是不是个数列，开头为1，后面以二倍形式展开，6个整数就是

> 1 2 4 8 16 32

将此作为phase_2的密码带回试试：

![image-20240709181618849](../images/image-20240709181618849.png)

OK正确反馈，拿下！

----



# phase_3

相比于前面两个phase，`phase_3`基本无外调函数，纯指令量够大。老样子先上一些重要步骤的翻译：

```assembly
 383 0000000000400f43 <phase_3>:
 384   400f43:       48 83 ec 18             sub    $0x18,%rsp
 385   400f47:       48 8d 4c 24 0c          lea    0xc(%rsp),%rcx		;%rcx(~param4): M[%rsp + 12]
 386   400f4c:       48 8d 54 24 08          lea    0x8(%rsp),%rdx		;%rdx(~param3): M[%rsp + 8]
 387   400f51:       be cf 25 40 00          mov    $0x4025cf,%esi
 388   400f56:       b8 00 00 00 00          mov    $0x0,%eax			;set 0
   
 389   400f5b:       e8 90 fc ff ff          callq  400bf0 <__isoc99_sscanf@plt>
 390   400f60:       83 f8 01                cmp    $0x1,%eax
 391   400f63:       7f 05                   jg     400f6a <phase_3+0x27>	;if %eax > 1, pass the bomb
 392   400f65:       e8 d0 04 00 00          callq  40143a <explode_bomb>
 393   400f6a:       83 7c 24 08 07          cmpl   $0x7,0x8(%rsp)
 394   400f6f:       77 3c                   ja     400fad <phase_3+0x6a>	;if M[%rsp + 8] > 7 (unsigned) goto bomb
 395   400f71:       8b 44 24 08             mov    0x8(%rsp),%eax			;Copy M[%rsp + 8] to %eax
 396   400f75:       ff 24 c5 70 24 40 00    jmpq   *0x402470(,%rax,8)		;跳转表：起始地址在0x402470，每个表元素指示了指令地址，64位存储，所以每下一条指令地址要+8 ——> 8 × %rax，以%rax作为表索引i
   --------------------switch了多个种情况（选择一个）来跟M[%rsp + 12]进行比较--------------------
 397   400f7c:       b8 cf 00 00 00          mov    $0xcf,%eax	;case0 207
 398   400f81:       eb 3b                   jmp    400fbe <phase_3+0x7b>
   
 399   400f83:       b8 c3 02 00 00          mov    $0x2c3,%eax	;case2 707
 400   400f88:       eb 34                   jmp    400fbe <phase_3+0x7b>
   
 401   400f8a:       b8 00 01 00 00          mov    $0x100,%eax	;case3 256
 402   400f8f:       eb 2d                   jmp    400fbe <phase_3+0x7b>
   
 403   400f91:       b8 85 01 00 00          mov    $0x185,%eax	;case4 389
 404   400f96:       eb 26                   jmp    400fbe <phase_3+0x7b>
   
 405   400f98:       b8 ce 00 00 00          mov    $0xce,%eax	;case5 206
 406   400f9d:       eb 1f                   jmp    400fbe <phase_3+0x7b>
   
 407   400f9f:       b8 aa 02 00 00          mov    $0x2aa,%eax	;case6 682
 408   400fa4:       eb 18                   jmp    400fbe <phase_3+0x7b>
   
 409   400fa6:       b8 47 01 00 00          mov    $0x147,%eax	;case7 327
 410   400fab:       eb 11                   jmp    400fbe <phase_3+0x7b>
   ------------------------------------/------------------------------------
 411   400fad:       e8 88 04 00 00          callq  40143a <explode_bomb>
 412   400fb2:       b8 00 00 00 00          mov    $0x0,%eax
 413   400fb7:       eb 05                   jmp    400fbe <phase_3+0x7b>	
 414   400fb9:       b8 37 01 00 00          mov    $0x137,%eax	;case1 311
   
 415   400fbe:       3b 44 24 0c             cmp    0xc(%rsp),%eax
 416   400fc2:       74 05                   je     400fc9 <phase_3+0x86>	;if %eax == M[%rsp + 12] pass the bomb
 417   400fc4:       e8 71 04 00 00          callq  40143a <explode_bomb>
 418   400fc9:       48 83 c4 18             add    $0x18,%rsp
 419   400fcd:       c3                      retq  
```

我们观察到第387行又有一个将`0x4025cf`压入`%esi`的操作，与前面同理，先调试一下打印出内存该地址处存了个什么东西。从此处开始，我们将每个phase要输入的字符串写在`psol.txt`文件下，这样我们调试某个phase时不需要再去反复pass前面的phase。

![image-20240709212305530](../images/image-20240709212305530.png)

![image-20240709211840804](../images/image-20240709211840804.png)

于是乎发现它为`"%d %d"`，这可能暗示着这关需要我们输入**两个整型数字**，接下来的分析以这个为前提。

而第391行判断`%eax > 1`成立就躲过第一个bomb，猜测`%eax`是存了**从输入流接收到的数字个数**。然后如果`M[%rsp + 8] > 7`的话也会引发炸弹，说明内存里`%rsp + 8`位置处存的数可能由我们输入控制，并且是一个无符号数，所以第一个数要求$0\leq num1\leq7$。

在397到410行之间，也许是通过396行计算完地址`0x402470 + 8 × %rax`之后 能跳转到该区间内对应地址处执行，这就好比switch语句。

...（这里经过了一些验证，确实是的，不过学得不够深一开始没有把它直接看成一个**跳转表**，那样思考会更有引导性，卡了一下还是参考别人博客想起来的...）

既然知道跳转表首地址是在`0x402470`处，那么再次经过`gdb`调试，查看这个数组的**前8个元素存的指令地址值**，因为根据前面分析这次跳转与$num1$有关而$num1$的取值有8种可能  可以作为数组索引。

![image-20240709224933115](../images/image-20240709224933115.png)

可以看出内存`0x402470`（`&a[0]`）处存了`0x400f7c`，内存`0x402478`（`&a[1]`）处存了`0x400fb9`，内存`0x402480`（`&a[2]`）处存了`0x400f8a`...以此类推。刚好存的8个地址值正是第397行往后出现的指令地址。

再往下分析，第二个输入的整数值$num2$应该是在`M[%rsp + 12]`的地方，且输入的$num1$确定后，对$num2$有约束，它们之间关系如下：

| when $num1=$ | $num2=$ |
| ------------ | ------- |
| 0            | 207     |
| 1            | 311     |
| 2            | 707     |
| 3            | 256     |
| 4            | 389     |
| 5            | 206     |
| 6            | 682     |
| 7            | 327     |

所以这个phase的密码应该有8组，任选其中一组均可，这里暂且只试第一组：

![image-20240709231000559](../images/image-20240709231000559.png)

可以看到正确反馈，OK拿下！

----



# phase_4

首先仍是对一些关键的判定步骤打上注释：

```assembly
 445 000000000040100c <phase_4>:
 446   40100c:       48 83 ec 18             sub    $0x18,%rsp
 447   401010:       48 8d 4c 24 0c          lea    0xc(%rsp),%rcx
 448   401015:       48 8d 54 24 08          lea    0x8(%rsp),%rdx
 449   40101a:       be cf 25 40 00          mov    $0x4025cf,%esi
 450   40101f:       b8 00 00 00 00          mov    $0x0,%eax
 
 451   401024:       e8 c7 fb ff ff          callq  400bf0 <__isoc99_sscanf@plt>
 452   401029:       83 f8 02                cmp    $0x2,%eax
 453   40102c:       75 07                   jne    401035 <phase_4+0x29>	;if count == 2, pass the bomb
 454   40102e:       83 7c 24 08 0e          cmpl   $0xe,0x8(%rsp)
 455   401033:       76 05                   jbe    40103a <phase_4+0x2e>		;if M[%rsp + 8] <= 14 (unsigned), pass the bomb
 456   401035:       e8 00 04 00 00          callq  40143a <explode_bomb>
 
 457   40103a:       ba 0e 00 00 00          mov    $0xe,%edx		;set %edx(~param3) = 14
 458   40103f:       be 00 00 00 00          mov    $0x0,%esi		;set %esi(~param2) = 0
 459   401044:       8b 7c 24 08             mov    0x8(%rsp),%edi	;Copy M[%rsp + 8] to %edi(~param1)
 460   401048:       e8 81 ff ff ff          callq  400fce <func4>	;调用名为func4函数
 461   40104d:       85 c0                   test   %eax,%eax
 462   40104f:       75 07                   jne    401058 <phase_4+0x4c>	;if func4_result == 0, pass the bomb
 463   401051:       83 7c 24 0c 00          cmpl   $0x0,0xc(%rsp)
 464   401056:       74 05                   je     40105d <phase_4+0x51>	;if M[%rsp + 12] == 0, pass the bomb
 465   401058:       e8 dd 03 00 00          callq  40143a <explode_bomb>
 466   40105d:       48 83 c4 18             add    $0x18,%rsp
 467   401061:       c3                      retq
```

前面的六行跟`phase_3`是完全相同的，所以大胆地猜本关又是只接受两个int型整数，然后接下来再找一些约束条件

![f0332aa84aa7cbc8d35f12ef096fe051](../images/f0332aa84aa7cbc8d35f12ef096fe051.jpg)

可以看到`scanf`要求的输入个数`count == 2`（验证猜想），根据前面的分析我们知道`M[%rsp + 8]`里应该是存了输入后的第一个数字$num1$，这次要求我们的$num1$范围在$[0,14]$。再往下看一点，可以知道`func4`调用结果等于0、`M[%rsp + 12]`等于0都是保证pass炸弹的必要条件，也就是说输入的第二个数$num2$，需要恒为0。

接下来就是仔细探究`func4`的源码吧，注意在调用之前，我们已经将`%edx`、`%esi`、`%edi`的值分别固定成了$14$、$0$、`M[%rsp + 8]`。

```assembly
 421 0000000000400fce <func4>:
 422   400fce:       48 83 ec 08             sub    $0x8,%rsp
 423   400fd2:       89 d0                   mov    %edx,%eax	;set %eax=%edx(最先为14)	
 424   400fd4:       29 f0                   sub    %esi,%eax	;%eax-=%esi(最先为0)
 425   400fd6:       89 c1                   mov    %eax,%ecx	;Copy %eax to %ecx
 426   400fd8:       c1 e9 1f                shr    $0x1f,%ecx	;将%ecx内容逻辑右移31位
 427   400fdb:       01 c8                   add    %ecx,%eax	;%eax += %ecx（就是0或1）
 428   400fdd:       d1 f8                   sar    %eax		;将%eax内容算术右移1位
 429   400fdf:       8d 0c 30                lea    (%rax,%rsi,1),%ecx	;set %ecx=%rax+%rsi
 430   400fe2:       39 f9                   cmp    %edi,%ecx	
 431   400fe4:       7e 0c                   jle    400ff2 <func4+0x24>		;if %ecx <= num1, goto 400ff2
 432   400fe6:       8d 51 ff                lea    -0x1(%rcx),%edx		;set %edx=%rcx-1
 433   400fe9:       e8 e0 ff ff ff          callq  400fce <func4>		;recursive-call func4
 434   400fee:       01 c0                   add    %eax,%eax		;%eax *= 2
 435   400ff0:       eb 15                   jmp    401007 <func4+0x39>		;goto done
 
 436   400ff2:       b8 00 00 00 00          mov    $0x0,%eax		;set %eax=0
 437   400ff7:       39 f9                   cmp    %edi,%ecx		
 438   400ff9:       7d 0c                   jge    401007 <func4+0x39>		;if %ecx >= num1, goto done
 439   400ffb:       8d 71 01                lea    0x1(%rcx),%esi		;set %esi=%rcx+1
 440   400ffe:       e8 cb ff ff ff          callq  400fce <func4>		;recursive-call func4
 441   401003:       8d 44 00 01             lea    0x1(%rax,%rax,1),%eax	;set %eax=2*%rax + 1
 
 442   401007:       48 83 c4 08             add    $0x8,%rsp		;done
 443   40100b:       c3                      retq
```

经过上面分析，可以看出`func4`在执行递归调用，而出现在众多判断条件里的`%edi`从未变过，恒为`M[%rsp + 8]`（$num1$），这说明我们可能会利用$num1$改变`func4`的执行树，使得能输出我们期望的值。

好多基于汇编代码，我们转义出`func4`的C语言代码，其中参数个数的确定、参数位置，都依赖于函数中用到的寄存器映射出来语义，即`%edi~param1`、`%esi~param2`、`%edx~param3`、`result~%eax`。

```c
> call func4(num1, 0, 14)

int func4(int num1, int param2, int param3){
    int res = param3 - param2;
    res += (unsigned) res >> 31;		// +0或者1
    res /= 2;		
    int t = res + param2;
    if(t <= num1){
        res = 0;
        if(t >= num1)		// 实际上能到这里就说明t == num1成立
            return res;		// 0
        else		// t < num1
            return res = 2 * func4(num1, t + 1, param3) + 1;
    }
    else	//t > num1
        return res = 2 * func4(num1, param2, t - 1);
}
```

呃......不得不说这函数太抽象辣，能写出来但着实却难以用自然语言描述出它实现什么功能...

![image-20240710005215703](../images/image-20240710005215703.png)

1. 不过好在一点，我们可以通过推算来确定出$num1$到底该取什么值，`phase_4`源码告诉我们**预期的`func4`函数返回值为0（必须）**，那么最好的情况是不往下执行，在第一层调用下就`return res = 0`

2. 也就是让`(t == num1)`成立，当执行调用`func4(num1, 0, 14)`时，手动计算得到第一层的`t`等于$7$，接下来就是让$num1$也等于$7$，那么最终`%eax`里必将为$0$，此时达到了跳过执行炸弹的条件。

所以得到一组可能的答案$num1=7,num2\equiv0$，`vim`修改一下输入文本试试：

![image-20240710010951306](../images/image-20240710010951306.png)

![image-20240710010728568](../images/image-20240710010728568.png)

wow amazing！！真如设想的那样，说明有一组正确答案`7 0`，不过答案应该会有很多组，只要是能满足前提条件：`func4`调用结果等于0、`M[%rsp + 12]`等于0。

OK拿下！

-----



# phase_5

老规矩，先上注释

```assembly
 469 0000000000401062 <phase_5>:
 470   401062:       53                      push   %rbx
 471   401063:       48 83 ec 20             sub    $0x20,%rsp
 472   401067:       48 89 fb                mov    %rdi,%rbx
 473   40106a:       64 48 8b 04 25 28 00    mov    %fs:0x28,%rax	;set %rax=M[%fs + 40]
 474   401071:       00 00 										;跟设置金丝雀值有关
 475   401073:       48 89 44 24 18          mov    %rax,0x18(%rsp)	;set M[%rsp + 24]=%rax
 ----------------------------以上是一些初始化的操作，不是核心----------------------------
 
 476   401078:       31 c0                   xor    %eax,%eax		;set %eax=0
 477   40107a:       e8 9c 02 00 00          callq  40131b <string_length>	;get len(M[%rdi])
 478   40107f:       83 f8 06                cmp    $0x6,%eax	
 479   401082:       74 4e                   je     4010d2 <phase_5+0x70>	;if len==6, pass the bomb
 480   401084:       e8 b1 03 00 00          callq  40143a <explode_bomb>
 481   401089:       eb 47                   jmp    4010d2 <phase_5+0x70>	;准备开始循环, 跳到初始条件设置
 -------------------------------------Loop-------------------------------------
 482   40108b:       0f b6 0c 03             movzbl (%rbx,%rax,1),%ecx		;set %ecx(~param4)=M[%rbx+%rax]以%rax为索引读取字符数组，然后赋值给%ecx
 483   40108f:       88 0c 24                mov    %cl,(%rsp)		;set M[%rsp]=%cl
 484   401092:       48 8b 14 24             mov    (%rsp),%rdx		;set %rdx(~param3)=M[%rsp]
 485   401096:       83 e2 0f                and    $0xf,%edx		;取出%edx的最低4bit——>取值范围变成[0,15]
 486   401099:       0f b6 92 b0 24 40 00    movzbl 0x4024b0(%rdx),%edx		;%edx=M[0x4024b0 + %rdx](取1字节的字符)
 487   4010a0:       88 54 04 10             mov    %dl,0x10(%rsp,%rax,1)	;set M[%rsp + %rax + 16]=%dl（传送字符）
 488   4010a4:       48 83 c0 01             add    $0x1,%rax		;%rax += 1
 489   4010a8:       48 83 f8 06             cmp    $0x6,%rax
 490   4010ac:       75 dd                   jne    40108b <phase_5+0x29>		;if %rax != 6, 继续循环
 
 491   4010ae:       c6 44 24 16 00          movb   $0x0,0x16(%rsp)			;set M[%rsp + 22]=0
 492   4010b3:       be 5e 24 40 00          mov    $0x40245e,%esi			;set %esi=0x40245e(需要比较的字符串去内存中这个地址找——>得到"flyers")
 493   4010b8:       48 8d 7c 24 10          lea    0x10(%rsp),%rdi			;set %rdi=%rsp+16(变换后字符串的地址)
 494   4010bd:       e8 76 02 00 00          callq  401338 <strings_not_equal>
 495   4010c2:       85 c0                   test   %eax,%eax
 496   4010c4:       74 13                   je     4010d9 <phase_5+0x77>	;if 字符串相等, pass the bomb, goto done
 497   4010c6:       e8 6f 03 00 00          callq  40143a <explode_bomb>
 498   4010cb:       0f 1f 44 00 00          nopl   0x0(%rax,%rax,1)		;不产生实际效果
 499   4010d0:       eb 07                   jmp    4010d9 <phase_5+0x77>	;goto done
 
 500   4010d2:       b8 00 00 00 00          mov    $0x0,%eax	;set %eax=0
 501   4010d7:       eb b2                   jmp    40108b <phase_5+0x29>	;执行循环
 -------------------------------------------/-------------------------------------------
 
 -------------------------------------退栈时的一些操作-------------------------------------
 502   4010d9:       48 8b 44 24 18          mov    0x18(%rsp),%rax
 503   4010de:       64 48 33 04 25 28 00    xor    %fs:0x28,%rax
 504   4010e5:       00 00 
 505   4010e7:       74 05                   je     4010ee <phase_5+0x8c>
 506   4010e9:       e8 42 fa ff ff          callq  400b30 <__stack_chk_fail@plt>
 507   4010ee:       48 83 c4 20             add    $0x20,%rsp
 508   4010f2:       5b                      pop    %rbx
 509   4010f3:       c3                      retq
```

经过一阵指令翻译，我们可以看到整个代码分成了几个部分，其中第476~481行是在判定我们输入的字符串长度是否等于6，因此本关密码一定是一个**长度为6的字符串**。从第481行`jmp`到第500行的`mov`指令开始，我们正式进入核心的部分，是一个循环。

初始就设置`%eax = 0`  极有可能是作为`i`（数组索引）的一个存在，接着482行 将内存中`%rdx + %rcx`位置的数据放到`%ecx`中，我们可以将断点设置在`*0x40108f`，通过调试查看这个地方放的内容：

![image-20240712230224058](../images/image-20240712230224058.png)

一开始以8个字节（默认）打印`M[%rbx]`等价于`M[%rbx + %rax]`，我们看到`%rbx`正是我们输入的字符数组存放的**起始地址**，而且因为输入了6个字符没有`BOOM！！`，验证了密码格式的猜想。接着再往下走一步，看看`%cl`（`%ecx`）里面又装了什么：

![image-20240712232001740](../images/image-20240712232001740.png)

将 `cl` 寄存器的内容作为ASCII字符串打印出来，我们发现，是一个97，这正好对应了字符`'a'`（输入的第一个字符），至此基本可以猜测到每轮循环 `cl`存储着字符数组的`string[i]`字符。

接着取`cl`的最低4位压入`%edx`寄存器，第486行出现了一个基地址`0x4024b0`＋偏移寻址，偏移量正是`%rdx`的整数值，获取该地址下的一个字符并再次传回`%edx`，之后把字符存放到`M[%rsp + %rax + 16]处`。

同时还可以看到492行也有一个立即数地址`0x40245e`，我们通过`gdb`调试查看这两个内存地址的内容：

![image-20240710151650229](../images/image-20240710151650229.png)

在地址`0x40245e`下存了字符串`"flyers"`，这是我们最后要与之比较的模式字符串。

以`0x4024b0`为起始地址的地方也存了一个字符串，我们当然关心后**16 bytes**（偏移+0~15）的内容`"maduiersnfotvbyl"`，因为执行时传递的偏移量`1 * %rdx`取值范围为$[0,15]$（一个`char`刚好一个byte），有趣的是，官方还在后面嘲讽了一句hhhhhhhh。那么  前面输入了字符串的意义在于，把输入的每个字符ASCII码整数值低4位作为index去获取到`"maduiersnfotvbyl"`的字符，总共要获取6个，获取完毕后将它与`"flyers"`比较，所以这又是一个**逆向工程**，倒推我们该输入字符满足的ASCII码条件。

再梳理一遍逻辑，我们能够得到以下类似的C代码：

```c
int i = 0;		// %rax=0
char* dictionary = "maduiersnfotvbyl";		// 0x4024b0
char compare_str[6];		// %rdi
char pattern[6] = "flyers";		// 0x40245e

while(i != 6){
    unsigned index = (unsigned) input_str[i] & 0xf;
    compare_str[i] = dictionary[index];
    i ++;
}
if(!strcmp(compare_str, pattern))
    return;
else
    BOOM();
```

考虑到`"flyers"`六个字符索引值分别为$9、15、14、5、6、7$——>要求我们输入字符串的ASCII码低4位分别为`1001`、`1111`、`1110`、`0101`、`0110`、`0111`。密码就有很多种可能

利用最简单的索引值就等于ASCII码值，我们得到字符`9`、`?`、`>`、`5`、`6`、`7`。

![image-20240713000306236](../images/image-20240713000306236.png)

![image-20240713000854807](../images/image-20240713000854807.png)

![image-20240713000834054](../images/image-20240713000834054.png)

OK再次拿下！

----



# phase_6

看到phase这么多行首先该怎么办？  立即关电脑睡大觉！！

![image-20240713003607945](../images/image-20240713003607945.png)

## Part 1

首先代码可以大致分成以下几个模块，每个模块完成了特定功能，第一个part：

```assembly
 511 00000000004010f4 <phase_6>:
 512   4010f4:       41 56                   push   %r14
 513   4010f6:       41 55                   push   %r13
 514   4010f8:       41 54                   push   %r12
 515   4010fa:       55                      push   %rbp
 516   4010fb:       53                      push   %rbx
 517   4010fc:       48 83 ec 50             sub    $0x50,%rsp
 
 518   401100:       49 89 e5                mov    %rsp,%r13	;%r13 = %rsp
 519   401103:       48 89 e6                mov    %rsp,%rsi	;%rsi(~param2) = %rsp
 520   401106:       e8 51 03 00 00          callq  40145c <read_six_numbers>
 521   40110b:       49 89 e6                mov    %rsp,%r14	;%r14 = %rsp
 
 522   40110e:       41 bc 00 00 00 00       mov    $0x0,%r12d		;%r12d = 0
 
 523   401114:       4c 89 ed                mov    %r13,%rbp		;%rbp = %r13
 524   401117:       41 8b 45 00             mov    0x0(%r13),%eax	;%eax = M[%r13]
 525   40111b:       83 e8 01                sub    $0x1,%eax	;%eax -= 1
 526   40111e:       83 f8 05                cmp    $0x5,%eax
 527   401121:       76 05                   jbe    401128 <phase_6+0x34>	;if %eax <= 5, pass the bomb
 528   401123:       e8 12 03 00 00          callq  40143a <explode_bomb>
 
 529   401128:       41 83 c4 01             add    $0x1,%r12d		;%r12d += 1
 530   40112c:       41 83 fc 06             cmp    $0x6,%r12d
 531   401130:       74 21                   je     401153 <phase_6+0x5f>	;if %r12d == 6，进入循环1
 
 ---------else，只要%r12d不等于6就来下面判断一番，根据结果打回401114或BOOM，直到上面一行能进入循环1------------
 532   401132:       44 89 e3                mov    %r12d,%ebx		;%ebx = %r12d
 
 533   401135:       48 63 c3                movslq %ebx,%rax		;%rax = %ebx(有符号数按符号位填充高32位)
 534   401138:       8b 04 84                mov    (%rsp,%rax,4),%eax	;%eax = M[%rsp + 4*%rax]
 535   40113b:       39 45 00                cmp    %eax,0x0(%rbp)
 536   40113e:       75 05                   jne    401145 <phase_6+0x51>	;if M[%rbp] == %eax, BOOM
 537   401140:       e8 f5 02 00 00          callq  40143a <explode_bomb>
 538   401145:       83 c3 01                add    $0x1,%ebx		;%ebx += 1(%ebx看成是一种i)
 539   401148:       83 fb 05                cmp    $0x5,%ebx
 540   40114b:       7e e8                   jle    401135 <phase_6+0x41>	;if %ebx <= 5, 继续本轮小循环
 541   40114d:       49 83 c5 04             add    $0x4,%r13		;%r13 += 4
 542   401151:       eb c1                   jmp    401114 <phase_6+0x20> 	;回到顶层401114
 ----------------------------------------------------/-------------------------------------------
```

从上面又有`read_six_numbers`以及一系列操作可以看出来，本关要求我们必须输入六个数字，`%r12d`看成是一个count计数值，当满足等于6时跳转到下面一个part，第531行也是程序往下执行的唯一口子；

如果还没满足，则再进入第532行到542行只见一个小循环，可以看出这个小循环是对于当前的`M[%rbp]`，枚举一遍索引值`%rsp + 4*%rax`，判断是不是有某个`M[%rsp + 4*%rax]`与之相等，也就是：

```c
/* Part 1 , 在已确定输入六个数字前提下 */
int temp_num = nums[r12d];			// 已输入数组的某个元素
for(int i = r12d + 1;i < 6;i ++)	// 往后枚举
    if(temp_num == num[i])
        BOOM()
```

总结，要求不仅是输入刚好六个数字，还需要这六个数字互不相同，任何一个不成立都会BOOM。

往下看：

## Part 2

```assembly
-----------------------------------------循环1的一些条件设置-----------------------------------------
 543   401153:       48 8d 74 24 18          lea    0x18(%rsp),%rsi		;%rsi = M[%rsp + 18]，数组末尾的offset
 544   401158:       4c 89 f0                mov    %r14,%rax			;%rax = %r14，数组起始位置
 545   40115b:       b9 07 00 00 00          mov    $0x7,%ecx			;%ecx = 7
 					--------------------------循环体------------------------------
 546   401160:       89 ca                   mov    %ecx,%edx			;%edx = %ecx
 547   401162:       2b 10                   sub    (%rax),%edx			;%edx -= M[%rax]
 548   401164:       89 10                   mov    %edx,(%rax)			;M[%rax] = %edx，与上面合并起来就是M[%rax] = 7 - M[%rax]
 549   401166:       48 83 c0 04             add    $0x4,%rax			;%rax += 4（i ++）
 550   40116a:       48 39 f0                cmp    %rsi,%rax
 551   40116d:       75 f1                   jne    401160 <phase_6+0x6c>	;if %rsi != %rax, 继续循环1
```

在这个part中，我们发现持续地对内存中`%r14`到`M[%rsp + 18]`这个区间内的值，进行`7 - `操作，即我们把它看成是一个数组，则：

```c
/* Part 2 */
int* pnums = NumsStart;
int* pend = NumsEnd;
while(pstart != pend){
    *pnums = 7 - (*pnums);
    pnums ++;
}
```

这也许会是对我们输入的六个数字进行的操作。

再往下看下一个part：

## Part 3

```assembly
 552   40116f:       be 00 00 00 00          mov    $0x0,%esi			;%esi = 0
 553   401174:       eb 21                   jmp    401197 <phase_6+0xa3>		;进入循环2
 					-------------------小循环3：获取指定Node-------------------
 554   401176:       48 8b 52 08             mov    0x8(%rdx),%rdx		;%rdx = M[%rdx + 8], get node->next
 555   40117a:       83 c0 01                add    $0x1,%eax			;%eax += 1
 556   40117d:       39 c8                   cmp    %ecx,%eax
 557   40117f:       75 f5                   jne    401176 <phase_6+0x82>	;if %eax!=%ecx, 继续小循环3
  						----------------------/---------------------
 558   401181:       eb 05                   jmp    401188 <phase_6+0x94>	;又回到循环2
 -----------------------------------------循环2-----------------------------------------
 559   401183:       ba d0 32 60 00          mov    $0x6032d0,%edx		;set %edx = $0x6032d0 (pNode)
 
 560   401188:       48 89 54 74 20          mov    %rdx,0x20(%rsp,%rsi,2)	;M[(%rsp+0x20) + 2*%rsi] = %rdx
 561   40118d:       48 83 c6 04             add    $0x4,%rsi			;%rsi += 4 (i++)
 562   401191:       48 83 fe 18             cmp    $0x18,%rsi
 563   401195:       74 14                   je     4011ab <phase_6+0xb7>	;if %rsi == 24, 进入循环4（循环2的意义在于确保能进入循环4）
 564   401197:       8b 0c 34                mov    (%rsp,%rsi,1),%ecx		;%ecx=M[%rsp + %rsi]，获取nums[i]
 565   40119a:       83 f9 01                cmp    $0x1,%ecx
 566   40119d:       7e e4                   jle    401183 <phase_6+0x8f>	;if nums[i] <= 1, 继续（开始）循环2
 
 567   40119f:       b8 01 00 00 00          mov    $0x1,%eax			;%eax = 1
 568   4011a4:       ba d0 32 60 00          mov    $0x6032d0,%edx		;%edx = $0x6032d0 (头指针node1)
 569   4011a9:       eb cb                   jmp    401176 <phase_6+0x82>	;说明此时nums[i]>1,进入上面的小循环3
```

在将`%esi`设置成$0$后便先执行循环2，循环2的作用是对每个`<= 1`的数组元素（`M[%rsp + %rsi]`），以它的索引为依据，把地址`0x6032d0`传给`M[%rsp + 2*%rsi + 32]`。而对每个`> 1`的数组元素，假设这个元素索引为`j`，则执行`nums[j]`次数的`%rdx = M[%rdx + 8]`（一开始`%rdx等于0x6032d0`）。

看到又出现了一个立即数`$0x6032d0`，我们观察一下内存中这片地方的值：

![image-20240713151317759](../images/image-20240713151317759.png)

先查看往后4bytes（X命令默认单位）的内容，发现一点眉目，然后又查看偏移量8×4byes的内容，此时出来了两个`node`，随后再增最终得到往后**30×4bytes**的内容，看起来似乎`node1`~`node6`是一个我们需要关心的部分。

首先盲猜一手是个**链表**，每个`node`的第三个值很像一个地址的形式，并且它们之间相差**16**，这可能暗示16bytes，那就再猜，这可能是结点的`next`指针，我们循着这些地址看看又存了什么（注意是十进制数）：

![image-20240713152525968](../images/image-20240713152525968.png)

到这基本就破案了，就是存了一个单链表，总共6个结点（因为`node6 -> next`是个0地址也就是空指针），同时根据具体数据值可以推断出这16字节的组成是：

> 数据(int) + 结点编号(int) + next(struct node *) = 4 + 4 + 8=16bytes

然后再带着对链表操作的思想  回到part3的代码，这里只讲一点然后详细的在注释里，`mov  0x8(%rdx),%rdx`指令中`%rdx`偏移量8刚好是4+4，也即把`%rdx`处的结点（一开始传的是`node1`）的下一结点指针值赋给自己。part3的C代码就是：

```c
/* part3 */
typedef struct node{		//自己认为的
    int data;
    int ID;
    struct node *next;
}Node;

int i = 0;		// %esi
Node* rsp_offset[6];		// 我们认为这个数组的起始地址为0x20(%rsp)，然后它要存放六个结点的地址，所以元素类型Node*

// 首先是从循环2开始
while(true){
    Node* pNode = &node1;
    int t = nums[i];		// %ecx=M[%rsp + %rsi]
    if(t <= 1){
        rsp_offset[i] = pNode;		// M[(%rsp+0x20) + 2*%rsi] = %rdx
    }
    else{
        int j = 1;		//%eax = 1
        // 小循环3
        while(j != t){
            pNode = pNode -> next;		// %rdx = M[%rdx + 8]
            j ++;
        }
        rsp_offset[i] = pNode;		// M[(%rsp+0x20) + 2*%rsi] = %rdx
    }
    
    i ++;
    if(i == 6)		// %rsi + 4 --> 24
        goto next_part;
}
```

本part最终实现的目的就是：根据`nums`中6个元素，

如果`nums[i] <= 1`，就将`0x20(%rsp)` 为基地址的内存（栈）后第`i`个8字节值设置成`node1`地址。

否则令`nums[i]`等于`x`，就将`0x20(%rsp)` 为基地址的内存（栈）后第`i`个8字节值设置成`nodex`地址。

## Part 4

```assembly
 ------------------------------------------循环4----------------------------------------- 
 570   4011ab:       48 8b 5c 24 20          mov    0x20(%rsp),%rbx		;将nums[0]对应结点赋给%rbx
 571   4011b0:       48 8d 44 24 28          lea    0x28(%rsp),%rax		;%rax = %rsp+0x28, 就是&rsp_offset[1]
 572   4011b5:       48 8d 74 24 50          lea    0x50(%rsp),%rsi		;将堆栈结束位置传给%rsi
 573   4011ba:       48 89 d9                mov    %rbx,%rcx			;再将nums[0]对应结点赋给%rcx
 				  -----------------------循环体--------------------------
 574   4011bd:       48 8b 10                mov    (%rax),%rdx			;%rdx = M[%rax]
 575   4011c0:       48 89 51 08             mov    %rdx,0x8(%rcx)		;%M[%rcx + 8] = %rdx
 576   4011c4:       48 83 c0 08             add    $0x8,%rax			;%rax += 8
 577   4011c8:       48 39 f0                cmp    %rsi,%rax
 578   4011cb:       74 05                   je     4011d2 <phase_6+0xde>	;if %rax == %rsi, 退出循环4 进入581行再进入循环5
 579   4011cd:       48 89 d1                mov    %rdx,%rcx				;else %rcx = %rdx
 580   4011d0:       eb eb                   jmp    4011bd <phase_6+0xc9>	;then 继续循环4
 
 581   4011d2:       48 c7 42 08 00 00 00    movq   $0x0,0x8(%rdx)		;M[%rdx + 8] = 0
 582   4011d9:       00 
 ------------------------------------------循环5-----------------------------------------
 583   4011da:       bd 05 00 00 00          mov    $0x5,%ebp			;%ebp = 5
 584   4011df:       48 8b 43 08             mov    0x8(%rbx),%rax		;%rax = M[%rbx + 8] (获取构造的第一个结点 -> next)
 585   4011e3:       8b 00                   mov    (%rax),%eax			;%eax = M[%rax]
 586   4011e5:       39 03                   cmp    %eax,(%rbx)	
 587   4011e7:       7d 05                   jge    4011ee <phase_6+0xfa>		;if M[%rbx] >= %eax(如果前面一个结点的值>=后面一个结点的值), pass the bomb
 588   4011e9:       e8 4c 02 00 00          callq  40143a <explode_bomb>
 589   4011ee:       48 8b 5b 08             mov    0x8(%rbx),%rbx		;%rbx = M[%rbx + 8]
 590   4011f2:       83 ed 01                sub    $0x1,%ebp			;%ebp -= 1
 591   4011f5:       75 e8                   jne    4011df <phase_6+0xeb>		;if %ebp != 0, 继续循环5
 
 			  --------------------------退栈操作--------------------------
 592   4011f7:       48 83 c4 50             add    $0x50,%rsp
 593   4011fb:       5b                      pop    %rbx
 594   4011fc:       5d                      pop    %rbp
 595   4011fd:       41 5c                   pop    %r12
 596   4011ff:       41 5d                   pop    %r13
 597   401201:       41 5e                   pop    %r14
 598   401203:       c3                      retq
```

我们刚刚分析的Part3将`nums[i]`应该对应的结点全放到了`0x20(%rsp)`后面构成一个数组，而第570到第582行的任务，将这个数组里的结点串起来成一个单链表，C语言表示为：

```c
Node head = *(rsp_offset[0]);		// 自动成立
Node temp = head;		// %rcx
Node pNe = *(rsp_offset[1]);		// %rax = %rsp+0x28

while(pNe != stackEnd){		// stackEnd为0x50(%rsp)
    temp -> next = pNe;
    pNe = pNe ++;		// %rax += 8, 数组里面++
}
temp -> next = NULL;		// M[%rdx + 8] = 0
```

接着看第583行之后做的事，其实这里就是一个对**构造后的链表**进行判断，要求新链表满足：前面一个结点的值一定要`>=`后面一个结点的值，C语言表示为：

```c
Node prev = *head;		// M[%rbx]，追溯到第570行确定是head
Node ne = *(head -> next);		// %eax = M[M[%rbx + 8]]
int k = 5;		// %ebp = 5
do{
    if(prev.data < ne.data)
        BOOM()
    prev = ne;		// %rbx = M[%rbx + 8]
    ne = ne -> next;
    k --;
}while(k != 0)
```



经过上面分析，本关给我们的要求就是，对输入的六数字nums，要求它根据part2的`7 -`转换、part3的映射规则，最后构造出在栈`0x20(%rsp)`后的单链表  满足任意前面一个结点的值要`>=`后面一个结点的值，而链表元素的值已经固定(`332、168、924...`)，part4的规则满足后，炸弹解除。

这又是嵌套了多个规则的逆向（大）工程（hh），注意到官方给定的结点池里6个结点的值如下：

![image-20240713173832982](../images/image-20240713173832982.png)

那么满足part4的单链表就是：`node3 -> node4 -> node5 -> node6 -> node1 -> node2`。（链表唯一）

然后，将这个链表反射回去，得到part2转换后的数组`nums`里元素应该为：`{3, 4, 5, 6, [小于等于1的数], 2}`。（数组不唯一）

根据`7 -`规则，再对`nums`反射一遍，得到其中一个原始的`nums`数组：`{7-3, 7-4, 7-5, 7-6, 7-1, 7-2} = {4, 3, 2, 1, 6, 5}`。

将这个答案输入进行测试：

![image-20240713175015171](../images/image-20240713175015171.png)

![image-20240713174758222](../images/image-20240713174758222.png)

Congratulations to me!!!  

❀❀完结撒花❀❀（泪奔/(ㄒoㄒ)/~~）  总算拿下搞了半周的`phase_6`。这下再差个`secret phase`也就All Kill辣。

---



# 速通密码

phase1：字符串 `"Border relations with Canada have never been better."`

phase2：6个整数 `1 2 4 8 16 32`

phase3：2个整数 `0 207`（不唯一）

phase4：2个整数 `7 0`（不唯一）

phase5：6个字符 `9?>567`（不唯一）

phase6：6个整数 `4 3 2 1 6 5`
