_Honestly speaking_  虽然这次实验的核心在于网络编程，但感觉对前面Unix I/O编程的基础要求更高，还是要把书上关于I/O系统调用和**RIO包**的一些demo跟着敲一下加深下理解。



基本介绍：

> Web代理（Proxy）是一个在Web浏览器和终端服务器之间充当中间人的程序。浏览器不是直接联系终端服务器来获取Web页面，而是联系代理，代理将请求转发到终端服务器。当终端服务器回复代理时，代理将回复发送到浏览器。
>
> 代理在很多方面都很有用。有时在防火墙中使用代理，因此防火墙后的浏览器只能通过代理与防火墙外的服务器联系。代理还可以充当匿名器:通过剥离所有标识信息的请求，代理可以使浏览器对Web服务器匿名。代理甚至可以通过存储来自服务器的对象的本地副本来缓存web对象，然后通过从其缓存中读取它们来响应未来的请求，而不是再次与远程服务器通信。

要求概述：

> 在这个实验中，你将编写一个简单的HTTP代理来缓存web对象。
>
> - 在实验的第一部分，你将设置代理来接受传入的连接，读取和解析请求，将请求转发到web服务器，读取服务器的响应，并将这些响应转发到相应的客户端。第一部分将学习基本的HTTP操作，以及如何使用套接字编写通过网络连接进行通信的程序。
> - 在第二部分中，您将升级代理以处理多个并发连接。这将向您介绍如何处理并发，这是一个关键的系统概念。
> - 在第三部分中，您将通过使用最近访问(recently accessed)的web内容的一个简易主存缓存向代理中增加Cache功能。

----



# PartⅠ：Implementing a sequential web proxy

原理大致就是如下啦：

![Proxy0](../images/Proxy0.jpg)

能看出来  对于server来说  proxy其实也是一个特殊的client，而对于client来说  proxy又算一个“服务器”

- 从命令行获取proxy要监听的端口号$p$

- > It is perfectly acceptable(and suggested) to have your proxy open a new connection for each request. Specifying close as
  > the value of these headers alerts web servers that your proxy intends to close connections after the
  > first request/response exchange.

  每次处理完一个HTTP请求后就将client的连接给断开

- 这里我们要请求页面的服务器就是书上给的Tiny Web服务器，源码和动/静态内容放到了`tiny`文件夹下：

  ![image-20240813162759223](../images/image-20240813162759223.png)

- 除了直接利用`./driver.sh`验证代理的正确性以外，还可以利用linux下的文件传输工具`curl -v --proxy`设置代理   就像telnet一样查看HTTP请求传输过程中的具体细节。

