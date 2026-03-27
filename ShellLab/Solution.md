[toc]

---



# 基本要求

先从main()函数出发  看看已实现和待我们实现的各模块逻辑8    才能对整个`Tiny shell`实现出来的效果有个设想。

- 这里首先通过`<unistd.h>`的内置函数`getopt`识别首个命令行参数，参数集合仅限于`"-h" 或 "v" 或 "p"`  否则就调用`usage()`打印出提示信息。

  ![image-20240725214619481](..\images\image-20240725214619481.png)

  ![image-20240725215526543](..\images\image-20240725215526543.png)

- 接下来就是各个信号处理函数和对应信号的安装，这部分需要我们的实现，

  ![image-20240725223544048](..\images\image-20240725223544048.png)

- 然后是初始化作业数组，将16个作业槽的`pid`、`jid`置0，状态位置于未定义。

  ![image-20240725215828211](..\images\image-20240725215828211.png)

- 最后就是shell核心的**读/求值**循环，`if (emit_prompt)`根据设置可能会打印出`tsh> `提示，`if ((fgets(cmdline, MAXLINE, stdin) == NULL) && ferror(stdin))`进行输入规范检查，不能超过1024个字符，`if (feof(stdin))`用于终止`tsh`终端，当接收`Ctrl+D`时执行（其实跟`Ctrl+C`、`quit`命令也类似的）。

  ![image-20240725224112159](..\images\image-20240725224112159.png)

  这时的`tsh`终端接收的`cmdline`字符串已经可以传递给`eval`函数进行处理，我们实现的核心就是`eval`，其他大部分函数服务于此。

----

最后看看对整个shell内部实现要求的概括吧：

![image-20240725231011347](..\images\image-20240725231011347.png)

> 如果第一个字是内置命令，shell将立即在当前进程（就是eval）中执行该命令。否则，该单词将被假定为可执行程序的路径名。在这种情况下，shell派生（from eval）一个子进程，然后在子进程的上下文中加载并运行程序。由于解释单个命令行而创建的子进程统称为**作业**。一般来说，一个作业可以由多个通过Unix管道连接的子进程组成。
>
> 如果命令行以“&”符号结束，则作业在后台运行，这意味着shell在打印提示符并等待下一个命令行之前不会等待作业终止。否则，作业将在前台运行，这意味着shell将在等待下一个命令行之前等待作业终止。因此，在任何时间点，前台最多只能运行一个作业。但是，可以在后台运行任意数量的作业。

---



# 1. eval（≈70 lines）

首先看看文档的一点hints，（要结合8.5.6小节的知识点）

![image-20240726000217401](..\images\image-20240726000217401.png)

![image-20240726000300418](..\images\image-20240726000300418.png)

因为内置命令直接就在eval进程里调用函数给执行了，而如果是可执行文件的执行需要fork出子进程，并添加一个与子对应的job，所以要注意消除`addjob`和`deletejob`的竞争（race condition）带来的不合理顺序，从而保证子进程的job被添加到作业列表中之后才能回收该子进程。

![image-20240726025909069](..\images\image-20240726025909069.png)

> 当您从标准Unix shell运行shell时，您的shell是在前台进程组中运行的。如果shell随后创建了一个子进程，那么默认情况下，该子进程也将是前台进程组的成员。由于键入ctrl-c会向前台组中的每个进程发送SIGINT，因此键入ctrl-c将向shell以及shell创建的每个进程发送SIGINT，这显然是不正确的。
>
> 下面是解决方法：在fork之后，但在执行之前，子进程应该调用setpgid(0,0)，这将子进程放入一个新的进程组中，其组ID与子进程的PID相同。这确保前台进程组中只有一个进程，即您的shell。当您键入ctrl-c时，shell应该捕获结果SIGINT，然后将其转发给适当的前台作业(或者更准确地说，是包含前台作业的进程组)。

```c
// 在父进程里
sigaddset(&mask, SIGCHLD);
sigprocmask(SIG_BLOCK, &mask, &prev_mask);	// 使sigchld_handler不能在子进程结束就处理   要addjob之后unblock掉才行，从而确保了顺序
if((pid = fork()) == 0){
    setpgid(0, 0);      // 开一个新进程组，组ID等于pid
    sigprocmask(SIG_SETMASK, prev_mask, NULL);		// 维护原set
    // ...
}
sigprocmask(SIG_BLOCK, &mask_all, NULL);
addjob(pid);        // 父进程执行addjob 添加子进程对应的job
sigprocmask(SIG_SETMASK, &prev_mask ,NULL);		// unblock SIGCHLD
```

于是结合一下：

