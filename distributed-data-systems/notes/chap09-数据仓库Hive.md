# 第9章 数据仓库分析工具Hive

如果订单已经保存在分布式文件里 , 一句 SQL 怎样找到每个用户的订单 ? 先要有表定义说明怎样读文件 , 再要有执行计划说明哪些行必须送到一起 . Hive 负责这两层联系 . 理解后就能判断查询为什么花时间 , 以及哪些请求更适合交互式引擎 .

## 9.1 概述

### 9.1.1 数据仓库概念

数据仓库为决策保留经过整合的历史数据 . 面向主题意味着围绕销售等分析对象组织记录 , 集成要求统一不同来源的商品编码和币种 , 相对稳定意味着已装载的历史少被原地改写 , 反映历史变化则要求能比较不同时间的状态 . 若只保留当前价格 , 就无法还原去年的成交额 .

联机事务处理（OLTP）系统首先负责录单和修改订单 . 仓库从这些系统、外部文件和文档抽取数据 , 清洗转换后装载 , 这三个步骤合称 ETL . 仓库和面向特定部门的数据集市保存结果 , 查询、联机分析和报表服务再把数据送给使用者 .

### 9.1.2 传统数据仓库面临的挑战

日志数量增长会同时耗尽存储容量和扫描带宽 . 日志、文本和关系表格式不同 , 单纯增加磁盘也不能让它们自动具有一致的字段含义 .

### 9.1.3 Hive简介

Hive 是在 Hadoop 上构建仓库的工具 . 用户用 HiveQL 声明表和查询 . 在本章的经典配置中 , HDFS 保存实际文件 , MapReduce 执行大规模扫描和汇总 . 批量导入和定期生成报表能摊薄启动成本 , 逐笔确认订单则经不起这样的等待 .

### 9.1.4 Hive与Hadoop生态系统中其他组件的关系

Pig 可以用数据流脚本处理半结构化输入 , Hive 适合让分析人员按表查询 , HBase 则适合按行键快速访问记录 . 可以先用 Pig 清洗日志 , 再用 Hive 汇总 , 把面向在线查询的结果写进 HBase .

### 9.1.5 Hive与传统数据库的对比分析

典型事务库用索引定位少量记录并频繁更新 . 这里的普通 Hive 文件表偏向批量加载和大范围扫描 , 横向增加机器可以分摊扫描 . 按日期分区后 , 查询若限定日期就可以跳过无关目录 . 分区是粗粒度筛选 , 不能替代定位单行的索引 . 索引功能随版本而变 . 补充说明 , 从 Hive 0.14 起 , 具备事务支持且满足配置要求的表可以使用 UPDATE . 这里用的是普通文本表 , 不依赖行级更新 .

### 9.1.6 Hive在企业中的部署案例

Facebook 的部署案例中 , Web 和内部服务日志经 Scribe 汇入网络文件服务器 , 再复制到 HDFS . 内部 MySQL 每天补充用户等维度信息 . Hive 关联日志与维表生成历史报告 , 部分结果回到 MySQL , 需要在线快速访问的数据交给 Oracle RAC . 把昨天的汇总结果放入在线库能加快读取 , 却不会使它自动包含今天的新订单 .

## 9.2 Hive系统架构

![用户接口、驱动、元数据服务与底层计算和存储的分工](./pic_chap09-数据仓库Hive/slide017-hive.png)

命令行 CLI、网页 HWI 或经 JDBC、ODBC 和 Thrift 的应用都可发起请求 . 驱动中的编译器需要知道列名、类型、分区和文件位置 , 因而先访问 Metastore . 它可用 Derby 或 MySQL 保存元数据 . 优化器选择处理方式 , 执行器启动作业 . 图中下层 HDFS 保存业务行 . 以逗号分隔的文件若误设为制表符分隔 , 即使文件完全正常 , 查询也可能把整行当成第一列 . 删除一个表的定义与删除底层文件因而是两个可区分的动作 .

