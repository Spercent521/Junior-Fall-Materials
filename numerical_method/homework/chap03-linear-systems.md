# 第三章作业

## 3.1

### 1. 高斯列主元消去法

#### (1)

**解：** 增广矩阵为

$$
\left[
\begin{array}{rrr|r}
-3&2&6&4\\
10&-7&0&7\\
5&-1&5&6
\end{array}
\right].
$$

第一列选取 $10$ 为主元，交换 $R_1,R_2$：

$$
\left[
\begin{array}{rrr|r}
10&-7&0&7\\
-3&2&6&4\\
5&-1&5&6
\end{array}
\right].
$$

作行变换

$$
R_2\leftarrow R_2+\frac3{10}R_1,\qquad
R_3\leftarrow R_3-\frac12R_1,
$$

得

$$
\left[
\begin{array}{rrr|r}
10&-7&0&7\\
0&-\frac1{10}&6&\frac{61}{10}\\
0&\frac52&5&\frac52
\end{array}
\right].
$$

第二列选取 $5/2$ 为主元，交换 $R_2,R_3$，再作

$$
R_3\leftarrow R_3+\frac1{25}R_2,
$$

得

$$
\left[
\begin{array}{rrr|r}
10&-7&0&7\\
0&\frac52&5&\frac52\\
0&0&\frac{31}{5}&\frac{31}{5}
\end{array}
\right].
$$

回代得

$$
x_3=1,\qquad
x_2=\frac{\frac52-5x_3}{5/2}=-1,\qquad
x_1=\frac{7+7x_2}{10}=0.
$$

故

$$
\boxed{x=(0,-1,1)^T}.
$$

#### (2)

**解：** 增广矩阵为

$$
\left[
\begin{array}{rrr|r}
11&-3&-2&3\\
-23&11&1&0\\
1&2&2&-1
\end{array}
\right].
$$

第一列选取 $-23$ 为主元，交换 $R_1,R_2$，再作

$$
R_2\leftarrow R_2+\frac{11}{23}R_1,\qquad
R_3\leftarrow R_3+\frac1{23}R_1,
$$

得

$$
\left[
\begin{array}{rrr|r}
-23&11&1&0\\
0&\frac{52}{23}&-\frac{35}{23}&3\\
0&\frac{57}{23}&\frac{47}{23}&-1
\end{array}
\right].
$$

第二列选取 $57/23$ 为主元，交换 $R_2,R_3$，再作

$$
R_3\leftarrow R_3-\frac{52}{57}R_2,
$$

得

$$
\left[
\begin{array}{rrr|r}
-23&11&1&0\\
0&\frac{57}{23}&\frac{47}{23}&-1\\
0&0&-\frac{193}{57}&\frac{223}{57}
\end{array}
\right].
$$

回代得

$$
x_3=-\frac{223}{193},
$$

$$
x_2=\frac{-23-47x_3}{57}=\frac{106}{193},
$$

$$
x_1=\frac{11x_2+x_3}{23}=\frac{41}{193}.
$$

故

$$
\boxed{x=\left(\frac{41}{193},\frac{106}{193},-\frac{223}{193}\right)^T}.
$$

### 2. 抛物线参数

**解：** 将 $(1,6),(2,5),(3,2)$ 代入 $y=A+Bx+Cx^2$，得

$$
\begin{cases}
A+B+C=6,\\
A+2B+4C=5,\\
A+3B+9C=2.
\end{cases}
$$

消去 $A$，得

$$
B+3C=-1,\qquad B+5C=-3.
$$

两式相减得 $2C=-2$，故 $C=-1$。回代得 $B=2,\ A=5$。

因此

$$
\boxed{A=5,\quad B=2,\quad C=-1},
\qquad
\boxed{y=5+2x-x^2}.
$$

## 3.2

### (1) 追赶法

**解：** 对三对角矩阵采用 $A=LU$ 分解，其中 $L$ 为单位下三角矩阵，$U$ 的主对角元素记为 $u_i$。本题分解系数为

$$
\begin{aligned}
u_1&=4,\\
\ell_2&=\frac14,&
u_2&=4-\frac14\cdot2=\frac72,\\
\ell_3&=\frac1{u_2}=\frac27,&
u_3&=4-\frac27\cdot2=\frac{24}{7},\\
\ell_4&=\frac1{u_3}=\frac7{24},&
u_4&=4-\frac7{24}\cdot2=\frac{41}{12}.
\end{aligned}
$$

故

