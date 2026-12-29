# 第7章 MapReduce

如果一本书分给三个人各读一部分 , 三个人都能统计自己读到的词 . 困难在于同一个词可能散落在任何一部分 , 最后由谁给出唯一的总数 ? MapReduce 让程序员选择把哪些记录归为一组 , 再由框架完成跨机器搬运 . 掌握这两种职责 , 就能用同一模型处理词频、表连接和矩阵乘法 .

## 7.1 概述

### 7.1.1 分布式并行编程

数据增长超过单机处理能力时 , 可以用一批普通机器并行扫描不同部分 . 若由程序显式组织消息通信 , 还要处理慢节点、传输和失败重算 . Google 提出的 MapReduce 把通信限制为按键重分发 , Hadoop 提供了它的开源实现 . 与可灵活收发消息的 MPI 相比 , 这种约束降低了大批量数据处理的编程负担 , 却不适合每一步都要交换少量信息的紧密协作或实时交互 .

### 7.1.2 MapReduce模型简介

Map 将每条记录独立变换成若干中间结果 , Reduce 汇总同一键下的全部值 . 若处理一条记录必须先知道另一台机器刚算出的状态 , 就不能直接这样拆 . 调度器尽量在持有输入副本的机器上运行 Map , 省下传送大块原文的代价 . 程序通常用 Java 编写 , 也可以通过 Streaming 或 Pipes 接入其他语言 .

### 7.1.3 Map和Reduce函数

键是决定如何分组的标记 , 允许重复 . 把输入记为 `(k1,v1)` , Map 可输出零到多个 `(k2,v2)` . 例如一行 `a b a` 输出 `(a,1)、(b,1)、(a,1)` . 框架把同键的值交给一次 Reduce 调用 , 即 `(a,[1,1])` 和 `(b,[1])` 分别交给求和函数 , 得到 `(a,2)` 与 `(b,1)` . 一般情况下用户还可以改变输出键和值的类型 .

## 7.2 MapReduce的体系结构

这里采用 Hadoop 1.x 的调度模型 . Client 提交一个作业并查询进度 . JobTracker 维护全局资源和任务状态 , TaskTracker 定期发心跳 , 报告本机进度和空闲槽位 , 并执行启动或终止任务的命令 . Map 和 Reduce 各占相应类型的槽位 , 一个任务完成后槽位可以复用 .

一台机器失联时 , 调度者可把失败任务重新分派 . 即使某个 Map 已算完 , 若它的本地中间文件随机器一起丢失 , 仍可能要从输入副本重算 . 因此任务对外发送通知等副作用要能处理重试 .

## 7.2 MapReduce工作流程

### 7.2.1 工作流程概述

输入和最终结果通常在 HDFS , Map 的中间结果暂存执行机本地 . 下面的图中 , 左侧每个 Worker 从一个分片读入 , 中间竖条表示分给不同 Reduce 的部分 . 沿任一右侧 Worker 的入边逆向追踪 , 就知道它为什么需要从多台机器取数 .

![分片、Map 工作节点、本地中间文件、Reduce 工作节点和输出文件之间的对应](./pic_chap07-MapReduce/slide035-workers.png)

同阶段任务不用相互发送消息 . Map 可以就近读取原始块 , 但 Reduce 需要同一分区在各机器上的全部片段 , 没有单一输入位置 .

### 7.2.2 MapReduce各个执行阶段

InputFormat 描述输入如何切成逻辑分片 InputSplit . 分片只记位置、长度等信息 , HDFS 的块才是物理存储单位 . RecordReader 按记录边界解析分片 , 即使一行跨越块边界也应由一个读取者完整交付 . 普通未压缩文本的输入键是行首字节偏移 . 例如 `abc` 后有一个单字节换行 , 第二行的键是 4 .

一个分片对应一个 Map 任务 , 任务数可以多于机器数 . Reduce 数量另行设置 , 受可用并行度、中间数据量和任务开销制约 . Map 输出经过 Shuffle 重排后才按键调用 Reduce . OutputFormat 负责检查和写出 , 常规文件输出要求目录事先不存在 , 每个 Reduce 通常各写一个结果分片 .

