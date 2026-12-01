# 计算方法 notes

从前置数学复习 [./00-foundations.md](./00-foundations.md)可以查下标、误差界和 Taylor 展开 . 每章标题链接打开笔记 , 末列打开本次所用课件 ; 页数从封面算起 .

| 章节 | 学习时要回答的问题 | 课件版本及页数 |
| --- | --- | --- |
| 第一章 预备知识 [./chap01-preliminaries.md](./chap01-preliminaries.md) | 已知误差限 , 能保证几位有效数字 ? | 20261129，83 页 [../ppt/PDF/chap01-绪论.pdf](../ppt/PDF/chap01-绪论.pdf) |
| 第二章 非线性方程的解法 [./chap02-nonlinear-equations.md](./chap02-nonlinear-equations.md) | 下一次近似点怎样选 , 凭什么停止 ? | 20260922，90 页 [../ppt/PDF/chap02-非线性方程的解法.pdf](../ppt/PDF/chap02-非线性方程的解法.pdf) |
| 第三章 线性方程组的数值解法 [./chap03-linear-systems.md](./chap03-linear-systems.md) | 怎样利用消元、三角结构或迭代求解 ? | 20261011，93 页 [../ppt/PDF/chap03-方程组的数值解法.pdf](../ppt/PDF/chap03-方程组的数值解法.pdf) |
| 第四章 插值法 [./chap04-interpolation.md](./chap04-interpolation.md) | 要求经过节点时 , 怎样估计节点之间的值 ? | 20261110，97 页 [../ppt/PDF/chap04-插值.pdf](../ppt/PDF/chap04-插值.pdf) |
| 第五章 曲线拟合 [./chap05-curve-fitting.md](./chap05-curve-fitting.md) | 不要求经过每个点时 , 怎样求最佳系数 ? | 20261114，52 页 [../ppt/PDF/chap05-拟合.pdf](../ppt/PDF/chap05-拟合.pdf) |
| 第六章 数值微分 [./chap06-numerical-differentiation.md](./chap06-numerical-differentiation.md) | 怎样从离散读数估计一个点的斜率 ? | 20261129，23 页 [../ppt/PDF/chap06-数值微分.pdf](../ppt/PDF/chap06-数值微分.pdf) |
| 第七章 数值积分 [./chap07-numerical-integration.md](./chap07-numerical-integration.md) | 怎样从几个样本估计整段面积 ? | 20261117，76 页 [../ppt/PDF/chap07-数值积分.pdf](../ppt/PDF/chap07-数值积分.pdf) |
| 第八章 数值优化 [./chap08-numerical-optimization.md](./chap08-numerical-optimization.md) | 不知道导数时 , 怎样缩小极小点所在区间 ? | 20261129，55 页 [../ppt/PDF/chap08-数值优化.pdf](../ppt/PDF/chap08-数值优化.pdf) |
| 第九章 微分方程求解 [./chap09-differential-equations.md](./chap09-differential-equations.md) | 已知当前位置和斜率规律 , 怎样预测下一步 ? | 20261127，71 页 [../ppt/PDF/chap09-微分方程求解.pdf](../ppt/PDF/chap09-微分方程求解.pdf) |

## 考试范围

按2026 年秋考试说明 [../26秋《计算方法》复习范围+考试题型.pdf](../26秋《计算方法》复习范围+考试题型.pdf) , 选择题 30 分 , 计算题 70 分 , 不考证明和标明选讲的内容 . 上表是课程目录 , 不是整章都考 . 按计算任务复习时可用下列顺序 :

1. 第一章练有效数字、误差分析和稳定计算 ; 第二章练二分、试值、不动点、牛顿、割线并比较收敛阶 .
2. 第三章练范数、选主元消元、三角分解、追赶、Jacobi 和 Gauss-Seidel ; 第四、五章区分 Lagrange、Newton、分段线性插值和最小二乘多项式拟合 .
3. 第六章不考 . 第七章练代数精度、梯形与 Simpson、复化梯形、常见余项、插值型与 Gauss 型的精度 , 尤其是两点 Gauss .
4. 第八章手算黄金分割和斐波那契搜索的区间更新 ; 第九章手算 Euler 与休恩 , 区分常见公式的局部和全局精度 .
