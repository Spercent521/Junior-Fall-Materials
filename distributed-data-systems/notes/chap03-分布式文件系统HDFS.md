# 第3章 分布式文件系统HDFS

用户打开一个路径 , 实际要从多台机器连续读回字节 . 理解 HDFS 的关键是把目录、块的位置和块的内容分开追踪 . 三者丢失时 , 恢复办法也不同 .

## 3.1 分布式文件系统

### 3.1.1 计算机集群结构

集群用网络把普通服务器连接起来 . 机架内共享交换机 , 整架断电会让多台机器同时消失 . 把同一块复制到不同机器可以防单机故障 , 要防机架故障还得跨架放置 .

### 3.1.2 分布式文件系统的结构

分布式文件系统向用户提供统一的路径和文件操作 , 对内将存储分散到多个节点 . 协调者回答 "去哪找" , 存储节点回答 "内容是什么" . 客户端按块顺序拼接 , 才能还原原来的文件 .

## 3.2 HDFS简介

HDFS 面向大文件的顺序流式访问 , 适合写好后反复扫描 . 多个任务并行读不同块可获得较高总吞吐 , 但打开文件、定位块和建立连接都有延迟 . 大量小文件还要逐个维护目录项 . 它不适合毫秒级随机更新 , 也不提供多写者任意覆盖同一文件的语义 .

## 3.3 HDFS相关概念

### 3.3.1 块

块是独立放置和复制的数据单位 . 按本例块长 64 MiB , 一个 150 MiB 文件前两块各 64 MiB , 尾块只含 22 MiB . 三副本共 9 个块副本 , 净数据占 450 MiB . 块长是可配置参数 . 增大块可减少寻址和元数据开销 , 但同一文件可分给不同任务处理的块也更少 .

### 3.3.2 名称节点和数据节点

NameNode 在内存维护目录树、权限、文件到有序块的映射 , 还要知道每块当前在哪些 DataNode 上 . DataNode 把块存到本地并上报持有清单 . 因此重启后能从报告重建动态位置 , 单靠位置报告却无法恢复文件名和块顺序 .

FsImage 是某一时刻的元数据镜像 , 包含文件与块的对应关系 , 不固化块副本当前位于哪台机器 , EditLog 记录此后的修改 . 例如镜像里只有目录 , 日志依次记下创建、改名 , 恢复时必须按序重放 , 才能得到新名字 . 追加小日志比每次改写整个镜像便宜 , 但日志无限增长会拖慢重启 . 启动时还要等足够的块报告到齐 , 在安全模式下限制写入 .

![左列滚动日志后继续服务，右列合并旧镜像与已封闭的日志](./pic_chap03-分布式文件系统HDFS/slide014-checkpoint.png)

在图示的检查点机制中 , SecondaryNameNode 请求切换日志 , 取回旧镜像和已结束的日志段 , 重放后交回新镜像 . 合并期间的更新留在新日志段中 , 下次恢复仍要读取 . 检查点缩短重放过程 , 本身不能让备用服务立即接管请求 .

## 3.4 HDFS体系结构

### 3.4.1 HDFS体系结构概述

![上部是块定位和报告，下部客户端直接与各机架的数据节点传输内容](./pic_chap03-分布式文件系统HDFS/slide017-architecture.png)

一个名称节点可以协调许多数据节点 , 因为大文件的字节流无须经过它 . 增加数据节点主要增加磁盘和读写带宽 , 打开文件的请求仍要由元数据服务处理 .

### 3.4.2 HDFS命名空间管理

命名空间规定目录和文件名如何组成路径 . 在 Hadoop 3.1.3 中还可用权限约束访问者 , 用配额限制目录内对象数或空间 . 改名主要改变目录映射 , 通常不移动全部块 . 删除文件后 , 系统还需把不再引用的块交给数据节点清理 .

### 3.4.3 通信协议

客户端通过远程过程调用（RPC）向名称节点请求打开或创建 . 数据节点主动发送心跳表明存活 , 块报告说明持有哪些块 . 活着不等于拥有正确的数据 , 两个报告用途不同 .

### 3.4.4 客户端