### 7.2.3 Shuffle过程详解

Shuffle 是把散在各 Map 上的中间记录按目标分发并按键整理的全过程 . 先看图中红线 . 一个 Map 的输出分成若干段 , 不同 Reduce 各取一段 . 再看指向右侧的其他连线 , 同一个 Reduce 还接收其他 Map 的对应段 .

![左侧缓存和多次溢写形成有序分区，右侧汇集来自各 Map 的同号分区](./pic_chap07-MapReduce/slide019-shuffle.png)

**Map 端 . ** 设有 $R$ 个 Reduce , 简化分区规则是 $p=h(k)\bmod R$ , 即把键 $k$ 的非负哈希值除以任务数取余 . 若 $R=3$ , 哈希值 7 和 10 都送往分区 1 . 它们若是不同键 , 仍分别求和 . 相同键一定同区 , 但热门键也可能使一个分区远大于其他分区 .

键值序列化后先写内存 , 攒成批再写盘 . 按 100 MB 缓存、阈值 0.8 的示例 , 约 80 MB 时后台开始溢写 , 剩余约 20 MB 可接收新结果 . 若后台跟不上 , 写入仍会等待 . 各分区按键排序后可做局部合并 , 形成有序溢写文件 . 一个 Map 结束前再把这些文件按分区归并到本地输出 .

**合并与归并 . ** Merge 把有序段按键穿插排列 , 两个 1 仍是两个值 . Combiner 可在局部将两个 1 算成 2 , 减少传输 . 它可能一次也不执行 , 也可能在溢写和多文件归并时反复执行 , 所以跳过或重复局部聚合都必须保持结果 . 补充反例中 , 两组观测为 2、4 和单独的 12 . 先算组均值再平均得 7.5 , 实际均值是 18 除以 3 得 6 . 传递 "和、个数" 两项 , 分别相加后只在最后做除法才正确 .

**Reduce 端 . ** 在 YARN 模型中 , Reduce 任务向该作业的 ApplicationMaster 获取已经完成的 Map 位置信息 , 再并发拉取本分区 . 复制可以和其他 Map 运行重叠 . 内存不足时先归并有序段并写盘 . 例如 50 个文件每组处理 10 个 , 分成 5 组得到 5 个较大文件 , 最后可边归并边向用户函数提供按键分组的值 . 必须收齐相关输入后 , 才能得出完整的总数 .

## 7.3 实例分析 : WordCount

### 7.3.1 WordCount程序任务

输入三行 `Hello World`、`Hello Hadoop`、`Hello MapReduce` , 按空白切词并区分大小写 . 所求是每个单词一行的频数 . Hello 每行一次 , 另三个词各一次 , 共 6 个词 . 若要求整个输出按键排序 , 小例子可用一个 Reduce . 多个哈希分区各自有序 , 直接拼接通常不能得到全局顺序 .

### 7.3.2 WordCount设计思路

每遇到一个词就输出一次 1 , 忽略原来的行位置 . 把单词放在键里 , 才会让同词跨行、跨文件聚在一起 . 若把行位置放在键里 , 得到的将是各行的词数 .

### 7.3.3 WordCount具体执行过程

调度者把分片交给可用机器 , 机器把词频对按目标分区写到本地 . 每个 Reduce 从所有 Map 取同号分区 , 遍历每个单词的值序列并求和 . 只有所有必要的结果文件成功提交 , 整个作业才完成 .

### 7.3.4 一个WordCount执行过程的实例

换用有行内重复的三行 , 假设每行一个 Map , 全局一个 Reduce .

```text
Hello World Bye World
Hello Hadoop Bye Hadoop
Bye Hadoop Hello Hadoop
```

不用 Combiner , 12 个词各传一次 1 . 若每行做一次局部求和 , 第一行传 Hello 1、World 2、Bye 1 , 后两行各传 Hello 1、Hadoop 2、Bye 1 , 共 9 对 . Reduce 输出 Bye 3、Hadoop 4、Hello 3、World 2 . 合计仍为 12 , 且 Hadoop 的两个局部计数都是 2 , 所以 Reduce 必须累加值 , 不能只数值的个数 .

