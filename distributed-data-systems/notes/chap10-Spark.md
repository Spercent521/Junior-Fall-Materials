# 第10章 Spark

统计包含某个词的行数只需扫一遍文件 . 如果又要更换关键词、训练多轮模型 , 反复读取同一份输入就会占去大量时间 . Spark 将两个问题分开处理 . 执行时尽量复用已有分区 , 分区丢失时根据生成过程重算 . 要判断哪些数据能复用 , 先得看计算如何被切成任务 .

## 10.1 Spark概述

### 10.1.1 Spark简介

Spark 是从伯克利 AMP 实验室发展起来的分布式并行计算框架 , 2009 年开始研发 , 2013 年进入 Apache 孵化器 . 它支持多种语言和集群管理方式 , 可以从 HDFS 等外部系统取数 . 历史排序案例中 , Hadoop MapReduce 和 Spark 处理 100 TB 分别用时 72 和 23 分钟 , 时间比约 3.13 . 两次使用的机器数为 2000 和 206 , 硬件、配置也可能不同 , 这个比值不能用来预测任意作业的加速效果 .

### 10.1.2 Scala简介

Scala 运行在 Java 虚拟机上 , 可调用 Java 库 , 也能把函数当作参数 . `line => line.contains("Spark")` 表示输入一行 , 返回该行是否含有指定字串 . 把这个判断传给筛选操作 , 就能让每个分区执行相同规则 . 交互式解释器逐次读取、求值并显示结果 , 适合先用小样本检查规则 .

### 10.1.3 Spark与Hadoop的对比

这里比较的是 Spark 和 Hadoop MapReduce 的计算过程 . 多个独立 MapReduce 作业串联时 , 上一作业的输出通常先写入文件系统 , 下一作业再读取 . 反复训练逻辑回归模型时 , 样本可以不变 , 每轮变化的主要是模型参数 . Spark 可以缓存样本 , 避免同样的解析和读取工作 . 内存不足、缓存失效、跨机重分区时仍可能访问磁盘或网络 . 两种引擎都可以使用 HDFS .

## 10.2 Spark生态系统

批报表可等到小时级 , 交互查询希望几秒内得到反馈 , 持续到达的事件又需要不断刷新结果 . 分别部署 MapReduce、Impala 和 Storm 时 , 格式转换、集群资源协调和维护都会增加成本 . 伯克利数据分析软件栈 BDAS 将 Spark Core 放在多个上层接口之下 , 复用调度、容错和存储能力 .

Spark SQL 给数据附加列名和类型以支持查询 . 经典 Spark Streaming 将 Kafka 等来源的流切成一系列小批 . MLlib 面向分类、回归、聚类和协同过滤 , GraphX 面向顶点和边 . 比如交易分析可以先用 SQL 选出历史样本 , 再用 MLlib 建模 . 使用同一套框架减少交接成本 , 仍需为不同任务选择合适的数据结构和响应目标 .

## 10.3 Spark运行架构

### 10.3.1 基本概念

弹性分布式数据集（RDD）是只读、分区的记录集合 . 分区是能够单独参与计算的数据片段 . 把数据集看成点 , 从输入向结果画有向边 , 得到描述依赖的有向无环图（DAG） . 迭代时每轮生成新的数据集 , 依赖从旧版本指向新版本 , 不会倒过来依赖自身 .

应用 Application 是一次用户程序运行 . 一次求结果的操作可触发作业 Job . 作业按数据交换边界划成阶段 Stage , 每阶段对要计算的分区分别发出任务 Task . Executor 是实际运行这些任务的进程 . 一个进程可先后运行多个任务 , 分区数不能当作机器数 .

### 10.3.2 架构设计

Driver 运行主程序并持有 SparkContext . 它是应用与集群交互、创建 RDD 和提交作业的执行上下文 . 集群管理器负责分配资源 , 工作节点在这些资源中启动应用的 Executor . Executor 用线程执行任务 , 通过 BlockManager 管理内存和磁盘上的数据块 . 计算结果可以汇总到 Driver , 也可由各分区写入外部存储 . 把大表全部取回 Driver 会重新引入单机容量限制 .

### 10.3.3 Spark运行基本流程

Driver 创建执行上下文并取得执行资源 . 需要结果时 , DAGScheduler 分析依赖并划分阶段 , 把就绪的一组任务交给 TaskScheduler , 由后者派给可用 Executor . 上游任务报告成功和输出位置后 , 下游才能取到所需数据 . 应用结束后释放资源 .

调度器会在就近读取和尽快启动之间权衡 . 补充例子中 , 等待本地空位约 2 秒、搬运数据约 10 秒 , 短暂等待可能更快 . 若某个任务异常迟缓 , 还可以推测执行另一份尝试 . 因此直接在任务内发送不可重复的外部通知可能产生重复效果 .

### 10.3.4 RDD运行原理

#### 设计背景与RDD概念