$$
L=
\begin{pmatrix}
1&0&0&0\\
\frac14&1&0&0\\
0&\frac27&1&0\\
0&0&\frac7{24}&1
\end{pmatrix},
\qquad
U=
\begin{pmatrix}
4&2&0&0\\
0&\frac72&2&0\\
0&0&\frac{24}{7}&2\\
0&0&0&\frac{41}{12}
\end{pmatrix}.
$$

解 $Lz=b$，得

$$
\begin{aligned}
z_1&=1,\\
z_2&=2-\frac14z_1=\frac74,\\
z_3&=3-\frac27z_2=\frac52,\\
z_4&=4-\frac7{24}z_3=\frac{157}{48}.
\end{aligned}
$$

解 $Ux=z$，得

$$
\begin{aligned}
x_4&=\frac{157/48}{41/12}=\frac{157}{164},\\
x_3&=\frac{z_3-2x_4}{24/7}=\frac7{41},\\
x_2&=\frac{z_2-2x_3}{7/2}=\frac{33}{82},\\
x_1&=\frac{z_1-2x_2}{4}=\frac2{41}.
\end{aligned}
$$

因此

$$
\boxed{x=\left(\frac2{41},\frac{33}{82},\frac7{41},\frac{157}{164}\right)^T}.
$$

### (2)

**解：**

#### (a) LU 分解

由

$$
A=
\begin{pmatrix}
2&4&0&0\\
4&2&4&0\\
0&4&2&4\\
0&0&4&2
\end{pmatrix}
$$

依次求得

$$
\begin{aligned}
u_1&=2,\\
\ell_2&=\frac42=2,&
u_2&=2-2\cdot4=-6,\\
\ell_3&=\frac4{-6}=-\frac23,&
u_3&=2-\left(-\frac23\right)4=\frac{14}{3},\\
\ell_4&=\frac4{14/3}=\frac67,&
u_4&=2-\frac67\cdot4=-\frac{10}{7}.
\end{aligned}
$$

故 $A=LU$，其中

$$
\boxed{
L=
\begin{pmatrix}
1&0&0&0\\
2&1&0&0\\
0&-\frac23&1&0\\
0&0&\frac67&1
\end{pmatrix},
\qquad
U=
\begin{pmatrix}
2&4&0&0\\
0&-6&4&0\\
0&0&\frac{14}{3}&4\\
0&0&0&-\frac{10}{7}
\end{pmatrix}.
}
$$

#### (b) 追赶法求解

由 $b=(1,0,0,-1/7)^T$，解 $Lz=b$：

$$
\begin{aligned}
z_1&=1,\\
z_2&=-2z_1=-2,\\
z_3&=\frac23z_2=-\frac43,\\
z_4&=-\frac17-\frac67z_3=1.
\end{aligned}
$$

再解 $Ux=z$：

$$
\begin{aligned}
x_4&=\frac1{-10/7}=-\frac7{10},\\
x_3&=\frac{-\frac43-4x_4}{14/3}=\frac{11}{35},\\
x_2&=\frac{-2-4x_3}{-6}=\frac{19}{35},\\
x_1&=\frac{1-4x_2}{2}=-\frac{41}{70}.
\end{aligned}
$$

因此

$$
\boxed{x=\left(-\frac{41}{70},\frac{19}{35},\frac{11}{35},-\frac7{10}\right)^T}.
$$

## 3.3

**解：** 设

$$
A=
\begin{pmatrix}
4&2&1\\
2&5&-2\\
1&-2&7
\end{pmatrix},
\qquad b=(23,29,0)^T.
$$

第一列的消元乘子为

$$
\ell_{21}=\frac12,\qquad \ell_{31}=\frac14.
$$

作

$$
R_2\leftarrow R_2-\frac12R_1,\qquad
R_3\leftarrow R_3-\frac14R_1,
$$

得

$$
\begin{pmatrix}
4&2&1\\
0&4&-\frac52\\
0&-\frac52&\frac{27}{4}
\end{pmatrix}.
$$

第二列的消元乘子为 $\ell_{32}=-5/8$。继续消元，得

$$
u_{33}=\frac{27}{4}-\frac{25}{16}=\frac{83}{16}.
$$

因此 $A=LU$，其中

$$
L=
\begin{pmatrix}
1&0&0\\
\frac12&1&0\\
\frac14&-\frac58&1
\end{pmatrix},
\qquad
U=
\begin{pmatrix}
4&2&1\\
0&4&-\frac52\\
0&0&\frac{83}{16}
\end{pmatrix}.
$$

解 $Lz=b$：