```c
/* 
 * eval - Evaluate the command line that the user has just typed in
 * 
 * If the user has requested a built-in command (quit, jobs, bg or fg)
 * then execute it immediately. Otherwise, fork a child process and
 * run the job in the context of the child. If the job is running in
 * the foreground, wait for it to terminate and then return.  Note:
 * each child process must have a unique process group ID so that our
 * background children don't receive SIGINT (SIGTSTP) from the kernel
 * when we type ctrl-c (ctrl-z) at the keyboard.  
*/
void eval(char *cmdline)
{
    char *argv[MAXARGS];            // cmdline切割后把参数依次放进数组里
    char buf[MAXLINE];              // cmdline -> current_cmdline
    int state;                         // 前台还是后台运行
    pid_t pid;                      // 进程ID，与执行的身份有关
    sigset_t mask, prev_mask, mask_all;       // 配合进行显式阻塞
    sigemptyset(&mask);
    sigfillset(&mask_all);

    strcpy(buf, cmdline);
    state = parseline(buf, argv) + 1;
    if(argv[0] == NULL)     // 空命令行，无需求值
        return;

    if(!builtin_cmd(argv)){     // 非内置命令
        sigaddset(&mask, SIGCHLD);
        sigprocmask(SIG_BLOCK, &mask, &prev_mask);

        /* 子进程任务执行块 */
        if((pid = fork()) == 0){
            setpgid(0, 0);      // 开一个新进程组，组ID等于pid
            sigprocmask(SIG_SETMASK, &prev_mask, NULL);

            if(execve(argv[0], argv, environ) < 0){     // 非可执行文件，打印错误信息并退出求值
                printf("%s: Command not found.\n", argv[0]);
                exit(0);
            }

            // argv[0]是一个可执行文件，execve已满足在当前子进程的上下文运行
        }
        /*————————/————————*/
        sigprocmask(SIG_BLOCK, &mask_all, NULL);
        addjob(jobs, pid, state, cmdline);        // 父进程执行addjob 添加子进程对应的job
        sigprocmask(SIG_SETMASK, &prev_mask ,NULL);

        if(state == FG){
            waitfg(pid);        // 等待前台作业的执行
        }
        else if(state == BG){           // 后台作业
            printf("[%d] (%d) %s", pid2jid(pid), pid, cmdline);     // 从make test后可看出输出格式
        }
    }
    return;
}
```

---



# 2. builtin_cmd（≈25 lines）

这个基本没啥好说的，根据`argv[0]`去调对应的函数，有些要自己实现，有些已经实现好了。

如果是内置命令就返回`true`，让`eval`就不用再进入`fork`里了。

```c
/* 
 * builtin_cmd - If the user has typed a built-in command then execute
 *    it immediately.  
 */
int builtin_cmd(char **argv)
{
    // 根据第一个参数argv[0]内容
    // 如果是内置命令则quit或执行对应功能（注:均是在eval进程）并返回true

    if(!strcmp(argv[0], "quit"))
        exit(0);

    if(!strcmp(argv[0], "fg") || !strcmp(argv[0], "bg")){
        do_bgfg(argv);
        return true;
    }

    if(!strcmp(argv[0], "jobs")){
        listjobs(jobs);
        return true;
    }

    return false;     /* not a builtin command */
}
```

---



# 3. do_bgfg（≈50 lines）

这段函数主要就是通过发送`SIGCONT`信号将一个**stopped**的进程给唤醒，然后将它切换运行在前/后台。

![image-20240727053352935](..\images\image-20240727053352935.png)

可以看到输入异常情况下打印的提示信息如下：

![image-20240726151646301](..\images\image-20240726151646301.png)

![image-20240726154403985](..\images\image-20240726154403985.png)

然后就是通过job指针更新一些状态，最后与求值函数中同理，如果是前台作业就等待，或者是后台作业就打印相关信息退出。

```c
/* 
 * do_bgfg - Execute the builtin bg and fg commands
 */
void do_bgfg(char **argv)
{
    int st = !strcmp(argv[0], "bg") + 1;        // bg还是fg
    if(argv[1] == NULL){  // 无ID参数
        printf("%s command requires PID or %%jobid argument\n", argv[0]);
        return;
    }
    bool is_jid = (argv[1][0] == '%');
    bool is_pid = (argv[1][0] >= '0' && argv[1][0] <= '9');
    if(!is_pid && !is_jid){      // 不合理pid/jid
        printf("%s: argument must be a PID or %%jobid\n", argv[0]);
        return;
    }

    int fjid, fpid;
    struct job_t* pjob = NULL;
    if(is_jid){
        fjid = atoi(&argv[1][1]);
        pjob = getjobjid(jobs, fjid);
        if(pjob == NULL){       // 无此job
            printf("%s: No such job\n", argv[1]);
            return;
        }
    }
    else if(is_pid){
        fpid = atoi(argv[1]);
        pjob = getjobpid(jobs, fpid);
        if(pjob == NULL){       // 无此process
            printf("(%s): No such process\n", argv[1]);
            return;
        }
    }
    // restarts <job> by sending it a SIGCONT signal, and then runs it in the xxground
    sigset_t mask_all, prev_mask;
    sigfillset(&mask_all);
    sigprocmask(SIG_BLOCK, &mask_all, &prev_mask);      // 上锁
    pjob -> state = st;         // 切换前/后台状态
    kill(-pjob -> pid, SIGCONT);          // 发送信号唤醒job中的所有进程
    sigprocmask(SIG_SETMASK, &prev_mask, NULL);         // 解开

    if(pjob -> state == FG){
        waitfg(pjob -> pid);
    }
    else if(pjob -> state == BG){
        printf("[%d] (%d) %s", pjob -> jid, pjob -> pid, pjob -> cmdline);
    }

    return;
}

```

