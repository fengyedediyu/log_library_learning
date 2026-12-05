# LogLibrary

一个基于 C++17 的异步日志库，使用单例模式 + 后台线程 + 双缓冲思想实现多线程下的日志写入。

> 这是一个**学习巩固类项目**，目标是在实现过程中深入掌握 **多线程编程、设计模式与 C++ 现代特性**，而非生产级日志框架。
> 本项目不是真正的.dll动态库，目前只能**以源码方式引入**，直接编译源文件。

## 特性

- **异步写入**：业务线程只需把消息放入队列，由独立的后台日志线程统一写文件，I/O 不阻塞业务路径。
- **单例模式**：全局唯一日志实例，线程安全的 `getInstance()`（Meyers' Singleton）。
- **多线程安全**：`std::mutex` + `std::condition_variable` 做生产者-消费者同步，多个工作线程可并发写日志。
- **分级日志**：`DEBUG / INFO / WARN / ERROR` 四级（`enum class`，避免非法取值），可设置最低输出级别。
- **可变参数格式化**：类似 `printf` 的 `logInfo("%s %d", ...)` 接口，基于可变参数模板 + `snprintf`。
- **日志滚动（Rolling）**：按文件大小自动切分，最多保留 5 个历史文件（`name.1.txt ~ name.5.txt`），超出自动删除最旧的。
- **周期刷新**：每写入 10 条日志主动 `flush` 一次，降低进程异常退出时的日志丢失风险。
- **手动刷新**：提供 `flush()` 接口，阻塞等待后台线程把当前日志写完。
- **毫秒级时间戳**：精确到毫秒（`%F %T.xxx`），同时输出到控制台与文件。
- **微秒级返回**：测试程序 `test.cpp` 调用 `logInfo` 函数，终端输出平均返回时长 `Each: 1.409us` 。

## 技术栈

| 类别 | 内容 |
| --- | --- |
| 语言 | C++17 |
| 构建 | CMake ≥ 3.10 |
| 依赖 | 无 |
| 编译器 | GCC ≥ 8 / Clang ≥ 7 |
| 平台 | Linux  |

## 目录结构

```
LogLibrary/
├── CMakeLists.txt        # 构建脚本
├── .gitignore
├── include/
│   └── logger.h         # Logger 类声明 + 模板方法实现
├── src/
│   ├── logger.cpp       # 核心实现：后台线程、队列、滚动、刷新
│   └── test.cpp         # 8 线程 × 1250 条日志的压测示例
└── LICENSE
```

## 快速开始

```bash
git clone https://github.com/fengyedediyu/log_library_learning.git
cd log_library_learning

mkdir build && cd build
cmake ..
cmake --build .
./LogLibrary
```

运行 `test.cpp` 中的示例：8 个工作线程，每个线程写入 1250 条 `INFO` 日志，结束后输出总耗时与单条平均耗时。

## 使用示例

```cpp
#include "logger.h"

int main()
{
    Logger& logger = Logger::getInstance();

    logger.setMinimumLevel(Logger::LogLevel::info);
    logger.setMaximumFileSize(20);
    logger.setLogPath("my_app.txt");

    logger.logDebug("this debug is hidden");
    logger.logInfo("user %d logged in", 42);
    logger.logWarning("disk usage %.1lf%%", 87.3);
    logger.logError("connection timeout from %s", "10.0.0.1");

    logger.flush();
    return 0;
}
```

输出示例：

```
2026-12-03 14:20:31.123 INFO user 42 logged in
2026-12-03 14:20:31.124 WARN disk usage 87.3%
2026-12-03 14:20:31.125 ERROR connection timeout from 10.0.0.1
```

## 核心机制

### 1. 生产者-消费者模型

- **生产者**：业务线程调用 `logDebug/logInfo/...`，加锁把 `LogMessage` 放入 `std::queue`，然后 `notify_one()` 唤醒后台线程。
- **消费者**：后台日志线程在 `logCv.wait()` 上阻塞，被唤醒后一次性把整个队列 `swap` 出来，再逐条写文件。
- **双缓冲思想**：一次 `swap` 把队列取空，写文件期间不再持有 `logMtx`，业务线程可以继续入队，从而降低锁竞争。

### 2. 线程安全的单例

