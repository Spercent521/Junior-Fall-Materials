# 第4章 分布式数据库HBase

搜索系统既要每天处理所有网页 , 又要在用户点开结果时只取一页 . 前者需要高吞吐扫描 , 后者需要按键定位 . 沿着一次网页更新 , 可以追踪 HBase 怎样表示多个版本、把请求送到正确机器 , 以及机器失效后如何恢复已确认的写入 .

## 4.1 概述

### 4.1.1 从BigTable说起

爬虫把每个网页存成一行 . 行键是唯一标识一行的字节串 , 可以用网页地址来构造 . MapReduce 定期扫描这些行 , 建立从词到页面的倒排索引 . 搜索时先用索引找候选页 , 再按行键取网页 . 索引回答 "哪些网页含这个词" , 底表回答 "这页的内容是什么" . Google 的 BigTable 用 GFS 存文件 , 用 Chubby 协调服务 , 计算交给 MapReduce .

### 4.1.2 HBase简介

HBase 是采用相似思路的开源列族数据库 . 它在 HDFS 文件之上维护有序索引和写入缓冲 , 用 ZooKeeper 协调服务 , 仍可配合 Hadoop MapReduce 批量处理 . 统一存储中的网页既可以整表分析 , 也可以局部读取 . 跨语言交换记录时还需约定编码 , 例如 Avro 用模式描述字段并可用二进制编码数据 .

### 4.1.3 HBase与传统关系数据库的对比分析

关系模型为列声明类型和约束 , 擅长多表连接和多种条件查询 . HBase 的原生接口围绕行键、范围和字节值设计 , 应用负责解释字节 . 列族是一组共同存放、共享版本保留和过期策略的列 . 写新版本时可以保留旧值 , 保留多久取决于列族设置 . 分片随行键范围变化而分布到更多机器 , 换来横向扩展 , 也使跨分片查询和维护额外索引需要更多工作 . 选型应根据访问模式 , 不能把某一种行式数据库的限制推广到所有关系系统 .

## 4.2 HBase访问接口

管理表或临时核对一行可用 HBase Shell , Java 应用和批作业可直接调原生 API . 其他语言可以通过 Thrift 网关按接口调用 , 或经 REST 网关发 HTTP 请求 . 需要描述批量处理流程时可用 Pig , 习惯 SQL 的分析人员可通过 Hive 映射表 . 接口改变了表达方式 , 能否快速定位仍取决于键 .

## 4.3 HBase数据模型

### 4.3.1 数据模型概述

把表看成一个有序映射 . 行键按字节字典序排列 , 行中只保存实际写过的列 . 即使全表出现过一百万个引用站点 , 每行也只存它自己的链接 . 这就是稀疏性 .

### 4.3.2 数据模型相关概念

表先声明列族 , 族内可以按需要写入不同的列限定符 . `Info:email` 的冒号左边是列族 , 右边是限定符 . 行键和这两项共同指定逻辑单元格 , 再用时间戳区分不同版本 . 值是字节数组 , 文本 "69" 和二进制整数 69 的编码不同 , 读取时必须沿用写入约定 .

### 4.3.3 数据坐标

行 `201505003` 的 `Info:email` 在时间戳 1174184619081 写入 `xie@qq.com` , 在 1174184620720 写入 `you@163.com` . 比较第四个坐标 , 后者较大 , 取最新可见值时得到后者 . 指定旧时间戳且旧版本仍被保留时 , 才能读到前者 . 若四个坐标完全相同 , 不能靠它们区分两次写入 .

### 4.3.4 概念视图

网页行 `com.cnn.www` 在 t1、t2、t3 各写入一个 `contents:html` 版本 . t4 写入 `anchor:my.look.ca` 的值 CNN.com , t5 写入 `anchor:cnnsi.com` 的值 CNN . 时间从 t1 到 t5 递增 . 后两次写入属于不同限定符 , 因此查最新网页正文仍得到 t3 的内容 .

### 4.3.5 物理视图

把这五次写入按列族拆开 , contents 对应三条正文版本 , anchor 对应两条引用记录 . 读取引用来源无须把正文文件全部读进来 . 拆开的是存储位置 , 逻辑上五条记录仍共享同一行键 .

### 4.3.6 面向列的存储

![左侧横向读取整行，右侧纵向只读需要的列，深色区域是目标字段](./pic_chap04-分布式数据库HBase/slide019-layout.png)

若只统计日志中用户的年龄 , 按列布局可跳过 IP 和操作文本 . 若要还原一条完整日志 , 行式布局让字段相邻 . 图示比较两种极端布局 , HBase 实际将同一列族的数据放在一起 , 不能推断每个限定符都有独立文件 .