---



# 4. waitfg（≈20 lines）

首先要搞明白调用这个函数想要达到的效果是   “将调用进程（求值父进程）阻塞挂起，直到运行在前台子进程（job）的任务执行完毕，才返回重新唤起父进程”。

这是文档推荐我们的编写方法，不选择两次（这里+handler各一次）使用`waitpid`的原因是：已经有一个`sigchld_hanler`负责处理子进程终止或停止时发出的`SIGCHLD`信号，而`waitpid`内部也会消耗处理掉这个信号，都调用就会造成可能的**竞争条件**，所以为消除这个竞争，宁可用`loop+sleep`替代。

![image-20240727054209773](..\images\image-20240727054209773.png)

于是我们可以利用一个**死循环**卡住父进程，直到发现前台进程ID发生变化  不再是当前子进程`pid`，则说明前台job执行完毕可以继续推调用进程了。

```c
/* 
 * waitfg - Block until process pid is no longer the foreground process
 */
void waitfg(pid_t pid)
{
    while(true){        // 自旋锁
        if(pid != fgpid(jobs))
            break;      // 解开
        sleep(1);
    }   
    return;
}
```

----



# 5. sigchld_handler（≈80 lines）

`SIGCHLD`信号基于**当一个子进程终止或停止，内核就会发送一个SIGCHLD信号给父进程**的场景（page.573），即是将它用来通知父进程 子进程此时over了该回收了（通过handler体现）。

![image-20240727061434721](..\images\image-20240727061434721.png)

书上关于`waitpid`的options参数有如下说法：

> **WNOHANG**：在等待子进程终止的同时，如果还想做些有用的工作，这个选项会有用。
>
> **WUNTRACED**：当你想要检查已终止和被停止的子进程时，这个选项会有用。
>
> **WNOHANG | WUNTRACED**：立即返回，如果等待集合中的子进程都没有停止或终止，则返回值为0；如果有一个停止或终止，则返回值为该子进程的PID。

父进程shell运行后显然会有很多冗余的子进程一直运行着，我们不可能一直等待，只能将一时刻下来了的1（几）个进程发出的`SIGCHLD`信号给处理掉，没有就马上停止去做有用的工作；并且希望能追踪到子进程**发出信号的原因**，所以使用**WNOHANG | WUNTRACED**选项。

```c
while((pid = waitpid(-1, &status, WNOHANG | WUNTRACED)) > 0)
```

同时要求当信号发出后要打印的提示语如下：

![image-20240727064555552](..\images\image-20240727064555552.png)

![image-20240727064624022](..\images\image-20240727064624022.png)

```c
/* 
 * sigchld_handler - The kernel sends a SIGCHLD to the shell whenever
 *     a child job terminates (becomes a zombie), or stops because it
 *     received a SIGSTOP or SIGTSTP signal. The handler reaps all
 *     available zombie children, but doesn't wait for any other
 *     currently running children to terminate.  
 */
void sigchld_handler(int sig)
{
    pid_t pid;
    int olderrno = errno, status;
    // sigset_t mask_all, prev_mask;
    // sigfillset(&mask_all);

    while((pid = waitpid(-1, &status, WNOHANG | WUNTRACED)) > 0){       // >0 返回了子进程ID，还有信号没处理完
        // sigprocmask(SIG_BLOCK, &mask_all, &prev_mask);      // 和addjob的屏蔽同理
        if(WIFEXITED(status)){       // 正常终止，静默处置
            deletejob(jobs, pid);       // 从作业列表中移除
        }
        else if(WIFSIGNALED(status)){       // 受信号终止，打印提示信息
            printf("Job [%d] (%d) terminated by signal 2\n", pid2jid(pid), pid);
            deletejob(jobs, pid);
        }

        else if(WIFSTOPPED(status)){     // 被停止
            printf("Job [%d] (%d) stopped by signal 20\n", pid2jid(pid), pid);
            struct job_t *pjob = getjobpid(jobs, pid);
            pjob -> state = ST;         // 维护状态信息
        }
        // sigprocmask(SIG_SETMASK, &prev_mask, NULL);     // 解开
    }

    errno = olderrno;
    return;
}
```