## 9.3 Hive工作原理

### 9.3.1 SQL语句转换成MapReduce的基本原理

设用户表的列为 uid、name , 订单表的列为 uid、orderid , 共同列 uid 表示用户编号 . 用户表含 `(1,Lily)`、`(2,Tom)` , 订单表含 `(1,101)`、`(1,102)`、`(2,103)` . 求每笔订单对应的人名 . 为避免与关键字冲突 , 以下表名用复数 .

```sql
SELECT u.name, o.orderid
FROM users u JOIN orders o ON u.uid = o.uid;
```

Map 从两张表分别发出 `(uid,(1,name))` 和 `(uid,(2,orderid))` , 内层数字区分来源 . Shuffle 按 uid 分区和分组 . 组内可以按来源标签整理 , 配对时只看不同来源 , 不依赖哪台机器先发来数据 . 用户 1 的组中有一个姓名和两个订单 , Reduce 在组内跨来源配对 , 生成 Lily 与 101、Lily 与 102 . 用户 2 生成 Tom 与 103 . 不能在整台机器上任意配对 , 因为同一机器可能同时处理多个 uid .

换成 `SELECT rank, level, COUNT(*) FROM score GROUP BY rank, level` , 问题变为计数 . 第一片含两行 (A , 1) , 第二片含一行 (A , 1) 和一行 (B , 2) . Map 可局部输出复合键 (A , 1) 的计数 2 和 1 , 以及 (B , 2) 的计数 1 . Reduce 按完整的二元键求和 , 得到 (A , 1 , 3)、(B , 2 , 1) . 两组共四行 , 与原输入一致 . 遗漏 level 会把同一 rank 下的不同级别混在一起 .

### 9.3.2 Hive中SQL查询转换成MapReduce作业的过程

驱动接收字符串 , ANTLR 做词法和语法分析 , 产生抽象语法树 . 编译器将语法树整理成 QueryBlock , 明确输入、处理和输出 , 再构造操作树 . 上面的计数包含表扫描、选列、分组和输出 . ReduceSink 指明需要按什么键重分发 .

逻辑优化可以提前过滤、只保留必要列 , 减少网络数据量 . 随后按操作依赖生成计算任务 , 物理优化再调整执行方式 , 执行器按计划提交 . 简单读取可能直接获取结果 , 能否省去作业要看完整计划 , 不能只看 SQL 是否出现星号 .

## 9.4 Hive HA基本原理

即使计算节点健康 , 查询入口进程失去响应也会阻止新请求 . 为避免单个入口故障 , 可让多个 Hive 服务实例组成资源池 , HAProxy 提供统一入口 . 新连接到达时 , 代理在可用实例间轮询并检查服务 . 若实例甲端口无响应 , 就将其移出可用集合并试乙 . 恢复机制定期检查或重启异常实例 , 验证成功再加入 .

这种高可用保护的是连接入口 . 正在甲上执行的查询未必会随新连接迁移 . 写操作失败后应先核对目标表是否已有结果 , 再决定是否重试 , 避免重复追加 . 共享元数据库和代理本身也需要可靠部署 .

## 9.5 Loader简介

稳定的查询入口只能保证能提交请求 . 要让报表反映昨天的业务 , 还需按时把新资料搬进仓库 . Loader 是 FusionInsight HD 与关系库、SFTP 或 FTP 文件服务器以及自定义数据源之间的交换工具 . 它可以把外部数据送入 HDFS、HBase 或 Hive , 也可用于导出 . 图中上方客户端负责编排 , 右侧才是实际数据传输路径 .

![客户端通过 REST 提交作业，服务端管理任务，MapReduce 连接外部源与集群](./pic_chap09-数据仓库Hive/slide035-loader.png)