## 4.4 HBase的实现原理

### 4.4.1 HBase功能组件

客户端库负责定位和发送请求 . Master 管理表、分配分区并均衡负载 . RegionServer 服务具体分区 , 直接接收客户端的数据请求 . 这样每次查网页都不必经过 Master 中转 .

### 4.4.2 表和Region

Region 是一段连续行键范围 . 补充示例中 , 按字母 m 切开 , 左区接收小于 m 的键 , 右区接收大于等于 m 的键 , 边界 m 只归右区 . 每区由一台主服务机器负责 , 一台机器可负责多个表的多个区 . 达到分裂策略条件后 , 父区可以分成两个子区并重新分配 . 键范围分开不保证请求流量均分 .

![沿连线追踪两张表的分区，可见表与服务器之间是多对多关系](./pic_chap04-分布式数据库HBase/slide027-regions.png)

### 4.4.3 Region的定位

用表名、起始键和 RegionID 标识一个区 . 旧模型先向 ZooKeeper 找到 `-ROOT-` , 查根表找到相应 `.META.` 分区 , 再查元数据表找到用户区所在服务器 . 客户端缓存范围和地址 , 迁移或分裂导致请求失败时 , 丢弃过期记录并重新定位 . 0.96 起的课程模型取消根表 , 直接由 ZooKeeper 指示元数据表入口 .

旧模型的寻址容量可以逐层复算 . 假定每个区可用 128 MiB , 每条映射占 1 KiB . 每层能容纳 $128×1024=131072=2^{17}$ 条 . 一个根区能指向这么多个元数据区 , 每个元数据区又能指向同样多的用户区 , 两层相乘得 $2^{17}×2^{17}=2^{34}$ 个用户区 . 这是忽略开销的理论容量 , 既不是行数 , 也不是性能保证 .

## 4.5 HBase运行机制

### 4.5.1 HBase系统架构

ZooKeeper 参与主节点选举和服务存活监测 . Master 发现服务失效后要重新安排所辖 Region . 协调服务需要足够节点通信才能作出决定 , 选举和恢复期间可能暂停服务 . 数据文件存放在 HDFS , 服务分区的机器更换后仍可打开这些文件 .

### 4.5.2 Region服务器工作原理

![从外向内依次是服务器、Region、按列族划分的 Store，底部是持久文件](./pic_chap04-分布式数据库HBase/slide037-store.png)

每个 Store 有一个保存最近修改的内存结构 MemStore 和若干有序 StoreFile , 后者在 HDFS 上以 HFile 保存 . 按同步日志模式 , 写入先追加预写日志 , 再更新内存 , 满足日志持久化要求后才回成功 . 读时要综合内存和相关文件中的版本、时间范围与删除标记 , 选择可见值 . 只看磁盘会漏掉刚确认的修改 .

#### 缓存的刷新与文件合并

内存达到阈值时 , 将一批有序数据刷成新文件 , 记录已经持久化的进度 . 反复刷新避免随机覆盖已有文件 , 却让一次读取可能涉及很多文件 . 后台合并把多个有序文件归并 , 减少读取时的查找次数 , 代价是额外读写带宽 .

### 4.5.3 Store工作原理

合并和分裂作用于不同对象 . 合并减少一个 Store 内的文件数 , 分裂则把增长过大的 Region 按行键范围划开 . 一次合并完成后 , 若区域规模仍超过分裂条件 , 就可能看到文件数减少而区域数增加 .

### 4.5.4 HLog工作原理

设服务器先把 A 区的修改刷入文件 , 再确认 B 区的一次更新 , 随后断电 . B 的内存内容已丢失 , 但同步写入的 HLog 还在 . 系统按区拆分共享日志 , Master 重新分配区域 , 新服务器参照各自刷写进度重放尚未落入文件的修改 , B 的更新才能重新可见 . 多个区共用日志降低日常追加开销 , 恢复时却需要拆分 . 若跳过日志或底层持久副本也全部丢失 , 上述恢复依据就不存在了 .

## 4.6 HBase应用方案

### 4.6.1 HBase实际应用中的性能优化方法

同一用户最近记录优先时 , 可以在用户前缀后接 `Long.MAX_VALUE - timestamp` . 时间越大差值越小 , 用保持数值顺序的定宽编码 , 正向扫描就先遇到新记录 . 若所有用户都以时间开头 , 写入容易集中到一个区 . 行键还要考虑写入分散度 .

列族可提高缓存优先级 , 但内存有限 , 不能保证命中 . 只要当前值可把最大版本数设为 1 . 保留两天的 TTL 按秒算为 $2×24×60×60=172800$ . 过期不可见与磁盘空间回收可能发生在不同时刻 .

