# 7. CS 算法：把线段裁剪到窗口内

二维 OpenGL 程序通常只希望绘制观察窗口内部的部分。为了说明“先判断，再求交点，再更新几何对象”的过程，本章实现 Cohen–Sutherland 线段裁剪算法。这里把它当作一个完整的图形程序例子，而不是要求记忆的孤立公式。

## 用四个位描述端点位置

设裁剪窗口为：

$$
[L,R]\times[B,T].
$$

给每个端点分配四个位：

| 位 | 条件 |
| --- | --- |
| `1` | 点在左侧，`x < L` |
| `2` | 点在右侧，`x > R` |
| `4` | 点在下方，`y < B` |
| `8` | 点在上方，`y > T` |

一个点可以同时位于两个外侧。例如点同时在左侧和下方，区域码为 `1 | 4`，结果是 `5`。窗口内部和边界上的点四个位都是 0。

```cpp
int code(int x, int y, int left, int right, int bottom, int top)
{
    int result = 0;

    if (x < left) {
        result |= 1;
    }
    if (x > right) {
        result |= 2;
    }
    if (y < bottom) {
        result |= 4;
    }
    if (y > top) {
        result |= 8;
    }

    return result;
}
```

这里的 `|=` 是按位或赋值。它把某个外侧标记加入已有区域码。

## 两个快速判断

设两个端点的区域码为 `code1` 和 `code2`。

### 快速接受

```cpp
if ((code1 | code2) == 0) {
    // 两个端点都在窗口内
}
```

两个端点都在窗口内时，由于矩形窗口是凸集，连接两个端点的线段也在窗口内，可以直接保留。

### 快速丢弃

```cpp
if ((code1 & code2) != 0) {
    // 两个端点共同位于某个外侧
}
```

按位与不为 0 表示两个端点至少共享一个外侧。例如结果包含 `1`，说明两个端点都在窗口左边，线段不可能穿过窗口。

如果按位或不为 0，但按位与为 0，两个端点位于不同外侧，线段可能穿过窗口，需要继续求交点。

## 计算线段与边界的交点

令线段端点为：

$$
P_1=(x_1,y_1),\qquad P_2=(x_2,y_2).
$$

与竖直边界 `x = xb` 相交时，可以先求参数：

$$
t=\frac{x_b-x_1}{x_2-x_1},
$$

再计算：

$$
y=y_1+t(y_2-y_1).
$$

与水平边界 `y = yb` 相交时，交换横纵坐标的角色：

$$
t=\frac{y_b-y_1}{y_2-y_1},
\qquad
x=x_1+t(x_2-x_1).
$$

程序必须在分母为 0 时避免直接除法。若线段与某条边界平行，对应的边界通常不能作为这一步的交点，需要根据区域码选择其他边界或直接丢弃。

## 裁剪循环

裁剪循环的每一轮做同样的事情：

1. 重新计算两个端点的区域码；
2. 区域码按位或为 0，接受线段；
3. 区域码按位与不为 0，丢弃线段；
4. 选择一个位非零的端点；
5. 根据该位选择左、右、下或上边界；
6. 计算交点；
7. 用交点替换选中的外部端点；
8. 回到第 1 步。

下面的实现保留浮点坐标，返回 `true` 表示裁剪后仍有可见部分：

```cpp
#include <algorithm>

struct Point
{
    double x;
    double y;
};

int regionCode(
    Point p,
    double left,
    double right,
    double bottom,
    double top)
{
    int result = 0;

    if (p.x < left) {
        result |= 1;
    }
    if (p.x > right) {
        result |= 2;
    }
    if (p.y < bottom) {
        result |= 4;
    }
    if (p.y > top) {
        result |= 8;
    }

    return result;
}

bool clipLine(
    Point& a,
    Point& b,
    double left,
    double right,
    double bottom,
    double top)
{
    while (true) {
        int codeA = regionCode(a, left, right, bottom, top);
        int codeB = regionCode(b, left, right, bottom, top);

        if ((codeA | codeB) == 0) {
            return true;
        }
        if ((codeA & codeB) != 0) {
            return false;
        }

        int outside = codeA != 0 ? codeA : codeB;
        Point intersection{};

        if (outside & 1) {
            if (b.x == a.x) {
                return false;
            }
            intersection.x = left;
            intersection.y =
                a.y + (b.y - a.y) * (left - a.x) / (b.x - a.x);
        } else if (outside & 2) {
            if (b.x == a.x) {
                return false;
            }
            intersection.x = right;
            intersection.y =
                a.y + (b.y - a.y) * (right - a.x) / (b.x - a.x);
        } else if (outside & 4) {
            if (b.y == a.y) {
                return false;
            }
            intersection.y = bottom;
            intersection.x =
                a.x + (b.x - a.x) * (bottom - a.y) / (b.y - a.y);
        } else {
            if (b.y == a.y) {
                return false;
            }
            intersection.y = top;
            intersection.x =
                a.x + (b.x - a.x) * (top - a.y) / (b.y - a.y);
        }

        if (codeA != 0) {
            a = intersection;
        } else {
            b = intersection;
        }
    }
}
```

`outside` 选择的是一个非零区域码，不是两个区域码的按位或。按位或只用于快速接受判断。交点替换端点后，函数重新计算区域码，因此不能直接假定新端点已经完全位于窗口内。

## 把裁剪结果交给 OpenGL

算法本身只处理几何坐标。它可以在绘制前被调用：

```cpp
Point a{-2.0, 1.0};
Point b{ 3.0, 4.0};

if (clipLine(a, b, 0.0, 2.0, 0.0, 2.0)) {
    glBegin(GL_LINES);
    glVertex2d(a.x, a.y);
    glVertex2d(b.x, b.y);
    glEnd();
}
```

这里的程序先把线段裁剪到 `[0,2] × [0,2]`，只有裁剪成功时才向 OpenGL 提交新的两个端点。OpenGL 自己也有观察空间裁剪阶段，但手写 CS 算法可以展示一个图形算法如何在提交图元之前改变几何数据。