## 7.4 MapReduce的具体应用

### 7.4.1 MapReduce在关系代数运算中的应用

关系可以看作表 , 一行叫元组 , 列对应属性 . 选择按条件保留行 , 只需 Map 过滤 . 投影只保留指定列 , 若按集合语义要求去重 , 就用保留后的整行作键 , Reduce 每组只输出一次 .

对列结构兼容的表 R、S , 用整行作键、来源表名作值 . 组内出现任一来源就属于并集 , 同时出现两个来源才属于交集 , 只有 R 才属于 R 减 S . 用来源标记可以防止 R 的两条重复记录冒充两表都有 .

自然连接要求共同列相等 . 雇员与部门表按部门名分组 , 订单和明细则按订单号分组 . 订单 1 的主表记录是 `(1,a,d1)` , 两条明细为 `(1,10,1)`、`(1,20,3)` . Map 输出以 1 为键 , 值分别带有 Order 或 Item 标签 . Reduce 把两侧交叉配对得到 `(1,a,d1,10,1)` 和 `(1,a,d1,20,3)` . 同键左边有 $m$ 行、右边有 $n$ 行 , 就产生 $mn$ 行 , 缺一侧则内连接无输出 .

### 7.4.2 分组与聚合运算

若只关心订单总件数 , 仍按订单号分组 , 但只从明细输出数量 . 订单 1 求和得到 4 件 , 计数得到 2 条明细 , 平均为每条 2 件 , 最小值 1 , 最大值 3 . 分组键决定比较范围 , 值和聚合函数决定指标 .

### 7.4.3 矩阵-向量乘法

矩阵 $M$ 是按行列排好的数表 , $m_{ij}$ 表示第 $i$ 行第 $j$ 列 . 向量 $V$ 给每一列一个权重 $v_j$ . 有 $n$ 列时 , 每行输出一个加权和 $x_i=\sum_{j=1}^{n}m_{ij}v_j$ , 求和号表示从第一列加到最后一列 .

补充算例中 , 第一行是 2、3 , 权重是 4、5 . Map 按列找到权重 , 发出 `(1,8)` 与 `(1,15)` , Reduce 按行号相加得到 23 . 向量放不进内存时 , 将矩阵沿列分条 , 向量按相同列范围分段 . 各任务只需读匹配的权重段 , 仍以原行号汇总 .

### 7.4.4 矩阵乘法

右侧矩阵 $N$ 的每一列都是一套权重 . 它的行数必须等于 $M$ 的列数 . 要算结果第 $i$ 行第 $k$ 列 , 用共享下标 $j$ 配对 , 得到 $p_{ik}=\sum_{j=1}^{n}m_{ij}n_{jk}$ .

第一轮按 $j$ 连接 . Map 分别发出 `(j,(M,i,mij))` 和 `(j,(N,k,njk))` , Reduce 将左右两侧交叉相乘并保留目标坐标 . 第二轮改用 `(i,k)` 作键汇总乘积 . 沿用第一行 2、3 , 若右侧两列分别是 4、5 和 1、2 , 第一轮在 $j=1$ 产生 8 和 2 , 在 $j=2$ 产生 15 和 6 . 第二轮按列分别得到 23 和 8 . 若始终按 $j$ 求和 , 就会混淆两个输出位置 .

## 7.5 MapReduce编程实践

### 7.5.1 任务要求

文件 A 有两行 `China is my motherland` 和 `I love China` , 文件 B 有一行 `I am from China` . 期望 China 3 次、I 2 次 , is、my、motherland、love、am、from 各一次 , 共 11 次 .

### 7.5.2 编写Map处理逻辑

输入位置无需参与统计 , 用 Object 接收 . Text 和 IntWritable 是 Hadoop 能序列化的文本和整数 . StringTokenizer 按空白切分 , 每个词通过 `context.write` 输出一份计数 . 标点不会自动去掉 .

