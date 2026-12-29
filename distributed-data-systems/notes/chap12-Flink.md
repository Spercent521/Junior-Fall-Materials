# 第12章 Flink

假设屏幕显示 "这一分钟内的下单数" . 一条订单晚到 , 或者机器恰好在计数加一后宕机 , 屏幕还能给出可信结果吗 ? 要回答这个问题 , 得先确定按哪一种时间分组、状态在哪里保存、恢复时从哪一条记录继续 . Flink 把这些问题交给统一的分布式运行时处理 .

## 12.1 Flink简介

Apache Flink 是支持有状态流处理和批处理的开源框架 , 源自 Stratosphere 项目 , 2014 年进入 Apache 并成为顶级项目 . 它把计算写成一组有数据依赖的操作 , 每个操作可以拆给多个并行任务 . 有限的历史文件读完后可以结束 , 持续到来的事件则让作业长期运行 .

在 FusionInsight 的体系中 , Flink 与 Spark、Storm 等位于计算层 , 使用下层的资源管理和存储服务 . 独立集群、YARN、Mesos、Kubernetes 等是不同的部署环境 . 资源由谁提供、故障时谁接管协调工作、状态如何恢复是三个问题 , 选择部署环境本身不能保证全部解决 . 下文使用本章 Flink 1.9.1 实验时期的接口和术语 .

## 12.2 为什么选择Flink

### 12.2.1 传统数据处理架构

订单、客户管理、企业资源计划等应用共同访问中心数据库 . 事务让相关更新可以作为整体提交 . 若实时统计也反复扫描交易明细 , 分析读与业务写会竞争磁盘、处理器和连接 . 多套应用共享表结构还会使字段变更需要协调 .

### 12.2.2 大数据Lambda架构

![同一批新数据分入上下两条路径，实时层维护最近变化，批处理层重算历史](./pic_chap12-Flink/slide008-lambda.png)

Lambda 架构让 MapReduce 或 Spark 在批处理层扫描历史 , 让 Storm 或 Spark Streaming 在实时层先反映新事件 . 查询时 , 要用同一界线切开历史和增量 . 若批结果已包括编号 1 至 100 的订单 , 实时层保存了 95 至 110 , 合并时只加 101 至 110 的 10 笔 . 两份结果直接相加会重复 6 笔 . 还要让两套代码对取消订单使用同样的过滤条件 .

### 12.2.3 流处理架构

消息传输层接收文件、数据库等来源的变化 , 把事件交给订阅者 . 流处理层持续消费 , 更新本地状态 , 再把结果写到下一条消息流或本地数据库 . 库存服务与报表可以独立消费订单流 , 不必同时查询交易主表 .

有界流有确定终点 , 例如编号 1 至 100 的记录 . 无界流没有预先确定的末尾 . 把有限输入视为有界流 , 两者便可以复用清洗和聚合逻辑 . 若要从历史重算 , 源仍须保留能重读的记录 . 事件通道解决应用间的数据分发 , 原始交易仍可能需要事务数据库 .

### 12.2.4 Flink是理想的流计算框架

逐条处理可以减少等待封批的时间 , 微批可以摊薄任务调度成本 . Flink 让处理任务常驻并以流水线传递记录 , 同时由运行时协调状态快照 . 这样 , 下游可以在上游尚未读完时就开展计算 . 能否兼顾吞吐和延迟还取决于键分布、可用资源和下游写入速度 .

### 12.2.5 Flink的优势

窗口限定本次聚合覆盖哪些事件 , 状态保留以后还要用的中间结果 , 容错机制让状态在故障后可恢复 . 独立的内存管理有助于控制缓存和排序开销 . 需要反复修正结果的任务还可以使用迭代 , 当只有少数条目发生变化时 , 增量迭代只把受变化影响的部分送入下一轮 .

## 12.3 Flink应用场景

把单词变成小写是无状态计算 , 输出只依赖当前输入 . 统计一分钟内某词的次数则依赖已经到达的记录 , 是有状态计算 . 区别在于下一条记录到来时是否还需要这次的结果 .

### 12.3.1 事件驱动型应用

事件驱动型应用收到一条事件便更新相应对象的状态 , 必要时触发外部动作 . 例如反欺诈规则要识别同一账户短时间内反复失败 , 可以按账户分组 , 让负责该账户的任务维护最近失败的时间 . 复杂事件处理库 CEP 可以描述这种带次序与时间限制的事件模式 . 状态和计算放在同一任务附近 , 常规更新便不必逐条访问远程数据库 .

**补充算例 , 如何划分一分钟 . ** 事件时间是业务发生时间 , 处理时间是程序实际处理它的时间 . 取左闭右开的窗口 `[10:00:00, 10:01:00)` . 一笔发生在 10 : 00 : 59、到达于 10 : 01 : 03 的订单按事件时间属于前一分钟 , 恰好发生在 10 : 01 : 00 的订单属于后一分钟 . 系统可用水位线表示事件时间的推进 , 决定何时触发窗口计算 . 若前窗已经触发 , 还要看是否允许迟到更新以及状态是否仍保留 , 单靠时间戳不能保证补算 .