RDD 提供整批变换 , 适合对所有记录采用同一规则 . 需要异步修改单条共享状态的在线服务不能直接把它当作可写数据库 . 转换操作返回新 RDD , 行动操作要求结果 . 下面使用 Spark Shell 已有的 sc , 用三个字符串替代外部文件 , 以便验证 .

```scala
val fileRDD = sc.parallelize(Seq("Hello World", "hello world", "Hello World twice"), 2)
val filterRDD = fileRDD.filter(_.contains("Hello World"))
filterRDD.cache()
filterRDD.count()
```

这里 `parallelize` 将本地集合分成两个分区 , Scala 表达式中的 `_` 代表当前字符串 . filter 只登记规则 , cache 标记计算后保留分区 . 第一次 count 才触发读取和判断 . 第 1、3 行匹配 , 第 2 行大小写不同 , 结果为 2 . 即使一行重复出现两次目标词 , 仍只贡献一行 . 改用下面的 PySpark 小写条件时 , 同一输入只命中第二行 .

```python
fileRDD = sc.parallelize(["Hello World", "hello world", "Hello World twice"], 2)
matches = fileRDD.filter(lambda line: "hello world" in line).cache()
print(matches.count())
```

#### RDD特性

转换记录了子分区怎样由上游生成 , 这组关系称为血缘（Lineage） . 若一个已缓存的筛选结果分区丢失 , 仍可读取对应输入并重做筛选 . 前提是输入还能访问、规则能重复得到相同结果 . 缓存减少重算 , 可靠检查点把中间结果保存到稳定存储以截短过长的重算路径 , 二者用途不同 .

#### RDD之间的依赖关系

对一条依赖 , 固定一个父分区 , 数它的记录可能流向几个子分区 . 至多一个叫窄依赖 , 可能多个叫宽依赖 . 多个父分区汇到一个子分区仍可能是窄依赖 , 失去这个子分区时却可能要重读全部父分区 .

![左侧逐个追踪父分区只到一个目标，右侧一个父分区的记录可分送多处](./pic_chap10-Spark/slide034-dependency.png)

map、filter、普通 union 可直接沿分区处理 . 按键分组通常需要 Shuffle , 即把不同机器上的同键记录重分配到同一目标分区 . join 要分两侧判断 . 若两边已按相同分区器对齐 , 读取对应分区就能匹配 . 若只有一侧对齐 , 另一侧仍须重新分发 . 键值看起来相近不能保证对齐 .

#### Stage的划分

从输出沿依赖反向走 . 能在一个分区内连续完成的转换尽量放在同一阶段 , 遇到需要 Shuffle 的依赖便划开 . 产生供下游拉取的数据的阶段叫 ShuffleMapStage , 最后返回或写出结果的阶段叫 ResultStage . 纯筛选计数可以只有一个结果阶段 .

![从右侧 G 回溯到 B 和 F，再从 B 回溯到 A，观察三块阶段边界](./pic_chap10-Spark/slide040-stages.png)

图中 A 按键分组产生 B , A 的各分区先写出分组所需的片段 , 形成第一阶段 . 另一支 C 经 map 得到 D , 再与 E 做 union 得到 F , 形成第二阶段 . 分区 7 生成 9 后能直接继续到 13 , 无须等 8 生成 10 . 第三阶段取齐 B、F 两侧对应的数据完成连接 G , 写回 HDFS . 阶段号描述依赖 , 两个独立上游可以并行 .

#### 分区与Shuffle

哈希分区用键哈希值对分区数取非负余数 . 3 个分区时 , 哈希值 4、7 都进 1 号区 , 仍按原键分别聚合 . 范围分区从样本估计分界点 , 按键的大小划段 , 有利于有序读取 . 若某一个键占据一半记录 , 两种办法都无法把这个键分到不同目标而仍保持同键同区 .

Shuffle 写端按目标分桶 , 读端从所有写端取得属于自己的桶 . 若两个输入分区分别含 `a b` 和 `a c` , 目标要求 a 在第一区、b 和 c 在第二区 , 则两位写者都要给两个读者准备数据 . 丢失一个桶可能需要重新运行相应的上游任务 .

#### RDD运行过程

创建数据集后 , 转换描述依赖 , 行动提出结果要求 , 阶段划分决定何处等待和交换 , 任务调度决定由谁执行 . 换成 SQL 时 , 用户不再逐个写出这些转换 , 需要另一个组件生成计划 .

## 10.4 Spark SQL

### 10.4.1 从Shark说起

Shark 复用 HiveQL 的解析与计划优化 , 再将底层执行替换为 Spark . 这样能利用已有查询语法 , 但定制优化受上游实现限制 , 按进程隔离设计的代码在多线程环境中还要检查共享状态 .

### 10.4.2 Spark SQL设计

带模式的数据集提供字段名称和类型 , 早期接口称 SchemaRDD . Catalyst 负责分析和优化查询计划 , 再生成实际执行方式 . 例如只求某地区订单总额 , 逻辑上先筛选地区再合计金额 . 若数据源支持 , 读取时就可跳过无用列 . Hive 元数据帮助解释表 , 底层数据也可以来自 JSON、HDFS 等来源 . SQL 描述结果 , 具体执行仍有分区与交换成本 .