### 7.5.3 编写Reduce处理逻辑

同词的值以 Iterable 提供 , 循环取出整数后累加 . 每次进入新键的调用重新置零 . 这里假设单词计数不超过 Java int 范围 , 超出时需同步改用长整数类型 .

### 7.5.4 编写main方法

下面整合两个示例版本 , 使用输入目录和输出目录两个参数 , 启用可选的局部求和并指定一个 Reduce . 保存为 WordCount.java .

```java
import java.io.IOException;
import java.util.StringTokenizer;
import org.apache.hadoop.conf.Configuration;
import org.apache.hadoop.fs.Path;
import org.apache.hadoop.io.*;
import org.apache.hadoop.mapreduce.*;
import org.apache.hadoop.mapreduce.lib.input.FileInputFormat;
import org.apache.hadoop.mapreduce.lib.output.FileOutputFormat;
import org.apache.hadoop.util.GenericOptionsParser;

public class WordCount {
  public static class MyMapper extends Mapper<Object,Text,Text,IntWritable> {
    public void map(Object key, Text line, Context ctx)
        throws IOException, InterruptedException {
      StringTokenizer it = new StringTokenizer(line.toString());
      while (it.hasMoreTokens())
        ctx.write(new Text(it.nextToken()), new IntWritable(1));
    }
  }
  public static class MyReducer extends Reducer<Text,IntWritable,Text,IntWritable> {
    public void reduce(Text key, Iterable<IntWritable> values, Context ctx)
        throws IOException, InterruptedException {
      int sum = 0;
      for (IntWritable v : values) sum += v.get();
      ctx.write(key, new IntWritable(sum));
    }
  }
  public static void main(String[] args) throws Exception {
    Configuration conf = new Configuration();
    String[] p = new GenericOptionsParser(conf,args).getRemainingArgs();
    if (p.length != 2) throw new IllegalArgumentException("input output");
    Job job = Job.getInstance(conf,"word count");
    job.setJarByClass(WordCount.class);
    job.setMapperClass(MyMapper.class);
    job.setCombinerClass(MyReducer.class);
    job.setReducerClass(MyReducer.class);
    job.setNumReduceTasks(1);
    job.setOutputKeyClass(Text.class);
    job.setOutputValueClass(IntWritable.class);
    FileInputFormat.addInputPath(job,new Path(p[0]));
    FileOutputFormat.setOutputPath(job,new Path(p[1]));
    System.exit(job.waitForCompletion(true) ? 0 : 1);
  }
}
```

### 7.5.5 编译打包代码以及运行程序

实验采用 Hadoop 3.1.3 和 JDK 8 . 假设默认文件系统为已启动的 HDFS , 命令已加入 PATH , 输入和输出目录均为全新路径 . Hadoop 的类路径包含 common、MapReduce 客户端和命令行解析等依赖 . 打包要包含两个内部类 .

```bash
javac -cp "$(hadoop classpath)" WordCount.java
jar cf WordCount.jar WordCount*.class
printf 'China is my motherland\nI love China\n' > wordfile1.txt
printf 'I am from China\n' > wordfile2.txt
hdfs dfs -mkdir wc-in
hdfs dfs -put wordfile1.txt wordfile2.txt wc-in/
hadoop jar WordCount.jar WordCount wc-in wc-out
hdfs dfs -cat 'wc-out/part-r-*'
```

在 Eclipse 中可改用 Java Project 创建工程 , 在 Libraries 的 Add External JARs 加入对应版本的 common、mapreduce 及其 lib 依赖 , 建立同名类并在运行配置里填两个目录参数 . 通过 Export 的 Runnable JAR file 选择该启动配置和导出路径 , 若清单已声明主类 , 可直接在 JAR 后传目录参数 .

进度达到 100% 只能说明任务进度 . 还要看作业是否成功、读取所有结果分片 , 核对 8 个不同词和 11 次出现 . 换一批文本就要重新计算预期值 , 只有按键汇总的规则可以原样沿用 .