**补充算例 , 如何恢复计数 . ** 检查点是系统用来恢复的一致性快照 . 设一个可重放的分区在已完成的检查点中记着 "已处理至第 100 条 , A 有 7 单" . 第 101 条是 A 的新订单 , 计数变 8 , 随后机器宕机 . 恢复后先还原 7 , 再从第 101 条重放得到 8 . 若恢复了 8 却从 101 重放 , 便会得到错误的 9 . 精确一次指每条记录对受管理状态的最终影响只出现一次 , 物理执行可以多次 .

检查点可异步写往远程持久化存储 , 增量方式只写变化部分 . 要让外部结果也只生效一次 , 输出端还得配合事务提交 , 或依靠稳定键和幂等写入使重复操作结果相同 . 已经发出的通知不会随内存状态自动撤回 . 保存点（savepoint）则是用户为升级、扩缩容或 A/B 测试保留的一致状态 , 恢复时要保证算子身份和状态格式兼容 .

### 12.3.2 数据分析应用

监控网络质量时 , 定时跑批需要等下一轮数据导入 , 持续分析能在事件到达时更新仪表盘 . 例如监控平均时延 , 保留总时延和样本数即可 . 补充例中 , 原来两次合计 40 毫秒 , 新样本 50 毫秒 , 新均值为 90 除以 3 , 即 30 毫秒 . 把旧均值 20 与 50 平均会得到 35 , 错误地让单个新样本占一半权重 .

SQL 可表达分组统计 , 自定义函数补充特定业务规则 , Gelly 可用于图分析 . 在相同输入范围、相同时间解释和确定性计算下 , 可以按批结果检查流的最终结果 . 无界流上的运行中结果随数据而变 , 不能拿它与含未来事件的全量报表直接比较 .

### 12.3.3 数据流水线应用

ETL 指抽取、转换和加载 . 连续流水线把周期性搬运改成持续传输 , 例如发现新文件后解析内容 , 把事件写入日志 , 再增量更新搜索索引 . Kafka、Kinesis 可作为事件通道 , Elasticsearch 可承接索引 , JDBC 连接关系库 . 数据源（source）负责读 , 输出端（sink）负责写 , 可按时间分区落盘 . 流水线关注目标系统是否及时、完整地反映变化 . 分析应用更关心变化说明了什么 .

## 12.4 Flink技术栈

从底向上看 , 物理部署层提供本地、集群或云资源 , 分布式运行时执行并行任务、传输数据并恢复状态 , DataStream 和 DataSet 提供面向流和批的程序接口 . 再往上是 Table API、SQL、CEP、图处理库以及 Python 开发接口 . 用 SQL 表达统计需求 , 最终仍需下层任务实际读取和交换数据 .

### Flink核心组件介绍

Client 把用户代码组织成描述算子依赖的作业图 JobGraph . Dispatcher 接受提交 , 为每个作业启动协调者 JobManager . ResourceManager 管资源分配 , TaskManager 提供任务槽位 Slot 并执行计算 . 槽位是可分配的资源单位 , 不能简单把一个槽等同于一个 CPU 核或一个算子 .

## 12.5 Flink体系架构

![左侧客户端提交作业，上部资源管理器分配槽位，右侧执行进程接收计算任务](./pic_chap12-Flink/slide028-submission.png)

沿图中编号读一次提交 . TaskManager 先注册可用资源 , Client 再交给 Dispatcher 一个作业 . JobManager 将作业图展开成包含并行子任务的执行图 ExecutionGraph , 向 ResourceManager 申请资源 . 取得槽位后 , JobManager 将子任务部署到对应 TaskManager . 任务之间直接交换记录 , 调度者无须转发每一条数据 .

例如拆词并行度为 2、计数并行度也为 2 , 逻辑上的两个处理步骤会展开成四个子任务 . 两个拆词任务都可能产生同一个单词 , 交换数据时要按词分区 , 让它们发往同一个计数任务 . 四个子任务能否共享槽位还要看槽位共享配置 .

## 12.6 Flink编程模型

从控制最细的一层看 , 有状态流处理接口允许直接操作状态、时间和定时器 . DataStream 与 DataSet 让开发者用转换、分组、聚合构造数据流 . Table API 给记录加上字段名和类型组成的模式 , 用表的方式表达分组和连接 . SQL 可直接查询已注册的表 , 优化器再把逻辑计划变成底层操作 .

统计词频可以写成对词字段分组、对出现次数求和 . 若要根据某个账户上次失败时间设置独立定时器 , 就需要能读写状态和管理时间的较低层接口 . 接口选择取决于需要控制哪些操作 .

## 12.7 Flink编程实践

### 12.7.1 安装Flink

沿用 Linux 用户 hadoop、Java 8、Scala 2.11 构建的 Flink 1.9.1 . 假设安装包已在下载目录且目标目录尚不存在 . 若系统 Java 与实验环境不同 , 可在 `conf/flink-conf.yaml` 设置 `env.java.home` 指向 JDK .