$$
z_1=23,\qquad
z_2=29-\frac12z_1=\frac{35}{2},
$$

$$
z_3=-\frac14z_1+\frac58z_2=\frac{83}{16}.
$$

解 $Ux=z$：

$$
x_3=\frac{83/16}{83/16}=1,
$$

$$
x_2=\frac{35/2+(5/2)x_3}{4}=5,
\qquad
x_1=\frac{23-2x_2-x_3}{4}=3.
$$

所以

$$
\boxed{x=(3,5,1)^T}.
$$

## 3.4

**解：** 系数矩阵满足

$$
4>2+1,\qquad 5>2+2,\qquad 7>1+2,
$$

故严格对角占优，Jacobi 法与 Gauss–Seidel 法均收敛。

取 $x^{(0)}=(1,1,1)^T$。按课件程序，令

$$
\operatorname{err}_k=\|x^{(k)}-x^{(k-1)}\|_2,\qquad
\operatorname{relerr}_k=
\frac{\operatorname{err}_k}{\|x^{(k)}\|_2+\epsilon_{\rm mach}},
$$

当 $\operatorname{err}_k<\delta$ 或 $\operatorname{relerr}_k<\delta$ 时停止。其中 $\epsilon_{\rm mach}$ 为机器精度，$\delta$ 分别取 $10^{-4}$、$10^{-5}$。

### (1) Jacobi 迭代法

迭代公式为

$$
\begin{cases}
x_1^{(k+1)}=\dfrac{23-2x_2^{(k)}-x_3^{(k)}}4,\\[4pt]
x_2^{(k+1)}=\dfrac{29-2x_1^{(k)}+2x_3^{(k)}}5,\\[4pt]
x_3^{(k+1)}=\dfrac{-x_1^{(k)}+2x_2^{(k)}}7.
\end{cases}
$$

第一轮计算为

$$
x_1^{(1)}=5,\qquad x_2^{(1)}=5.8,\qquad x_3^{(1)}=\frac17.
$$

继续迭代，计算结果如下：

| 要求精度 $\delta$ | 迭代次数 | 停止时的近似解 | 结果保留 4 位小数 |
|---:|---:|---|---|
| $0.0001$ | 18 | $(3.00057207,\ 4.99941859,\ 0.99962823)^T$ | $(3.0006,\ 4.9994,\ 0.9996)^T$ |
| $0.00001$ | 23 | $(3.00007277,\ 4.99992769,\ 0.99995291)^T$ | $(3.0001,\ 4.9999,\ 1.0000)^T$ |

两次停止时的相对步差分别为

$$
\operatorname{relerr}_{18}\approx7.81204\times10^{-5}<10^{-4},
\qquad
\operatorname{relerr}_{23}\approx9.79502\times10^{-6}<10^{-5}.
$$

### (2) Gauss–Seidel 迭代法

迭代公式为

$$
\begin{cases}
x_1^{(k+1)}=\dfrac{23-2x_2^{(k)}-x_3^{(k)}}4,\\[4pt]
x_2^{(k+1)}=\dfrac{29-2x_1^{(k+1)}+2x_3^{(k)}}5,\\[4pt]
x_3^{(k+1)}=\dfrac{-x_1^{(k+1)}+2x_2^{(k+1)}}7.
\end{cases}
$$

第一轮计算为

$$
x_1^{(1)}=5,\qquad
x_2^{(1)}=\frac{29-2\cdot5+2}{5}=4.2,
$$

$$
x_3^{(1)}=\frac{-5+2\cdot4.2}{7}=\frac{17}{35}.
$$

继续迭代，计算结果如下：

| 要求精度 $\delta$ | 迭代次数 | 停止时的近似解 | 结果保留 4 位小数 |
|---:|---:|---|---|
| $0.0001$ | 12 | $(3.00016731,\ 4.99988073,\ 0.99994202)^T$ | $(3.0002,\ 4.9999,\ 0.9999)^T$ |
| $0.00001$ | 14 | $(3.00003284,\ 4.99997659,\ 0.99998862)^T$ | $(3.0000,\ 5.0000,\ 1.0000)^T$ |

两次停止时的相对步差分别为

$$
\operatorname{relerr}_{12}\approx4.53624\times10^{-5}<10^{-4},
\qquad
\operatorname{relerr}_{14}\approx8.90464\times10^{-6}<10^{-5}.
$$

以上精度采用课件程序的停止判据，$\operatorname{err}_k$ 与 $\operatorname{relerr}_k$ 分别表示绝对步差与相对步差。