---



# 6. sigint_handler（≈15 lines）

实现当按下`Ctrl+C`之后要把终止信号传给**前台进程**，注意这里前台进程不能包含shell进程。

值得注意的是，由于前台job的所有进程会经历“接收`SIGINT`—>发送`SIGCHLD`”这个过程，而`sigchld_handler`里已经根据终止信号做出了对应的处理（打印提示、delete等），所以这个handler只管发送`SIGINT`信号就行了。

```c
/* 
 * sigint_handler - The kernel sends a SIGINT to the shell whenver the
 *    user types ctrl-c at the keyboard.  Catch it and send it along
 *    to the foreground job.  
 */
void sigint_handler(int sig)
{
    int olderrno = errno;
    pid_t pid;
    sigset_t mask_all, prev_mask;
    sigfillset(&mask_all);
    sigprocmask(SIG_BLOCK, &mask_all, &prev_mask);      // 上锁

    if((pid = fgpid(jobs)) != 0)
        kill(-pid, SIGINT);         // 前台job的所有进程

    sigprocmask(SIG_SETMASK, &prev_mask, NULL);         // 解开
    errno = olderrno;
    return;
}
```

---



# 7. sigtstp_handler（≈15 lines）

实现当按下`Ctrl+Z`之后要把停止信号传给**前台进程**，注意这里前台进程不能包含shell进程。

与`sigint_handler`实现同理   前台进程经历“接收`SIGTSTP`—>发送`SIGCHLD`”过程，所以这个handler只管发送信号。

```c
/*
 * sigtstp_handler - The kernel sends a SIGTSTP to the shell whenever
 *     the user types ctrl-z at the keyboard. Catch it and suspend the
 *     foreground job by sending it a SIGTSTP.  
 */
void sigtstp_handler(int sig)
{
    int olderrno = errno;
    pid_t pid;
    sigset_t mask_all, prev_mask;
    sigfillset(&mask_all);
    sigprocmask(SIG_BLOCK, &mask_all, &prev_mask);      // 上锁

    if((pid = fgpid(jobs)) != 0)
        kill(-pid, SIGTSTP);         // 前台job的所有进程

    sigprocmask(SIG_SETMASK, &prev_mask, NULL);         // 解开
    errno = olderrno;
    return;
}
```

---



# 完整代码tsh.c

