# 安装指南

## 前置要求

在开始构建项目之前，请确保你的系统已安装以下工具：

### 必需工具

1. **C++ 编译器**（以下任一即可）
   - g++ 8.1.0 或更高版本
   - clang++ 22.1.0 或更高版本
   
   验证安装：
   ```bash
   g++ --version
   # 或
   clang++ --version
   ```

2. **CMake 3.10 或更高版本**
   
   验证安装：
   ```bash
   cmake --version
   ```
   
   如果未安装，从官网下载：https://cmake.org/download/

3. **GNU Make**
   
   验证安装：
   ```bash
   make --version
   ```
   
   通常随 MinGW-W64 一起安装。

4. **libcurl 开发库**（见下方安装说明）

### 可选工具

- **Git**：用于版本控制
  ```bash
  git --version
  ```

- **GDB**：用于调试
  ```bash
  gdb --version
  ```

## Windows 环境下安装 libcurl

### 方法1：使用预编译的二进制文件（推荐）

1. 访问 curl 官方下载页面：https://curl.se/windows/
2. 下载适合你系统的版本（推荐下载 MinGW 64-bit 版本）
3. 解压到某个目录，例如 `D:\program\curl`
4. 确保解压后的目录结构如下：
   ```
   D:\program\curl\
   ├── bin\          (包含 libcurl.dll 等)
   ├── include\      (包含 curl/curl.h 等头文件)
   └── lib\          (包含 libcurl.dll.a 或 libcurl.a)
   ```

### 方法2：使用 vcpkg 包管理器

如果你安装了 vcpkg：

```bash
vcpkg install curl
```

然后使用 vcpkg 工具链构建：

```bash
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=[vcpkg root]/scripts/buildsystems/vcpkg.cmake
make
```

## 构建项目

### 步骤1：创建构建目录

```bash
mkdir build
cd build
```

### 步骤2：配置项目

**重要提示**：必须手动指定 libcurl 的路径，CMake 无法自动找到。

```bash
cmake .. -DCURL_INCLUDE_DIR="D:/program/curl/include" -DCURL_LIBRARY="D:/program/curl/lib/libcurl.dll.a"
```

**注意事项**：
- 路径使用正斜杠 `/` 而不是反斜杠 `\`
- 如果你的 libcurl 是静态库，使用 `libcurl.a`；如果是动态库，使用 `libcurl.dll.a`
- 根据你的实际安装路径调整上述命令

### 步骤3：编译

```bash
make
```

编译成功后会生成：
- `libmapi-sdk.a` - MAPI SDK 静态库
- `mapi-example.exe` - 示例程序

### 步骤4：运行示例

在运行示例程序前，需要确保 `libcurl.dll` 在系统路径中，或者将其复制到可执行文件目录：

```bash
# 方法1：复制 DLL 到 build 目录
cp D:/program/curl/bin/libcurl.dll .

# 方法2：添加到 PATH（临时）
export PATH=$PATH:/d/program/curl/bin

# 运行示例
./mapi-example.exe
```

## 使用 g++ 或 clang++ 编译

你可以选择使用哪个编译器：

```bash
# 使用 g++（默认）
cmake .. -DCMAKE_CXX_COMPILER=g++ -DCURL_INCLUDE_DIR="D:/program/curl/include" -DCURL_LIBRARY="D:/program/curl/lib/libcurl.dll.a"

# 使用 clang++
cmake .. -DCMAKE_CXX_COMPILER=clang++ -DCURL_INCLUDE_DIR="D:/program/curl/include" -DCURL_LIBRARY="D:/program/curl/lib/libcurl.dll.a"
```

## 完整构建示例

以下是完整的构建命令序列：

```bash
# 从项目根目录开始
mkdir build
cd build

# 配置（使用你的实际 curl 路径）
cmake .. -DCURL_INCLUDE_DIR="D:/program/curl/include" -DCURL_LIBRARY="D:/program/curl/lib/libcurl.dll.a"

# 编译
make

# 复制必要的 DLL
cp D:/program/curl/bin/libcurl.dll .

# 运行示例（需要先修改示例代码中的凭据）
./mapi-example.exe
```

## 常见问题

### 问题1：CMake 找不到 curl

**错误信息**：`CURL not found`

**解决方案**：必须手动指定 CURL_INCLUDE_DIR 和 CURL_LIBRARY：
```bash
cmake .. -DCURL_INCLUDE_DIR="D:/program/curl/include" -DCURL_LIBRARY="D:/program/curl/lib/libcurl.dll.a"
```

### 问题2：运行时找不到 libcurl.dll

**错误信息**：`The code execution cannot proceed because libcurl.dll was not found`

**解决方案**：
1. 将 `D:\program\curl\bin\libcurl.dll` 复制到 build 目录
2. 或者将 `D:\program\curl\bin` 添加到系统 PATH 环境变量

### 问题3：链接错误

**错误信息**：`undefined reference to curl_easy_init`

**解决方案**：
1. 确保使用正确的库文件（`libcurl.dll.a` 用于动态链接，`libcurl.a` 用于静态链接）
2. 检查 libcurl 是否为 MinGW 编译的版本（不要使用 MSVC 版本）

### 问题4：SSL 相关错误

**错误信息**：运行时 SSL 连接失败

**解决方案**：
1. 确保下载的 libcurl 包含 SSL 支持（OpenSSL 或 WinSSL）
2. 如果使用 OpenSSL，可能需要额外的 DLL 文件（如 libssl-*.dll, libcrypto-*.dll）

### 问题5：编译器版本不兼容

**错误信息**：编译错误或链接错误

**解决方案**：
确保 libcurl 是用相同或兼容的编译器版本编译的。你当前使用：
- g++ 8.1.0
- clang++ 22.1.0

建议下载对应编译器版本的 libcurl 预编译包。
