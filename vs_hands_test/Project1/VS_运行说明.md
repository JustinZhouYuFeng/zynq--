# VS 阶段运行说明

当前阶段只做 Visual Studio C++ 仿真：图像预处理 + 神经网络训练 + 神经网络推理 + 识别 `digit.png` 和 `test.jpg`。暂时不做 Vivado HLS。

## 打开方式

用 Visual Studio 打开：

`D:\Download\expreience\hls_test\vs_hands_test\Project1\Project1.slnx`

建议选择 `x64` + `Debug` 或 `Release`，直接本地调试运行。

## 第一次运行

第一次运行如果没有模型文件，会自动：

1. 读取 `data\mnist` 里的 MNIST 训练集和测试集。
2. 从 `digit.png`、`test.jpg` 中提取本地纸面手写数字样本。
3. 对本地样本做平移增强。
4. 训练全连接神经网络 `784 -> 16 -> 16 -> 10`。
5. 保存模型到 `out\mnist_fcnn_model.bin`。
6. 导出讲义形式的权重偏置文件：
   - `out\weight1.dat`
   - `out\bias1.dat`
   - `out\weight2.dat`
   - `out\bias2.dat`
   - `out\weight3.dat`
   - `out\bias3.dat`
7. 识别 `digit.png` 和 `test.jpg`。

第一次训练会比较慢，后续运行会直接加载已保存模型。

## 命令参数

- 无参数：有模型就加载，没有模型就训练，然后识别图片。
- `train`：强制重新训练。
- `infer`：只加载已有模型并识别图片；如果模型不存在会报错。

## 当前文件分工

- `main.cpp`：主流程，训练/加载模型，然后识别两张图片。
- `mnist_loader.h/.cpp`：读取 MNIST IDX 数据集。
- `image_preprocess.h/.cpp`：图片阈值、连通域分割、裁剪、归一化成 28x28。
- `neural_net.h/.cpp`：全连接神经网络训练、推理、保存、导出 dat 权重。
- `stb_image_impl.cpp`：VS 阶段读取 jpg/png 图片。
- `hls_digit_core.h/.cpp`：上一版规则识别核心，暂时保留，后面迁 HLS 时再决定是否删除或整合。

## 数据集说明

当前已经放入 MNIST 官方数据：

- 训练集：60000 张
- 测试集：10000 张

同时代码会自动把你文件夹里的 `digit.png` 和 `test.jpg` 分割出来作为本地纸面手写风格增强样本，补足纯 MNIST 与考核照片风格不一致的问题。

## 一行修改考核参数

三个主要考核参数都集中在 `experiment_config.h`。

### 1. 修改隐藏层数

只需要改这一行：

```cpp
inline static const std::vector<int> HIDDEN_LAYERS = {16, 16};
```

例子：

```cpp
inline static const std::vector<int> HIDDEN_LAYERS = {16, 16, 16};
```

表示 3 个隐藏层：

`784 -> 16 -> 16 -> 16 -> 10`

再例如：

```cpp
inline static const std::vector<int> HIDDEN_LAYERS = {32, 16, 16};
```

表示 3 个隐藏层，第一层节点数改成 32：

`784 -> 32 -> 16 -> 16 -> 10`

修改后需要删除旧模型或使用 `train` 参数重新训练。训练完成后会按层数自动导出 `weight1.dat`、`weight2.dat`、`weight3.dat` 等权重文件，以及对应的 `bias*.dat`。

### 2. 修改隐藏层激活函数

只需要改这一行：

```cpp
inline static const ActivationType HIDDEN_ACTIVATION = ActivationType::Sigmoid;
```

可选：

```cpp
ActivationType::Relu
ActivationType::Tanh
ActivationType::Sigmoid
```

修改后需要重新训练。

### 3. 修改摄像头捕获数字区域大小

只需要改这一行：

```cpp
inline static const int CAPTURE_REGION_SIZE = 112;
```

可选：

```cpp
112
140
```

该参数表示从摄像头画面里取 `112x112` 或 `140x140` 的数字区域，再归一化成神经网络输入的 `28x28`。