```c
/* 
 * tsh - A tiny shell program with job control
 * 
 * <Put your name and login ID here>
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>
#include <stdbool.h>

/* Misc manifest constants */
#define MAXLINE    1024   /* max line size */
#define MAXARGS     128   /* max args on a command line */
#define MAXJOBS      16   /* max jobs at any point in time */
#define MAXJID    1<<16   /* max job ID */

/* Job states */
#define UNDEF 0 /* undefined */
#define FG 1    /* running in foreground */
#define BG 2    /* running in background */
#define ST 3    /* stopped */

/* 
 * Jobs states: FG (foreground), BG (background), ST (stopped)
 * Job state transitions and enabling actions:
 *     FG -> ST  : ctrl-z
 *     ST -> FG  : fg command
 *     ST -> BG  : bg command
 *     BG -> FG  : fg command
 * At most 1 job can be in the FG state.
 */

/* Global variables */
extern char **environ;      /* defined in libc */
char prompt[] = "tsh> ";    /* command line prompt (DO NOT CHANGE) */
int verbose = 0;            /* if true, print additional output */
int nextjid = 1;            /* next job ID to allocate */
char sbuf[MAXLINE];         /* for composing sprintf messages */

struct job_t {              /* The job struct */
    pid_t pid;              /* job PID */
    int jid;                /* job ID [1, 2, ...] */
    int state;              /* UNDEF, BG, FG, or ST */
    char cmdline[MAXLINE];  /* command line */
};
struct job_t jobs[MAXJOBS]; /* The job list */
/* End global variables */


/* Function prototypes */

/* Here are the functions that you will implement */
void eval(char *cmdline);
int builtin_cmd(char **argv);
void do_bgfg(char **argv);
void waitfg(pid_t pid);

void sigchld_handler(int sig);
void sigtstp_handler(int sig);
void sigint_handler(int sig);

/* Here are helper routines that we've provided for you */
int parseline(const char *cmdline, char **argv); 
void sigquit_handler(int sig);

void clearjob(struct job_t *job);
void initjobs(struct job_t *jobs);
int maxjid(struct job_t *jobs); 
int addjob(struct job_t *jobs, pid_t pid, int state, char *cmdline);
int deletejob(struct job_t *jobs, pid_t pid); 
pid_t fgpid(struct job_t *jobs);
struct job_t *getjobpid(struct job_t *jobs, pid_t pid);
struct job_t *getjobjid(struct job_t *jobs, int jid); 
int pid2jid(pid_t pid); 
void listjobs(struct job_t *jobs);

void usage(void);
void unix_error(char *msg);
void app_error(char *msg);
typedef void handler_t(int);
handler_t *Signal(int signum, handler_t *handler);

/*
 * main - The shell's main routine 
 */
int main(int argc, char **argv) 
{
    char c;
    char cmdline[MAXLINE];
    int emit_prompt = 1; /* emit prompt (default) */

    /* Redirect stderr to stdout (so that driver will get all output
     * on the pipe connected to stdout) */
    dup2(1, 2);

    /* Parse the command line */
    while ((c = getopt(argc, argv, "hvp")) != EOF) {
        switch (c) {
        case 'h':             /* print help message */
            usage();
	    break;
        case 'v':             /* emit additional diagnostic info */
            verbose = 1;
	    break;
        case 'p':             /* don't print a prompt */
            emit_prompt = 0;  /* handy for automatic testing */
	    break;
	default:
            usage();
	}
    }

    /* Install the signal handlers */

    /* These are the ones you will need to implement */
    Signal(SIGINT,  sigint_handler);   /* ctrl-c */
    Signal(SIGTSTP, sigtstp_handler);  /* ctrl-z */
    Signal(SIGCHLD, sigchld_handler);  /* Terminated or stopped child */

    /* This one provides a clean way to kill the shell */
    Signal(SIGQUIT, sigquit_handler); 

    /* Initialize the job list */
    initjobs(jobs);

    /* Execute the shell's read/eval loop */
    while (1) {

	/* Read command line */
	if (emit_prompt) {
	    printf("%s", prompt);
	    fflush(stdout);
	}
	if ((fgets(cmdline, MAXLINE, stdin) == NULL) && ferror(stdin))
	    app_error("fgets error");
	if (feof(stdin)) { /* End of file (ctrl-d) */
	    fflush(stdout);
	    exit(0);
	}

	/* Evaluate the command line */
	eval(cmdline);
	fflush(stdout);
	fflush(stdout);
    } 

    exit(0); /* control never reaches here */
}
  
/* 
 * eval - Evaluate the command line that the user has just typed in
 * 
 * If the user has requested a built-in command (quit, jobs, bg or fg)
 * then execute it immediately. Otherwise, fork a child process and
 * run the job in the context of the child. If the job is running in
 * the foreground, wait for it to terminate and then return.  Note:
 * each child process must have a unique process group ID so that our
 * background children don't receive SIGINT (SIGTSTP) from the kernel
 * when we type ctrl-c (ctrl-z) at the keyboard.  
*/
void eval(char *cmdline) 
{
    char *argv[MAXARGS];            // cmdline切割后把参数依次放进数组里
    char buf[MAXLINE];              // cmdline -> current_cmdline
    int state;                         // 前台还是后台运行
    pid_t pid;                      // 进程ID，与执行的身份有关
    sigset_t mask, prev_mask, mask_all;       // 配合进行显式阻塞
    sigemptyset(&mask);
    sigfillset(&mask_all);

    strcpy(buf, cmdline);
    state = parseline(buf, argv) + 1;
    if(argv[0] == NULL)     // 空命令行，无需求值
        return;
    
    if(!builtin_cmd(argv)){     // 非内置命令
        sigaddset(&mask, SIGCHLD);
        sigprocmask(SIG_BLOCK, &mask, &prev_mask);
        
        /* 子进程任务执行块 */
        if((pid = fork()) == 0){       
            setpgid(0, 0);      // 开一个新进程组，组ID等于pid
            sigprocmask(SIG_SETMASK, &prev_mask, NULL);
            
            if(execve(argv[0], argv, environ) < 0){     // 非可执行文件，打印错误信息并退出求值
                printf("%s: Command not found.\n", argv[0]);
                exit(0);
            }
            
            // argv[0]是一个可执行文件，execve已满足在当前子进程的上下文运行
        }
        /*————————/————————*/
        sigprocmask(SIG_BLOCK, &mask_all, NULL);
        addjob(jobs, pid, state, cmdline);        // 父进程执行addjob 添加子进程对应的job
        sigprocmask(SIG_SETMASK, &prev_mask ,NULL);
        
        if(state == FG){ 
            waitfg(pid);        // 等待前台作业的执行
        }
        else if(state == BG){           // 后台作业
            printf("[%d] (%d) %s", pid2jid(pid), pid, cmdline);     // 从make test后可看出输出格式
        }
    }
    return;
}

/* 
 * parseline - Parse the command line and build the argv array.
 * 
 * Characters enclosed in single quotes are treated as a single
 * argument.  Return true if the user has requested a BG job, false if
 * the user has requested a FG job.  
 */
int parseline(const char *cmdline, char **argv) 
{
    static char array[MAXLINE]; /* holds local copy of command line */
    char *buf = array;          /* ptr that traverses command line */
    char *delim;                /* points to first space delimiter */
    int argc;                   /* number of args */
    int bg;                     /* background job? */

    strcpy(buf, cmdline);
    buf[strlen(buf)-1] = ' ';  /* replace trailing '\n' with space */
    while (*buf && (*buf == ' ')) /* ignore leading spaces */
	buf++;

    /* Build the argv list */
    argc = 0;
    if (*buf == '\'') {
	buf++;
	delim = strchr(buf, '\'');
    }
    else {
	delim = strchr(buf, ' ');
    }

    while (delim) {
	argv[argc++] = buf;
	*delim = '\0';
	buf = delim + 1;
	while (*buf && (*buf == ' ')) /* ignore spaces */
	       buf++;

	if (*buf == '\'') {
	    buf++;
	    delim = strchr(buf, '\'');
	}
	else {
	    delim = strchr(buf, ' ');
	}
    }
    argv[argc] = NULL;
    
    if (argc == 0)  /* ignore blank line */
	return 1;

    /* should the job run in the background? */
    if ((bg = (*argv[argc-1] == '&')) != 0) {
	argv[--argc] = NULL;
    }
    return bg;
}

/* 
 * builtin_cmd - If the user has typed a built-in command then execute
 *    it immediately.  
 */
int builtin_cmd(char **argv) 
{
    // 根据第一个参数argv[0]内容
    // 如果是内置命令则quit或执行对应功能（注:均是在eval进程）并返回true

    if(!strcmp(argv[0], "quit"))
        exit(0);
    
    if(!strcmp(argv[0], "fg") || !strcmp(argv[0], "bg")){
        do_bgfg(argv);
        return true;
    }
    
    if(!strcmp(argv[0], "jobs")){
        listjobs(jobs);
        return true;
    }

    return false;     /* not a builtin command */
}

/* 
 * do_bgfg - Execute the builtin bg and fg commands
 */
void do_bgfg(char **argv) 
{
    int st = !strcmp(argv[0], "bg") + 1;        // bg还是fg
    if(argv[1] == NULL){  // 无ID参数
        printf("%s command requires PID or %%jobid argument\n", argv[0]);
        return;
    }
    bool is_jid = (argv[1][0] == '%');
    bool is_pid = (argv[1][0] >= '0' && argv[1][0] <= '9');
    if(!is_pid && !is_jid){      // 不合理pid/jid
        printf("%s: argument must be a PID or %%jobid\n", argv[0]);
        return;
    }

    int fjid, fpid;
    struct job_t* pjob = NULL;
    if(is_jid){
        fjid = atoi(&argv[1][1]);
        pjob = getjobjid(jobs, fjid);
        if(pjob == NULL){       // 无此job
            printf("%s: No such job\n", argv[1]);
            return;
        }
    }
    else if(is_pid){
        fpid = atoi(argv[1]);
        pjob = getjobpid(jobs, fpid);
        if(pjob == NULL){       // 无此process
            printf("(%s): No such process\n", argv[1]);
            return;
        }
    }
    // restarts <job> by sending it a SIGCONT signal, and then runs it in the xxground
    sigset_t mask_all, prev_mask;
    sigfillset(&mask_all);
    sigprocmask(SIG_BLOCK, &mask_all, &prev_mask);      // 上锁
    pjob -> state = st;         // 切换前/后台状态
    kill(-pjob -> pid, SIGCONT);          // 发送信号唤醒job中的所有进程
    sigprocmask(SIG_SETMASK, &prev_mask, NULL);         // 解开
    
    if(pjob -> state == FG){ 
        waitfg(pjob -> pid);
    }
    else if(pjob -> state == BG){
        printf("[%d] (%d) %s", pjob -> jid, pjob -> pid, pjob -> cmdline);
    }

    return;
}

/* 
 * waitfg - Block until process pid is no longer the foreground process
 */
void waitfg(pid_t pid)
{
    while(true){        // 自旋锁
        if(pid != fgpid(jobs))
            break;      // 解开
        sleep(1);
    }
    return;
}

/*****************
 * Signal handlers
 *****************/

/* 
 * sigchld_handler - The kernel sends a SIGCHLD to the shell whenever
 *     a child job terminates (becomes a zombie), or stops because it
 *     received a SIGSTOP or SIGTSTP signal. The handler reaps all
 *     available zombie children, but doesn't wait for any other
 *     currently running children to terminate.  
 */
void sigchld_handler(int sig) 
{
    pid_t pid;
    int olderrno = errno, status;
    // sigset_t mask_all, prev_mask;
    // sigfillset(&mask_all);

    while((pid = waitpid(-1, &status, WNOHANG | WUNTRACED)) > 0){       // >0 返回了子进程ID，还有信号没处理完
        // sigprocmask(SIG_BLOCK, &mask_all, &prev_mask);      // 和addjob的屏蔽同理
        if(WIFEXITED(status)){       // 正常终止，静默处置
            deletejob(jobs, pid);       // 从作业列表中移除
        }
        else if(WIFSIGNALED(status)){       // 受信号终止，打印提示信息
            printf("Job [%d] (%d) terminated by signal 2\n", pid2jid(pid), pid);
            deletejob(jobs, pid);
        }

        else if(WIFSTOPPED(status)){     // 被停止
            printf("Job [%d] (%d) stopped by signal 20\n", pid2jid(pid), pid);
            struct job_t *pjob = getjobpid(jobs, pid);
            pjob -> state = ST;         // 维护状态信息
        }
        // sigprocmask(SIG_SETMASK, &prev_mask, NULL);     // 解开
    }

    errno = olderrno;
    return;
}

/* 
 * sigint_handler - The kernel sends a SIGINT to the shell whenver the
 *    user types ctrl-c at the keyboard.  Catch it and send it along
 *    to the foreground job.  
 */
void sigint_handler(int sig) 
{
    int olderrno = errno;
    pid_t pid;
    sigset_t mask_all, prev_mask;
    sigfillset(&mask_all);
    sigprocmask(SIG_BLOCK, &mask_all, &prev_mask);      // 上锁
    
    if((pid = fgpid(jobs)) != 0)
        kill(-pid, SIGINT);         // 前台job的所有进程
    
    sigprocmask(SIG_SETMASK, &prev_mask, NULL);         // 解开
    errno = olderrno;
    return;
}

/*
 * sigtstp_handler - The kernel sends a SIGTSTP to the shell whenever
 *     the user types ctrl-z at the keyboard. Catch it and suspend the
 *     foreground job by sending it a SIGTSTP.  
 */
void sigtstp_handler(int sig) 
{
    int olderrno = errno;
    pid_t pid;
    sigset_t mask_all, prev_mask;
    sigfillset(&mask_all);
    sigprocmask(SIG_BLOCK, &mask_all, &prev_mask);      // 上锁
    
    if((pid = fgpid(jobs)) != 0)
        kill(-pid, SIGTSTP);         // 前台job的所有进程
    
    sigprocmask(SIG_SETMASK, &prev_mask, NULL);         // 解开
    errno = olderrno;
    return;
}

/*********************
 * End signal handlers
 *********************/

/***********************************************
 * Helper routines that manipulate the job list
 **********************************************/

/* clearjob - Clear the entries in a job struct */
void clearjob(struct job_t *job) {
    job->pid = 0;
    job->jid = 0;
    job->state = UNDEF;
    job->cmdline[0] = '\0';
}

/* initjobs - Initialize the job list */
void initjobs(struct job_t *jobs) {
    int i;

    for (i = 0; i < MAXJOBS; i++)
	clearjob(&jobs[i]);
}

/* maxjid - Returns largest allocated job ID */
int maxjid(struct job_t *jobs) 
{
    int i, max=0;

    for (i = 0; i < MAXJOBS; i++)
	if (jobs[i].jid > max)
	    max = jobs[i].jid;
    return max;
}

/* addjob - Add a job to the job list */
int addjob(struct job_t *jobs, pid_t pid, int state, char *cmdline) 
{
    int i;
    
    if (pid < 1)
	return 0;

    for (i = 0; i < MAXJOBS; i++) {
	if (jobs[i].pid == 0) {
	    jobs[i].pid = pid;
	    jobs[i].state = state;
	    jobs[i].jid = nextjid++;
	    if (nextjid > MAXJOBS)
		nextjid = 1;
	    strcpy(jobs[i].cmdline, cmdline);
  	    if(verbose){
	        printf("Added job [%d] %d %s\n", jobs[i].jid, jobs[i].pid, jobs[i].cmdline);
            }
            return 1;
	}
    }
    printf("Tried to create too many jobs\n");
    return 0;
}

/* deletejob - Delete a job whose PID=pid from the job list */
int deletejob(struct job_t *jobs, pid_t pid) 
{
    int i;

    if (pid < 1)
	return 0;

    for (i = 0; i < MAXJOBS; i++) {
	if (jobs[i].pid == pid) {
	    clearjob(&jobs[i]);
	    nextjid = maxjid(jobs)+1;
	    return 1;
	}
    }
    return 0;
}

/* fgpid - Return PID of current foreground job, 0 if no such job */
pid_t fgpid(struct job_t *jobs) {
    int i;

    for (i = 0; i < MAXJOBS; i++)
	if (jobs[i].state == FG)
	    return jobs[i].pid;
    return 0;
}

/* getjobpid  - Find a job (by PID) on the job list */
struct job_t *getjobpid(struct job_t *jobs, pid_t pid) {
    int i;

    if (pid < 1)
	return NULL;
    for (i = 0; i < MAXJOBS; i++)
	if (jobs[i].pid == pid)
	    return &jobs[i];
    return NULL;
}

/* getjobjid  - Find a job (by JID) on the job list */
struct job_t *getjobjid(struct job_t *jobs, int jid) 
{
    int i;

    if (jid < 1)
	return NULL;
    for (i = 0; i < MAXJOBS; i++)
	if (jobs[i].jid == jid)
	    return &jobs[i];
    return NULL;
}

/* pid2jid - Map process ID to job ID */
int pid2jid(pid_t pid) 
{
    int i;

    if (pid < 1)
	return 0;
    for (i = 0; i < MAXJOBS; i++)
	if (jobs[i].pid == pid) {
            return jobs[i].jid;
        }
    return 0;
}

/* listjobs - Print the job list */
void listjobs(struct job_t *jobs) 
{
    int i;
    
    for (i = 0; i < MAXJOBS; i++) {
	if (jobs[i].pid != 0) {
	    printf("[%d] (%d) ", jobs[i].jid, jobs[i].pid);
	    switch (jobs[i].state) {
		case BG: 
		    printf("Running ");
		    break;
		case FG: 
		    printf("Foreground ");
		    break;
		case ST: 
		    printf("Stopped ");
		    break;
	    default:
		    printf("listjobs: Internal error: job[%d].state=%d ", 
			   i, jobs[i].state);
	    }
	    printf("%s", jobs[i].cmdline);
	}
    }
}
/******************************
 * end job list helper routines
 ******************************/


/***********************
 * Other helper routines
 ***********************/

/*
 * usage - print a help message
 */
void usage(void) 
{
    printf("Usage: shell [-hvp]\n");
    printf("   -h   print this message\n");
    printf("   -v   print additional diagnostic information\n");
    printf("   -p   do not emit a command prompt\n");
    exit(1);
}

/*
 * unix_error - unix-style error routine
 */
void unix_error(char *msg)
{
    fprintf(stdout, "%s: %s\n", msg, strerror(errno));
    exit(1);
}

/*
 * app_error - application-style error routine
 */
void app_error(char *msg)
{
    fprintf(stdout, "%s\n", msg);
    exit(1);
}

/*
 * Signal - wrapper for the sigaction function
 */
handler_t *Signal(int signum, handler_t *handler) 
{
    struct sigaction action, old_action;

    action.sa_handler = handler;  
    sigemptyset(&action.sa_mask); /* block sigs of type being handled */
    action.sa_flags = SA_RESTART; /* restart syscalls if possible */

    if (sigaction(signum, &action, &old_action) < 0)
	unix_error("Signal error");
    return (old_action.sa_handler);
}

/*
 * sigquit_handler - The driver program can gracefully terminate the
 *    child shell by sending it a SIGQUIT signal.
 */
void sigquit_handler(int sig) 
{
    printf("Terminating after receipt of SIGQUIT signal\n");
    exit(1);
}
```