```cpp
Logger& Logger::getInstance()
{
    static Logger logger;
    return logger;
}
```

同时把拷贝构造与赋值运算符 `= delete`，防止外部复制实例。

### 3. 日志滚动

当当前文件大小超过阈值时：

1. 关闭文件；
2. 把 `app.txt` 重命名为 `app.1.txt`，原 `app.1.txt` → `app.2.txt`，依此类推；
3. 最旧的 `app.5.txt` 直接删除；
4. 重新打开 `app.txt` 继续写入。

文件操作通过`std::filesystem`（C++17）实现。

### 4. 优雅退出

析构函数中：

1. 加锁置 `stop = true`，`notify_all()` 唤醒后台线程；
2. 后台线程把队列中剩余消息写完后退出循环；
3. `logThread.join()` 等待其结束，再关闭文件流。

整个流程用 `try/catch` 包裹，避免在析构函数中抛出异常导致 `std::terminate`。

## 学到的知识点

这个项目是为了巩固以下知识而写的，源码中都能找到对应实现：

- **多线程**：`std::thread`、`std::mutex`、`std::lock_guard` / `std::unique_lock`、`std::condition_variable`、`std::atomic`、生产者-消费者、线程退出与 `join`。
- **设计模式**：单例模式（Meyers' Singleton + 禁止拷贝）。
- **C++17 新特性**：`std::filesystem`、`enum class`、可变参数模板（variadic templates）、结构化时间格式化 `std::put_time`、`std::string` 字面量 `"s"`。

## 设计上的取舍与已知问题

这一节记录我在写这个项目过程中**真实意识到、但还没有来得及改**的问题。

1. **格式化基于 `snprintf`，类型不安全**  
   目前用 `snprintf(NULL, 0, format, args...)` 先算长度再格式化。一旦 `format` 与参数类型对不上（比如 `%d` 传了 `std::string`），就是未定义行为，可能产生乱码甚至崩溃。未来应迁移到 C++20 的 `std::format` 以获得编译期类型检查。

2. **入队时持锁做字符串格式化，临界区偏大**  
   `logMessage` 在 `std::lock_guard(logMtx)` 内部调用了 `toFormatString(...)`，即「**持锁做格式化**」。常规情况下日志很短、影响可以忽略，但极端情况下（超长 format、超大 args）会显著拉长临界区，拖慢所有生产者线程。未来可以尝试先在锁外格式化，再加锁入队。

3. **日志滚动依赖文件结构假设，缺乏异常恢复**  
   `rollFiles` 假设磁盘上就是 `app.txt → app.1.txt → ... → app.5.txt` 这一套命名。如果用户手动删改了其中某个文件，`std::filesystem::rename` 会抛异常，目前只在最外层 `catch` 打一行 `stderr`，没有针对「文件结构已被破坏」的重建/跳过逻辑，严重时会导致后台线程直接退出、后续日志全部丢失。后续应该完善相关的异常处理机制，避免用户端误操作导致全盘崩溃。

4. **`flushCount` 是函数内写死的常量，外部不可调**  
   `defaultFlushCount = 10` 直接硬编码在 `logMessageAsync` 内部。使用者没法根据自己的偏好调整刷盘频率，也没有对外暴露接口。应该提供给用户修改的接口，或者最起码将变量定义迁移至类内部而不是函数内部。

5. **普通队列 + 多处 `lock_guard`，写盘路径仍有锁开销**  
   消费者线程虽然只负责写文件，但循环里反复拿 `pathMtx` 检查 `modifyPath`、刷新缓冲区、判断文件大小。用的是 `std::queue` 而非无锁队列，在高频写入场景下，后台线程自身的加锁/释放开销会成为吞吐瓶颈。后续的改进方向有：使用无锁队列、将文件路径读取与原异步函数解耦、将析构函数需要的落盘与该异步函数解耦，避免一个函数承载过多功能。

6. **测试程序：压测输出丢失**  
   测试程序中如果数据量过大，控制台可能无法打印出压测时间，导致信息丢失。目前尚未查明压测时间信息缺失的原因，怀疑是该信息被海量数据淹没。一种可能的解决方案是将压测时间保存到文件中。

> 这些问题正是下一步迭代的方向，也欢迎提 Issue 一起讨论怎么改。

## License

本项目基于 [MIT License](LICENSE) 开源。