Shell 和 Java 程序都可通过文件系统接口访问 HDFS . 客户端隐藏了选择副本、顺序切块和出错重试 , 使调用者可以像使用输入输出流一样工作 .

### 3.4.5 HDFS体系结构的局限性

单名称节点模型受内存、请求吞吐和单点故障制约 . 即使数据块都在 , 客户端也可能无法打开新路径 . 高可用解决服务接管 , 命名空间拆分解决管理规模 , 增加数据副本只解决块可用性 .

## 3.5 HDFS存储原理

### 3.5.1 冗余数据保存

副本是同一逻辑块的多个物理拷贝 . 读时每块只需一个正确副本 , 坏一份后可从好副本补建 . 所有副本同时损坏或逻辑删除传播到每一份时仍会丢失内容 .

### 3.5.2 数据存取策略

按 Hadoop 3.1.3 的典型三副本策略 , 写入者本身在数据节点上时首份在本机 , 否则选一个可用节点 . 第二份在另一机架 , 第三份与第二份同架但不同机 . 这样从首架送到远架后 , 最后一次转发在远架内部完成 . 判断容错性时直接数独立机架 . 三份只跨两架 , 可承受其中任一架失效 . 实际选址还受放置策略、空间和节点健康影响 . Balancer 在节点间迁移块 , 改善磁盘利用率失衡 . 它生效有滞后 , 搬运本身也消耗带宽 , 且不能让只有一个机架的集群抵御整架断电 .

读取优先就近 . 若两份文件要按相同分区连接 , 仅让每块有副本并不能保证配对块相邻 . 图中同分布策略把需要一起处理的对应块放到同一节点 , 减少连接时的网络搬运 , 前提是分区本身对齐 .

![对照各个 DN 柱中的 A 和 D，看哪些关联块可以在本机处理](./pic_chap03-分布式文件系统HDFS/slide029-colocation.png)

图中 A 和 D 同时出现在 DN1、DN2、DN6 . 以连接 A、D 为目标 , 在任一配对节点读取两者就有机会免去远程传输 .

复制采用流水线 . 第一台边落盘边向第二台转发 , 第二台同样转给第三台 . 第一台发第二包时 , 第二台可以转发第一包 , 因而无须等整个块写完才开始下一份 .

### 3.5.3 数据错误与恢复

元数据故障需要可恢复的镜像和日志 . 数据节点长时间没有心跳 , 名称节点会把它视为不可用 , 重新安排不足的副本 . 读到内容却校验失败时 , 客户端换副本并报告坏块 . 超时是对可达性的判断 , 校验失败才是内容存在问题的信号 .

## 3.6 HDFS数据读写过程

### 3.6.1 读数据的过程

`open` 请求文件的块位置 , 返回的 FSDataInputStream 持有读取状态 . 读上面的 150 MiB 文件 , 先选第一块的近端副本 , 偏移达到 64 MiB 后改读第二块 , 再读最后 22 MiB . 若第二块读到一半连接中断 , 从另一副本的对应偏移继续 , 避免向调用者重复交付前半块 . 读完关闭流 .

### 3.6.2 写数据的过程

`create` 请求检查路径和权限 , 创建待写文件 . 客户端把 `write` 交来的字节打包 , 取得块目标后建立流水线 . 确认沿链反向返回 , 尚未确认的包要保留 . 中途节点失败时重建可用链路并重发未确认数据 . `close` 排空剩余数据并请求完成文件 , 调用一次 `write` 返回不能当成整个文件已完成 .

FileSystem 是抽象接口所依托的基类 , 路径方案和配置决定实际使用的实现 . 下面把两个读写片段合在一起 . 假设实验集群使用下列地址 , 用户有权写入已建好的 /user/hadoop/demo 目录 , 文件 test 尚不存在 . 在配置好 Hadoop 客户端类路径的环境中 , 将代码保存为 ReadWrite.java , 编译后运行 ReadWrite .

