# 6. 视区、裁剪窗口和投影

变换决定物体怎样进入观察空间，投影决定观察空间中哪些部分能够被看到，以及三维坐标怎样变成二维图像。本章区分三个容易混淆的对象：视区、观察窗口和投影矩阵。

## 视区是窗口中的像素区域

```cpp
glViewport(x, y, width, height);
```

视区描述 OpenGL 最终把图像写入窗口的哪个矩形区域。参数使用窗口像素坐标，原点通常在窗口左下角。

视区不决定哪些世界坐标可见。它只负责把已经投影到标准化设备空间的结果映射到窗口中的像素位置。

## 二维正交投影

二维程序可以使用：

```cpp
glMatrixMode(GL_PROJECTION);
glLoadIdentity();
gluOrtho2D(left, right, bottom, top);
```

它建立一个矩形观察窗口。窗口中的所有点以平行方式投影到屏幕，因此物体不会因为距离观察者更远而自动变小。

二维例子中常把 `z` 固定为 0，所以 `gluOrtho2D` 足以描述坐标范围。若需要指定三维的前后裁剪面，可以使用：

```cpp
glOrtho(left, right, bottom, top, nearValue, farValue);
```

## 三维正交投影

正交投影的视景体是一个长方体。物体距离相机远近不同，但投影后的尺寸不因距离而变化：

```cpp
glMatrixMode(GL_PROJECTION);
glLoadIdentity();
glOrtho(-4.0, 4.0, -3.0, 3.0, 1.0, 20.0);
```

使用正交投影时，程序仍然要注意观察坐标中的前后方向以及近、远裁剪面。位于视景体之外的物体不会进入后续光栅化阶段。

## 三维透视投影

透视投影让远处物体看起来更小，常用 `gluPerspective`：

```cpp
glMatrixMode(GL_PROJECTION);
glLoadIdentity();
gluPerspective(
    45.0,
    static_cast<double>(width) / height,
    1.0,
    30.0
);
```

四个参数分别表示垂直视野角、投影平面的宽高比、近裁剪面距离和远裁剪面距离。

近、远裁剪面的距离必须为正值。它们描述沿观察方向距离观察者的范围，而不是把物体坐标中的任意 `z` 值直接填进去。

## 投影矩阵和模型视图矩阵分开设置

一个三维显示回调通常按照下面的顺序准备场景：

```cpp
glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

glMatrixMode(GL_MODELVIEW);
glLoadIdentity();
gluLookAt(
    0.0, 3.0, 7.0,
    0.0, 0.0, 0.0,
    0.0, 1.0, 0.0
);

drawScene();
```

投影矩阵在 reshape 回调中设置，因为窗口宽高改变时需要重新计算宽高比。模型视图矩阵在每帧绘制开始时设置，因为相机和物体变换属于当前场景状态。

阅读这类代码时，可以按两个问题检查：

1. `GL_PROJECTION` 中是否已经建立了正确的观察空间；
2. `GL_MODELVIEW` 中是否已经把物体放到了相机能看到的位置。

如果矩阵模式错误，程序可能仍然显示某些图形，但后续变换会作用到错误的矩阵上，问题通常会表现为物体消失、比例异常或窗口变化后画面失真。