以每天导入用户资料为例 , 用户从 WebUI 或命令行配置 JDBC 连接、字段合并或字符串剪切规则、目标表和时间计划 . REST 接口用 HTTP 和 JSON 传递请求 . 元数据仓库存连接器、转换步骤和参数 , 作业管理器负责创建、启停与查询 , 调度器按期触发 , 转换、执行和提交引擎组织 MapReduce 任务并交给集群 . 并行执行增加吞吐 , 服务端主备和任务重试分别处理服务故障与执行故障 . Kerberos 验证身份 , 作业权限约束谁可以操作 .

## 9.5 Impala

### 9.5.1 Impala简介

当数据已经入仓 , 分析人员可能反复改变筛选条件 . 每次都启动批作业会让等待时间累积 . Impala 通过分布式 SQL 引擎直接读取 HDFS 或 HBase , 目标是缩短分析人员每次修改查询后的等待 . 它可与 Hive 共用表的元数据和底层文件 , 无需为临时分析再复制完整仓库 .

### 9.5.2 Impala系统架构

![每个 impalad 都有规划、协调和执行模块，可读取本地数据并与其他节点交换结果](./pic_chap09-数据仓库Hive/slide040-impala.png)

CLI、Hue 或驱动连接一个常驻 impalad , 它可担任本次查询的协调者 , 也能为别的查询执行局部计算 . State Store 跟踪成员位置和健康状态 , 依靠注册与心跳更新 . 失联期间成员信息可能滞后 , 恢复后需重新注册并刷新 . Hive 元数据回答 "表如何解释" , HDFS 名称节点回答 "块在哪里" , 成员信息回答 "谁能执行" .

### 9.5.3 Impala查询执行过程

Query Planner 解析 SQL , 把扫描、过滤、聚合等计划节点组成可分发的计划片段 . Coordinator 结合表信息、块位置和可用执行者安排任务 . 各执行引擎并行读取 , 流式交换中间结果 , 协调者汇总后返回 . 例如上面的分组计数可以在各节点先计数 , 再按复合键汇集 , 最终结果不依赖片段完成的顺序 .

### 9.5.4 Impala与Hive的比较

Hive 的经典 MapReduce 执行路径要组织批作业和中间文件 , 适合长时间 ETL . Impala 用常驻进程协同执行一张计划 , 适合交互查询 . 二者虽可共用元数据、文本或 Parquet 等文件 , 仍需核对格式与语法兼容性 . 内存不足会影响连接和排序 , 外存溢写能力取决于引擎版本与算子 , 不能由产品名称推断固定速度比 .

## 9.6 Hive编程实践

### 9.6.1 Hive的安装与配置

回到 Hive , 下面用一组普通表练习元数据操作 , 再用一次完整查询验证行如何变成组 . 示例沿用 Hive 1.2.1 的命令行环境 . 准备兼容 JDK 和已启动的 Hadoop , 解压二进制包 , 将安装目录设为 HIVE_HOME 并把其 bin 加入 PATH . 可参照 conf 下的 hive-default.xml.template 创建 hive-site.xml , 按单机、伪分布式或集群环境配置元数据库和仓库位置 . 开始前检查能列库且运行用户有写入仓库的权限 .

### 9.6.2 Hive的数据类型

TINYINT、SMALLINT、INT、BIGINT 分别占 1、2、4、8 字节 . FLOAT 与 DOUBLE 为单、双精度浮点数 . BOOLEAN 存真假 , STRING 存文本 , TIMESTAMP 表示时间 , BINARY 存原始字节 . 集合里 , ARRAY 是同类型有序序列 , MAP 通过键取值 , STRUCT 给不同类型的字段命名 . 例如同一学生的分数序列可用数组 , 科目到成绩用映射 , 姓名与年龄可组合为结构 .

### 9.6.3 Hive基本操作

下面将几种建表方式改用不同名称 , 便于在空实验库中比较 . 外部表的 LOCATION 指向已存在的存储路径 , 假定默认文件系统为 HDFS , 文件各行用逗号分隔 . 例如一行 `1,Lily,10` 应解析出整数 1、字符串 Lily 和年龄 10 . LIKE 复制结构 , 不复制数据 . 视图保存查询定义 .