```java
import org.apache.hadoop.fs.*;
import org.apache.hadoop.conf.Configuration;

public class ReadWrite {
  public static void main(String[] args) throws Exception {
    Path test = new Path("hdfs://localhost:9000/user/hadoop/demo/test");
    try (FileSystem fs = test.getFileSystem(new Configuration())) {
      System.out.println(roundTrip(fs, test));
    }
  }

  static String roundTrip(FileSystem fs, Path test) throws java.io.IOException {
    byte[] data = "Hello world".getBytes(java.nio.charset.StandardCharsets.UTF_8);
    try (FSDataOutputStream out = fs.create(test, false)) {
      out.write(data, 0, data.length);
    }
    try (java.io.BufferedReader in = new java.io.BufferedReader(
        new java.io.InputStreamReader(fs.open(test), java.nio.charset.StandardCharsets.UTF_8))) {
      return in.readLine();
    }
  }
}
```

输出流先关闭 , 输入流才打开 . 文件没有换行 , readLine 读到文件末尾返回 Hello world . 若有多行 , 同一次调用只返回第一行 .

## 3.7 HDFS编程实践

### 3.7.1 HDFS常用命令

假设默认文件系统已指向实验 HDFS , 服务已启动 , 本地有 input.txt , 目标文件尚不存在 . 上传后分别检查名称、内容和下载结果 .

```bash
hdfs dfs -mkdir -p /user/hadoop/demo
hdfs dfs -put input.txt /user/hadoop/demo/
hdfs dfs -ls /user/hadoop/demo
hdfs dfs -cat /user/hadoop/demo/input.txt
hdfs dfs -get /user/hadoop/demo/input.txt copy.txt
cmp input.txt copy.txt
```

### 3.7.2 HDFS的Web界面

在实验机访问 `http://localhost:9870` , 从 Utilities 的 Browse the filesystem 检查同一路径 . 9870 是浏览器入口 , 示例中的 9000 是文件系统服务端口 , 二者不可互换 .

### 3.7.3 HDFS常用Java API及应用实例

假设 HDFS 的 `/user/hadoop` 目录中只有五个普通文件 , 分别是 file1.txt 到 file3.txt、file4.abc 和 file5.abc . 要求跳过 abc 文件 , 把前三个文件依次拼进 merge.txt . 下面补全排序和资源关闭 , 按字节连接 , 不自动补换行 . 先列目录再建输出 , 且拒绝覆盖已有目标 .

```java
import java.util.Arrays;
import java.util.Comparator;
import org.apache.hadoop.conf.Configuration;
import org.apache.hadoop.fs.*;
import org.apache.hadoop.io.IOUtils;

public class Merge {
  public static void main(String[] args) throws Exception {
    Configuration conf = new Configuration();
    Path dir = new Path("hdfs://localhost:9000/user/hadoop");
    try (FileSystem fs = dir.getFileSystem(conf)) {
      System.out.println(fs.exists(new Path(dir, "input.txt")));
      FileStatus[] files = fs.listStatus(dir,
          p -> !p.getName().endsWith(".abc"));
      Arrays.sort(files, Comparator.comparing(f -> f.getPath().getName()));
      try (FSDataOutputStream out = fs.create(new Path(dir,"merge.txt"), false)) {
        for (FileStatus f : files) {
          if (!f.isFile()) continue;
          try (FSDataInputStream in = fs.open(f.getPath())) {
            IOUtils.copyBytes(in, out, 4096, false);
          }
        }
      }
    }
  }
}
```

在 Eclipse 建 Java 工程 , 通过 Libraries 中的 Add External JARs 加入 `/usr/local/hadoop/share/hadoop/` 下 common、common/lib、hdfs、hdfs/lib 中匹配版本的 JAR , 把 core-site.xml 和 hdfs-site.xml 放进类路径 . 以 Merge 为入口运行或导出 JAR 后执行 `hadoop jar merge.jar Merge` . `exists` 只检查指定文件 , 给定五个文件时返回 false . 复制参数末尾的 false 让公共输出流在下一轮仍可写 . 若五个文件内容分别是 `this is 文件名` 加一个 LF 换行 , 前三个文件各 18 字节 , 输出 54 字节 . 执行 `hdfs dfs -cat /user/hadoop/merge.txt` 应依次看到三行 , 分别以 file1.txt、file2.txt、file3.txt 结尾 . 检查输出长度应等于三个输入长度之和 , 再检查内容次序 , 才能区分丢字节和拼接次序错误 .