---



# 结果验证

在`make`命令之后，只需验证trace{1~16}.txt输入给可执行文件`tsh`的结果是否和`tshref`产生的结果一致。

为了方便，需要开两个终端左右分别使用`make testxx`和`make rtestxx`命令来观察结果（或者利用等价命令：`./sdriver.pl -t tracexx.txt -s ./tshref -a "-p"`），`xx`就是要验证的trace文件序号。

- 验证**trace01~trace05**（✔）

![image-20240728232837408](..\images\image-20240728232837408.png)

- 验证**trace06~trace08**（✔）

![image-20240728233142433](..\images\image-20240728233142433.png)

- 验证**trace09~trace10**（✔）

![image-20240728233323697](..\images\image-20240728233323697.png)

- 验证**trace11**（✔）

![image-20240728233732944](..\images\image-20240728233732944.png)

- 验证**trace12**（✔）

![image-20240728234634775](..\images\image-20240728234634775.png)

- 验证**trace13**（✔）

![image-20240728235047368](..\images\image-20240728235047368.png)

![image-20240728235204695](..\images\image-20240728235204695.png)

- 验证**trace14**（✔）

![image-20240728235310149](..\images\image-20240728235310149.png)

- 验证**trace15~trace16**（✔）

![image-20240728235804519](..\images\image-20240728235804519.png)



❀❀完结撒花(｡･∀･)ﾉﾞ❀❀