```bash
cd /home/hadoop/Downloads
sudo tar -xzf flink-1.9.1-bin-scala_2.11.tgz -C /usr/local
sudo mv /usr/local/flink-1.9.1 /usr/local/flink
sudo chown -R hadoop:hadoop /usr/local/flink
export FLINK_HOME=/usr/local/flink
export PATH="$FLINK_HOME/bin:$PATH"
"$FLINK_HOME/bin/start-cluster.sh"
jps
flink run "$FLINK_HOME/examples/batch/WordCount.jar"
```

两个 export 只对当前 Shell 及子进程有效 , 若写入 `~/.bashrc` , 可用 `source ~/.bashrc` 载入 . 检查 TaskManagerRunner 和 StandaloneSessionClusterEntrypoint 进程 , 再看 `http://localhost:8081` 的槽位和作业状态 . 内置样例可先验证集群是否能执行作业 .

### 12.7.2 编程实现WordCount程序

用 Maven 3.3.9 管理依赖 , 假设已解压到 `/usr/local/maven` . 在 `~/flinkapp` 下建立 `src/main/java/cn/edu/xmu` . 下面把 WordCountData、WordCountTokenizer 和主程序合并为一个可读的 WordCount.java , 保留从文件读取、默认输入、分词、聚合和两条输出路径 . 默认输入缩短为原文第一行 , 便于手算 .

```java
package cn.edu.xmu;

import java.util.Locale;
import org.apache.flink.api.common.functions.FlatMapFunction;
import org.apache.flink.api.java.DataSet;
import org.apache.flink.api.java.ExecutionEnvironment;
import org.apache.flink.api.java.tuple.Tuple2;
import org.apache.flink.api.java.utils.ParameterTool;
import org.apache.flink.util.Collector;

public class WordCount {
    public static class Tokenizer
            implements FlatMapFunction<String, Tuple2<String,Integer>> {
        public void flatMap(String line, Collector<Tuple2<String,Integer>> out) {
            for (String w : line.toLowerCase(Locale.ROOT).split("\\W+")) {
                if (!w.isEmpty()) out.collect(Tuple2.of(w, 1));
            }
        }
    }
    public static void main(String[] args) throws Exception {
        ParameterTool p = ParameterTool.fromArgs(args);
        ExecutionEnvironment env = ExecutionEnvironment.getExecutionEnvironment();
        DataSet<String> text = p.has("input")
            ? env.readTextFile(p.get("input"))
            : env.fromElements("To be, or not to be,--that is the question:--");
        DataSet<Tuple2<String,Integer>> counts =
            text.flatMap(new Tokenizer()).groupBy(0).sum(1);
        if (p.has("output")) {
            counts.writeAsCsv(p.get("output"), "\n", " ");
            env.execute();
        } else {
            counts.print();
        }
    }
}
```

`flatMap` 把一行变成零到多条记录 . Java 字符串里的 `"\\W+"` 传给正则引擎的是 `\W+` , 把连续非单词字符当作分隔符 . 这里按简单英文分词 , 遇到撇号也会拆开 . 第一行得到 `to be or not to be that is the question` 共 10 项 . 每项转成二元组 , 字段 0 是词 , 字段 1 是整数 1 . `groupBy(0)` 让同词相遇 , `sum(1)` 累加第二个字段 . to 和 be 各 2 次 , 另外 6 个词各 1 次 , 共 8 组 , 合计仍为 10 . 并行输出无须按首次出现顺序排列 .

将下面的最小批处理依赖写入项目根目录 pom.xml . 集群提供 Flink 运行库 , 所以编译时声明 provided . 本例没有使用流接口或在 Maven 中启动本地客户端 , 省略了原工程的 streaming 和 clients 依赖 .

```xml
<project>
  <modelVersion>4.0.0</modelVersion>
  <groupId>cn.edu.xmu</groupId>
  <artifactId>simple-project</artifactId>
  <version>1.0</version>
  <properties>
    <maven.compiler.source>1.8</maven.compiler.source>
    <maven.compiler.target>1.8</maven.compiler.target>
  </properties>
  <dependencies>
    <dependency>
      <groupId>org.apache.flink</groupId>
      <artifactId>flink-java</artifactId>
      <version>1.9.1</version>
      <scope>provided</scope>
    </dependency>
  </dependencies>
</project>
```

```bash
cd ~/flinkapp
find src -name '*.java'
/usr/local/maven/bin/mvn package
flink run --class cn.edu.xmu.WordCount target/simple-project-1.0.jar
```

Maven 打包成功只表明构建阶段完成 . 提交后还要检查作业状态和上面的计数 . 传入 `--input` 时改读指定路径 , 提供 `--output` 时写文件并显式触发执行 , 否则 `print()` 触发执行并打印 . 有限输入有最终词频 , 若把它改成持续输入 , 就要重新说明窗口、迟到规则和恢复边界 , 才能解释屏幕上某一刻的数 .
