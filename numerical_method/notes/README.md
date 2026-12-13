# 计算方法 notes

这套笔记按课件章节整理 , 目标是让每一章在脱离课件时也能独立阅读 . 正文会先解释问题 , 再给出公式、推导和小例子 ; 遇到容易混淆的符号或算法步骤 , 会把中间过程写出来 .

## 阅读顺序

1. [开始前：数学工具复习](./00-foundations.md)
2. [第一章：预备知识与误差分析](./chap01-preliminaries.md)
3. [第二章：非线性方程的数值解法](./chap02-nonlinear-equations.md)
4. [第三章：线性方程组的数值解法](./chap03-linear-systems.md)
5. [第四章：插值法](./chap04-interpolation.md)
6. [第五章：曲线拟合](./chap05-curve-fitting.md)
7. [第六章：数值微分](./chap06-numerical-differentiation.md)
8. [第七章：数值积分](./chap07-numerical-integration.md)
9. [第八章：数值优化](./chap08-numerical-optimization.md)
10. [第九章：微分方程求解](./chap09-differential-equations.md)

前置复习不需要从头逐字阅读 . 下标、求和、极限、导数、Taylor 展开、偏导数或梯度中 , 哪一部分生疏 , 就先回去看对应小节 .

## 记号约定

| 符号 | 含义 |
| --- | --- |
| $x$ 或 $r$ | 真值或精确根 |
| $\widehat x$ | 近似值 |
| $x_k$ | 第 $k$ 个迭代值 |
| $e=\widehat x-x$ | 带符号误差 |
| $E=|\widehat x-x|$ | 绝对误差 |
| $R=E/|x|$ | 以真值为分母的相对误差 , 要求 $x\ne0$ |
| $\widehat R=E/|\widehat x|$ | 用近似值作分母的相对误差 , 要求 $\widehat x\ne0$ |
| $\varepsilon$ | 误差容限 , 不是误差本身 |

不同章节沿用课件中的局部记号时 , 会在小节开头重新说明 . 不要只根据字母判断含义 .

## 学习重点

- 第一章 : 误差、有效数字、误差传播、稳定性和数值计算中的消去误差 .
- 第二章 : 二分法、试值法、不动点迭代、Newton 法、割线法及收敛判断 .
- 第三章 : 高斯消元、LU 分解、追赶法、Jacobi、Gauss-Seidel 和 SOR .
- 第四章 : Lagrange 插值、Newton 插值、Hermite 插值、分段插值和三次样条 .
- 第五章 : 最小二乘直线与多项式拟合 , 以及可化为多项式拟合的模型 .
- 第六章 : 差商、误差阶、Richardson 外推和插值型求导 .
- 第七章 : Newton-Cotes 公式、复化公式、Romberg 积分和 Gauss 求积 .
- 第八章 : 一维搜索、黄金分割、Fibonacci 搜索和多元优化的基本思想 .
- 第九章 : Euler、Heun、Runge-Kutta、微分方程组和边值问题 .

标题中标有 "（选讲）" 的部分不作为主线内容 ; 复习时间有限时 , 可以先掌握其余章节中的定义、推导和基本算法 .

## 课件来源

对应课件保存在 [../ppt/PDF/](../ppt/PDF/) :

- `chap01-绪论.pdf` 至 `chap09-微分方程求解.pdf`

笔记中的图片保存在各章节旁边的 `pic_chap*` 目录中 , 引用路径以笔记文件所在目录为基准 .