### 4.6.2 HBase性能监视

先用 Master 状态页检查区分配 , 再用 Ganglia 看机器负载、OpenTSDB 对照历史指标 , Ambari 统一管理服务 . 例如仅一台机器积压且负责最热键范围 , 应先检查行键分布 , 不能凭全群平均 CPU 较低排除热点 .

### 4.6.3 在HBase之上构建SQL引擎

Hive 通过存储处理器把列映射到 HBase , 部署时要匹配两侧版本 . Phoenix 提供 SQL 中间层 . 把查询写短不会自动减少扫描量 , 仍需判断筛选条件能否缩小键范围 .

### 4.6.4 构建HBase二级索引

按学号组织的表若要按邮箱查人 , 可以额外维护邮箱到学号的映射 , 再回原表查行 . 协处理器的 Endpoint 类似服务端过程 , Observer 能在写入前后执行索引维护 . HIndex 提供索引方案 , Redis 可缓存映射 , Solr 可保存全文索引 . 若主表成功而索引更新失败 , 旧邮箱可能仍被搜到 , 需回表核实并修复 . 加快查询的代价是额外写入和一致性维护 .

## 4.7 HBase编程实践

### 4.7.1 HBase的安装与配置

安装示例使用 1.1.2 , Java 示例使用 2.2.2 , 依赖应与实际实验集群匹配 . 单机可用本地文件 , 伪分布式和分布式示例用 HDFS . 设置 JAVA_HOME、命令路径和 hbase-site.xml 中的 `hbase.rootdir` , 如 `hdfs://localhost:9000/hbase` . `HBASE_MANAGES_ZK=true` 表示由 HBase 管理 ZooKeeper . 使用独立协调服务时先确认它可达 . 先启动 Hadoop 再启动 HBase , 关闭时反过来 .

### 4.7.2 HBase常用Shell命令

进入 `hbase shell` , 在未建同名表的实验环境中执行 .

```ruby
create 'tempTable', 'f1', 'f2', 'f3'
list
put 'tempTable', 'r1', 'f1:c1', 'hello,dblab'
scan 'tempTable'
get 'tempTable', 'r1', 'f1:c1'
get 'tempTable', 'r1', 'f1:c3'
```

第一个 get 读到 hello , dblab , 第二个找不到值 . 声明 f1 并不会预先生成 c3 . disable 暂停表服务 , enable 恢复服务 , drop 删除已停用的表 , 查询实验无需执行删除 .

### 4.7.3 HBase常用Java API及应用实例

假定姓名唯一 , 建 student 表和 score 族 , 依次写入英语、数学、计算机成绩 , 再取张三的英语分数 . 下面把分散的调用合并为一个程序 , 使用匹配的 2.2.2 客户端及依赖 , 类路径包括集群 hbase-site.xml . 示例假定表尚不存在或已有 score 族 .

```java
import org.apache.hadoop.hbase.*;
import org.apache.hadoop.hbase.client.*;
import org.apache.hadoop.hbase.util.Bytes;

public class Scores {
  public static void main(String[] args) throws Exception {
    TableName name = TableName.valueOf("student");
    byte[] family = Bytes.toBytes("score");
    String[] subjects = {"English", "Math", "Computer"};
    String[][] rows = {{"zhangsan","69","86","77"},
                       {"lisi","55","100","88"}};
    try (Connection c = ConnectionFactory.createConnection(HBaseConfiguration.create());
         Admin admin = c.getAdmin()) {
      if (!admin.tableExists(name)) {
        admin.createTable(TableDescriptorBuilder.newBuilder(name)
          .setColumnFamily(ColumnFamilyDescriptorBuilder.newBuilder(family).build())
          .build());
      }
      try (Table table = c.getTable(name)) {
        for (String[] row : rows) {
          Put p = new Put(Bytes.toBytes(row[0]));
          for (int i = 0; i < subjects.length; i++)
            p.addColumn(family, Bytes.toBytes(subjects[i]), Bytes.toBytes(row[i+1]));
          table.put(p);
        }
        byte[] q = Bytes.toBytes("English");
        Get g = new Get(Bytes.toBytes("zhangsan")).addColumn(family, q);
        byte[] value = table.get(g).getValue(family, q);
        System.out.println(value == null ? "缺失" : Bytes.toString(value));
      }
    }
  }
}
```

每行第 0 项是键 , 科目编号从 0 开始 , 所以第 i 科对应数组第 i+1 项 . 张三的第一科写入文本 69 , 按姓名和列取回后按相同编码解码得到 69 . 若改问 "哪些人英语超过 60" , 姓名键不能直接定位范围 , 还需扫描或另建索引 . 这正是先确定访问方式再设计键的理由 .
