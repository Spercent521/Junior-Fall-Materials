# 第2章 大数据处理架构Hadoop

一批网页分散到多台服务器之后 , 谁知道每一块在哪里 , 谁决定程序在哪台机器上跑 ? 把存储、资源管理和计算分开 , 就能从一台电脑上的实验推到多机部署 .

## 2.1 概述

### 2.1.1 Hadoop简介

Hadoop 是 Apache 的开源分布式处理框架 . HDFS 把大文件拆成块并保存副本 . MapReduce 让多台机器分别处理输入 , 再按键汇总结果 . 若某台机器宕机 , 其他机器有可读副本且任务可重做 , 框架就有机会恢复进度 .

### 2.1.2 Hadoop发展简史

搜索引擎 Nutch 抓取的网页越来越多 , 单机保存和建索引遇到瓶颈 . 借鉴 Google 文件系统和 MapReduce 的思路 , 项目实现了 NDFS 和并行计算组件 , 2006 年这些基础能力独立为 Hadoop , 2008 年成为 Apache 顶级项目 . 框架本身以 Java 实现 , 也可接入其他语言的处理程序 . 它们同样适用于日志统计 .

### 2.1.3 Hadoop的特性

普通机器可横向扩充容量 , 副本和重试提高可靠性 , 让计算靠近输入可减少网络流量 . 这些机制分别消耗额外磁盘、计算时间和调度成本 . 若所有输入最终挤到同一个汇总任务 , 加机器也不能让这个任务自动并行 .

### 2.1.4 Hadoop的应用现状

企业可以让离线作业从历史日志建立索引 , 让查询系统读取索引回答在线请求 . 这样用户查询不用每次扫描全部原始数据 , 代价是结果只新到上次成功构建的时刻 .

### 2.1.5 Apache Hadoop版本演变

1.x 的 MapReduce 同时负责计算和资源管理 . 2.x 把资源管理交给 YARN , 让不同引擎共享集群 . 命名空间是文件路径及其目录层次 . HDFS 的高可用通过备用服务接管同一命名空间 , 联邦则把不同命名空间交给不同管理者 . 3.x 加入纠删码、基于路由器的联邦、多名称节点配置和节点内磁盘均衡 . 纠删码把数据和校验片段分开保存 , 节省冗余空间 , 但重建要读其他片段并计算 .

### 2.1.5 Hadoop各种版本

Apache 社区版与 Cloudera、Hortonworks 等发行方案还涉及集成组件、管理工具和支持服务的区别 . 选发行版与选核心版本是两个问题 .

还要检查组件间的版本兼容、稳定发行记录、社区活跃程度和支持成本 . 开放源代码不会消除集成和运维成本 .

## 2.2 Hadoop生态系统

![存储和资源层支撑多个引擎，查询工具位于引擎上方](./pic_chap02-大数据处理架构Hadoop/slide015-stack.png)

从一次报表作业读图 . Flume 收集日志 , Sqoop 导入关系表 , HDFS 保存文件 . Hive 把查询交给计算引擎 , YARN 给任务分配资源 . MapReduce 擅长阶段明确的批处理 , Tez 组织多阶段依赖 , Spark 能缓存重复使用的数据 . 要快速查询单条记录 , 可把结果写入 HBase .

ZooKeeper 协调分布式服务 , Oozie 决定导入和报表的先后 , Ambari 管理机器和服务 . 华为平台也包含 HDFS、YARN、Hive 等层 , 平台额外把开发入口和集群管理整合起来 .

事件连续到达时 , Kafka 可按主题保留消息供多个消费者读取 , Storm 持续处理事件 , 离线分析则可用 Pig Latin 表达清洗与分组 . 同一条日志既能用于即时告警 , 也能进入次日报表 .

## 2.3 Hadoop的安装与使用

### 2.3.1 Hadoop安装之前的预备知识

以下沿用 Ubuntu、JDK 8 和 Hadoop 3.1.3 的实验环境 . Shell 是解释命令的程序 , 当前目录决定相对路径 , 环境变量决定能否找到程序 . 单机模式直接操作本地文件 , 伪分布式让多个服务进程在一台机器上通信 , 完全分布式才把它们分散到不同机器 .

### 2.3.2 安装Linux虚拟机

实验镜像为 Ubuntu 16.04 或 18.04 . 先检查处理器架构和硬件虚拟化支持 , 再在 VirtualBox 创建虚拟机 , 分配内存和虚拟硬盘 , 挂载 Ubuntu 安装镜像 , 安装到虚拟硬盘后从该盘启动 . 宿主机下载的安装包要通过共享目录传入或在虚拟机中重新下载 . 后续命令在客体系统内执行 .

### 2.3.3 安装双操作系统

另一条路径是用安装介质引导 , 在独立磁盘空间安装 Ubuntu 并配置启动选择 . 两个系统轮流直接使用硬件 . 分区会影响原系统数据 , 实验只需要一种可用的 Linux 环境 .

### 2.3.4 Hadoop的安装与使用（单机/伪分布式）