## 10.5 Spark的部署和应用方式

### 10.5.1 Spark三种部署方式

课程所列的资源管理选项包括 Spark 自带的 Standalone、Mesos、YARN , 列表另列 Kubernetes . 它们改变 Executor 由谁分配和启动 . 选择 YARN 时 , 应用向已有集群申请容器 , 无须另建独占全部机器的资源池 .

### 10.5.2 从Hadoop+Storm架构转向Spark架构

Lambda 架构用批处理重算完整历史 , 用实时路径补充近期变化 , 查询端合并两边结果 . 改用 Spark 批处理和经典 Spark Streaming 可复用代码和平台 . 微批要等待批次边界 , 若要求逐事件极低延迟 , 应先测量端到端时延 .

### 10.5.3 Hadoop和Spark的统一部署

已有 MapReduce 与 Spark 可以共用 YARN 和 HDFS . 计算框架按需申请资源 , 保留原始数据位置和已有批作业 . 共享也会引入竞争 , 要给交互式任务留下足够资源 .

## 10.6 Spark编程实践

### 10.6.1 Spark安装

以下使用课程的 Java 8、Spark 2.4.0、Scala 2.11.12 和 sbt 1.3.8 . 在 Linux 上将 `spark-2.4.0-bin-without-hadoop.tgz` 解压并把目录命名为 `/usr/local/spark` . 此包依赖外部 Hadoop . 首次设置时复制 `conf/spark-env.sh.template` 为 `conf/spark-env.sh` , 在其中加入下行 , 让运行环境能找到 Hadoop 的类 .

```bash
export SPARK_DIST_CLASSPATH=$(/usr/local/hadoop/bin/hadoop classpath)
```

### 10.6.2 启动Spark Shell

执行 `/usr/local/spark/bin/spark-shell --master 'local[2]'` , 在 Scala 提示符下直接使用已有的 sc . local[2] 在本机使用两个工作线程 . 读取本机文件用 file URI , 读取 HDFS 前要启动相应服务 .

### 10.6.3 Spark RDD基本操作

```scala
val textFile = sc.textFile("file:///usr/local/spark/README.md")
textFile.count()
textFile.filter(line => line.contains("Spark")).count()
val words = textFile.flatMap(_.split("\\s+")).filter(_.nonEmpty)
val counts = words.map(w => (w, 1)).reduceByKey(_ + _)
counts.take(10)
```

随安装包的示例读数为 95 行 , 其中 17 行含 Spark , 换文件后要重新计数 . flatMap 将每行拆出的多个词摊平成记录 , map 为每词配 1 , reduceByKey 汇总同键 . 若输入两行 `Spark Spark` 和 `Spark SQL` , 含 Spark 的行有 2 行 , 但词频为 Spark 3、SQL 1 . 输出顺序未作保证 .

groupByKey 保留同键的所有值 , 直接求和时用 reduceByKey 可以先局部合并 . reduce 将整个集合归约到一个值 , 分布式求和允许改变合并顺序 . first 取首项 , take 只取指定上限 , collect 收回全部元素 , foreach 在执行端对每项执行操作 . 大结果应避免 collect .

### 10.6.4 Spark应用程序

在 `~/sparkapp/src/main/scala/SimpleApp.scala` 写入以下程序 . 独立程序要自行创建并关闭上下文 . 两次统计共享原始行 , 缓存放在分支之前 .

```scala
import org.apache.spark.{SparkConf, SparkContext}
object SimpleApp {
  def main(args: Array[String]): Unit = {
    val sc = new SparkContext(new SparkConf().setAppName("Simple Application"))
    try {
      val data = sc.textFile("file:///usr/local/spark/README.md", 2).cache()
      val a = data.filter(_.contains("a")).count()
      val b = data.filter(_.contains("b")).count()
      println(s"Lines with a: $a, Lines with b: $b")
    } finally { sc.stop() }
  }
}
```

在项目根目录建 `simple.sbt` . 双百分号使依赖名称带上 Scala 二进制版本 , 须与运行环境匹配 .

```scala
name := "Simple Project"
version := "1.0"
scalaVersion := "2.11.12"
libraryDependencies += "org.apache.spark" %% "spark-core" % "2.4.0"
```

假定 sbt 启动程序在 PATH 中 , 在根目录执行以下命令 .

```bash
sbt sbtVersion
sbt package
/usr/local/spark/bin/spark-submit --master 'local[2]' --class SimpleApp target/scala-2.11/simple-project_2.11-1.0.jar
```

示例 README 的记录为 62 行含 a , 31 行含 b . 两组不是互斥的 . 以 `ab`、`aaa`、`B` 三行为例 , 前两行含小写 a , 只有第一行含小写 b , 故结果为 2 和 1 . 第二次行动仍须执行自己的筛选 , 但能复用第一次读入并留在缓存中的分区 .