```sql
CREATE DATABASE IF NOT EXISTS hive_lab;
USE hive_lab;
CREATE TABLE usr(id BIGINT, name STRING, age INT);
CREATE EXTERNAL TABLE usr_ext(id BIGINT, name STRING, age INT)
  ROW FORMAT DELIMITED FIELDS TERMINATED BY ','
  LOCATION '/usr/local/data';
CREATE TABLE usr_part(id BIGINT, name STRING, age INT)
  PARTITIONED BY (sex BOOLEAN);
CREATE TABLE usr1 LIKE usr;
CREATE VIEW little_usr AS SELECT id, age FROM usr;
ALTER TABLE usr_part ADD IF NOT EXISTS PARTITION (sex=true);
ALTER TABLE usr SET TBLPROPERTIES ('notes'='demo');
SHOW DATABASES;
SHOW TABLES;
DESCRIBE usr;
DESCRIBE EXTENDED little_usr;
DESCRIBE DATABASE EXTENDED hive_lab;
```

ALTER 可改名、增列、调整列定义、增删分区或修改属性 . 表和视图属性写作 TBLPROPERTIES , 库属性用 DBPROPERTIES . 分区条件必须对应实际分区列 . 改变元数据不等于重写历史文件 , 调换字段次序前要检查原始文件的解析方式 .

LOAD DATA 装入文件 , LOCAL 指向执行环境的本地文件系统 , 省略时按配置的文件系统解析 . INSERT 则可先计算再写入 . 例如 `INSERT INTO TABLE usr1 SELECT * FROM usr_ext WHERE age=10;` 把刚才的 Lily 这一行追加到 usr1 . 改用 `INSERT OVERWRITE TABLE` 会替换目标内容 , 重复追加可能产生重复行 .

DROP VIEW 删除视图定义 , DROP TABLE 在本实验配置下对托管表同时清理数据 , 对外部表通常只移除元数据 . DROP DATABASE 默认要求空库 , CASCADE 会连同库内对象一起移除 . IF EXISTS 只能处理对象不存在的情况 , 无法防止误删 .

### 9.6.4 Hive应用实例 : WordCount

在本机新目录中准备两个文件 , 再从同一台机器的 Hive CLI 使用绝对本地路径 . 假设实验目录可写 , 目标表尚不存在 .

```bash
mkdir /usr/local/hadoop/input
printf 'hello world\n' > /usr/local/hadoop/input/file1.txt
printf 'hello hadoop\n' > /usr/local/hadoop/input/file2.txt
hive
```

```sql
USE hive_lab;
CREATE TABLE docs(line STRING);
LOAD DATA LOCAL INPATH '/usr/local/hadoop/input' INTO TABLE docs;
CREATE TABLE word_count AS
SELECT word, COUNT(1) AS hits
FROM (SELECT explode(split(line,' ')) AS word FROM docs) w
GROUP BY word;
SELECT * FROM word_count ORDER BY word;
```

split 把每行按单个空格拆成数组 , explode 将每个元素展开为一行 . 不考虑读取顺序 , 四行可列为 hello、world、hello、hadoop . 按词分组后每行贡献 1 , 按词排列得到 hadoop 1、hello 2、world 1 . 若出现连续空格须调整切分规则并过滤空词 .

### 9.6.5 Hive与MapReduce在执行WordCount时的对比

手写 MapReduce 需要定义切词、键值类型、归约和提交程序 , 再编译打包 . HiveQL 用展开和分组表达同一个计算 , 编译与调度交给引擎 . 省下的是开发工作 , 跨节点聚合同词的开销仍然存在 . 回看订单查询 , 表定义给出了编号列 , 连接条件要求同号记录相遇 , 执行计划负责把它们交到同一组 . 判断一次分析是否需要大量交换 , 可以先找出这一步所用的键 .
