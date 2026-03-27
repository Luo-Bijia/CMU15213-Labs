#include "csapp.h"

static ssize_t rio_read(rio_t *rp, char* usrbuf, size_t n){     
    // “文件描述符”rp中读取cnt{n, rio_cnt}个字节到内存中
    int cnt;
    while(rp -> rio_cnt <= 0){
        // 数据先搬一次到缓冲区
        rp -> rio_cnt = read(rp -> rio_fd, rp -> rio_buf, sizeof(rp -> rio_buf));
        
        if(rp -> rio_cnt < 0){
            if(errno != EINTR)
                return -1;      // 错误
        }
        else if(rp -> rio_cnt == 0)
            return 0;       // EOF
        else
            rp -> rio_bufptr = rp -> rio_buf;
    }
    cnt = n;
    if(rp -> rio_cnt < n)
        cnt = rp -> rio_cnt;
    memcpy(usrbuf, rp -> rio_bufptr, cnt);
    rp -> rio_bufptr += cnt;
    rp -> rio_cnt -= cnt;
    return cnt;
}

ssize_t rio_readlineb(rio_t *rp, void *usrbuf, size_t maxlen){   
    // 最多只读取maxlen-1字节
    int n, rc;
    char c, *bufp = usrbuf;
    for(n = 1;n < maxlen;n ++){
        if((rc = rio_read(rp, &c, 1)) == 1){
            *bufp ++ = c;
            if(c == '\n'){
                n ++;
                break;
            }
        }
        else if(rc == 0){
            if(n == 1)
                return 0;       // EOF 没读到数据
            else
                break;      // 数据已经读好
        }
        else        return -1;
    }
    *bufp = 0;      // 末尾留给NULL字符
    return n - 1;
}

ssize_t rio_readnb(rio_t *rp, void *usrbuf, size_t n){
    size_t nleft = n;
    size_t nread;
    char *bufp = usrbuf;
    while(nleft > 0){
        if((nread = rio_read(rp, bufp, nleft)) < 0)
            return -1;
        else if(nread == 0)
            break;
        nleft -= nread;
        bufp += nread;
    }
    return (n - nleft);
}


ssize_t rio_writen(int fd, void *usrbuf, size_t n){
    size_t nleft = n;
    ssize_t nwritten;
    char *bufp = usrbuf;
    while(nleft > 0){
        if((nwritten = write(fd, bufp, nleft) <= 0)){
            if(errno == EINTR)
                nwritten = 0;   // re-call
            else
                return -1;
        }
        nleft -= nwritten;
        bufp += nwritten;
    }
    return n;
}