下面采用 Ubuntu 18.04 的实验路径 . 若缺少账户 , 管理员可以用 `sudo useradd -m -s /bin/bash hadoop` 建立带主目录的用户 , 再用 `sudo passwd hadoop` 设置独立口令 . 输入密码时终端默认不回显 . 后续用有安装目录权限的 hadoop 用户操作 . 将二进制包解压到 `/usr/local/hadoop` , 配置 Java 环境 . 批量启停脚本通过 SSH 联系目标主机 , 伪分布式也要检查本机登录 . 若批量脚本无法登录 , 先检查 SSH 服务是否运行、该用户的公钥是否已获目标账户授权 . 先验证程序 , 再验证服务 , 可以区分路径错误和网络错误 .

```bash
export JAVA_HOME=/usr/lib/jvm/jdk1.8.0_162
export HADOOP_HOME=/usr/local/hadoop
export PATH="$JAVA_HOME/bin:$HADOOP_HOME/bin:$HADOOP_HOME/sbin:$PATH"
java -version
hadoop version
ssh localhost hostname
```

上面的环境变量只对当前 Shell 及其子进程生效 . 要让新终端也可用 , 可将 export 行写入 `~/.bashrc` , 执行 `source ~/.bashrc` 重新加载 . 守护进程还应在 `etc/hadoop/hadoop-env.sh` 中指定同一路径 .

在 `etc/hadoop` 下的两个文件分别写入以下配置 . 前者指定默认文件系统和临时目录 , 后者让一个数据节点只承担一份副本 , 并把目录元数据和块分开保存 . 目录必须可写 .

```xml
<!-- core-site.xml -->
<configuration>
  <property><name>fs.defaultFS</name><value>hdfs://localhost:9000</value></property>
  <property><name>hadoop.tmp.dir</name><value>file:/usr/local/hadoop/tmp</value></property>
</configuration>
```

```xml
<!-- hdfs-site.xml -->
<configuration>
  <property><name>dfs.replication</name><value>1</value></property>
  <property><name>dfs.namenode.name.dir</name><value>file:/usr/local/hadoop/tmp/dfs/name</value></property>
  <property><name>dfs.datanode.data.dir</name><value>file:/usr/local/hadoop/tmp/dfs/data</value></property>
</configuration>
```

仅对首次使用的空命名空间执行 `hdfs namenode -format` 初始化 . 已有数据时重复格式化会破坏元数据 . 配置好守护进程的 JAVA_HOME 后用 `start-dfs.sh` 启动 , `jps` 看进程 , `hdfs dfs -ls /` 验证能否访问根目录 . `hadoop fs` 可按 URI 访问不同文件系统 , `hadoop dfs` 是旧写法 . 这里只验证 HDFS , 若要由 YARN 调度作业 , 还需配置 mapred-site.xml 和 YARN 服务 .

## 2.4 Hadoop集群的部署与使用

### 2.4.1 Hadoop集群中有哪些节点类型

NameNode 管目录和块映射 , DataNode 存内容 , SecondaryNameNode 定期合并镜像与日志 . 最后一个角色生成检查点 , 不能直接代替失效的主节点提供服务 .

### 2.4.2 集群硬件配置

文件和块越多 , 名称节点维护索引所需内存越大 . 工作机扫描数据看磁盘带宽 , 解析数据看 CPU , 按键重分发看网络 . 旧架构中的 TaskTracker 是工作机上的任务执行角色 .

### 2.4.3 集群规模要多大

每周新增 1 TB , 三副本要 3 TB . 若日志和中间文件另占上述容量的 30% , 每周就是 3.9 TB . 按每机可用 4 TB , 两年 104 周需 405.6 TB , 除以 4 后向上取整为 102 台 . 若要求总盘量始终空出 30% , 应改用 3 除以 0.7 , 两种比例的分母不同 .

### 2.4.4 集群网络拓扑

同机架机器经架顶交换机互通 , 跨架流量还要经过上行链路 . 让副本跨机架可承受整架掉电 , 同时要控制跨架复制和洗牌的流量 .

### 2.4.5 集群的建立与安装

统一主机名解析、账户、Java 和软件版本 , 配置各机实际可达的服务地址和工作节点名单 , 再启动和检查注册情况 . 手工配置适合验证少量机器 , 节点增加后可用自动化安装复用软件清单和配置模板 . 多机若仍填 localhost , 每台机器都会寻找自己的名称节点 .

### 2.4.6 Hadoop集群基准测试

TestDFSIO 用并行文件读写检查存储吞吐 . 排序作业还要把中间结果经网络送到汇总端 . 前者正常、后者慢时 , 应进一步检查网络、排序和任务间数据分配 .

### 2.4.7 在云计算环境中使用Hadoop

例如把输入放在 S3 , 临时租用 EC2 实例运行 MapReduce , 输出写回 S3 并验证后再结束实例 . 若长期反复扫描同一数据 , 可先复制到集群 HDFS , 借助本地读取摊薄初次复制的成本 . 云主机缩短采购周期 , 但释放前仍要确认副本是否安全、数据是否已迁出 . 容量测算决定起点 , 基准测试和实际作业耗时决定扩容方向 .
