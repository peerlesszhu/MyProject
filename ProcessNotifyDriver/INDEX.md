# ProcessNotify Driver - 文档导航

## 📖 快速导航

根据你的需求，选择相应的文档：

| 我想... | 阅读这个 | 预计时间 |
|---------|---------|---------|
| **快速开始** | [QUICKSTART.md](QUICKSTART.md) | 5-10分钟 |
| **了解项目** | [PROJECT_OVERVIEW.md](PROJECT_OVERVIEW.md) | 15分钟 |
| **学习原理** | [README.md](README.md) | 20分钟 |
| **查看示例** | [USAGE_EXAMPLES.md](USAGE_EXAMPLES.md) | 30分钟 |
| **编译驱动** | [BUILD_INSTRUCTIONS.md](BUILD_INSTRUCTIONS.md) | 20分钟 |

---

## 📂 文件说明

### 📝 源代码文件

| 文件 | 说明 | 难度 | 代码行数 |
|------|------|------|---------|
| `ProcessNotify.c` | 完整实现版（含详细注释） | ⭐⭐⭐ | ~400 |
| `ProcessNotify_Simple.c` | 简化学习版 | ⭐ | ~100 |
| `ProcessNotify.h` | 头文件（常量、宏定义） | ⭐ | ~50 |

**推荐阅读顺序**：
```
1. ProcessNotify_Simple.c  (理解基本流程)
2. ProcessNotify.h          (了解配置项)
3. ProcessNotify.c          (学习完整实现)
```

---

### 🔧 构建配置文件

| 文件 | 用途 | 构建系统 |
|------|------|---------|
| `ProcessNotify.vcxproj` | Visual Studio 项目 | MSBuild |
| `sources` | WDK 构建配置 | WDK Build |
| `makefile` | WDK makefile | WDK Build |
| `ProcessNotify.inf` | 驱动安装配置 | Windows Driver Installer |

**使用场景**：
- **Visual Studio 开发**：打开 `.vcxproj` 文件
- **命令行构建**：使用 `msbuild` + `.vcxproj` 或 WDK `build` 命令
- **驱动安装**：使用 `.inf` 文件（或直接用脚本）

---

### 🚀 自动化脚本

| 文件 | 功能 | 需要权限 |
|------|------|---------|
| `install_driver.bat` | 自动安装驱动 | 管理员 |
| `uninstall_driver.bat` | 自动卸载驱动 | 管理员 |

**使用方法**：
```cmd
# 右键 → 以管理员身份运行
install_driver.bat
```

---

### 📚 文档文件

#### 入门文档

| 文档 | 适合人群 | 内容 |
|------|---------|------|
| **[QUICKSTART.md](QUICKSTART.md)** | 所有人 | 5分钟快速开始 |
| **[INDEX.md](INDEX.md)** | 所有人 | 本文件（导航） |

#### 核心文档

| 文档 | 适合人群 | 内容 |
|------|---------|------|
| **[README.md](README.md)** | 开发者 | 技术原理详解 |
| **[PROJECT_OVERVIEW.md](PROJECT_OVERVIEW.md)** | 项目经理 | 项目架构和规划 |

#### 专题文档

| 文档 | 适合人群 | 内容 |
|------|---------|------|
| **[USAGE_EXAMPLES.md](USAGE_EXAMPLES.md)** | 中级开发者 | 代码示例和场景 |
| **[BUILD_INSTRUCTIONS.md](BUILD_INSTRUCTIONS.md)** | 所有开发者 | 完整构建指南 |

---

## 🎯 学习路径

### 路径 1: 快速上手（1小时）

```
第1步: QUICKSTART.md (10分钟)
   ↓
第2步: 编译和安装 (20分钟)
   ↓
第3步: 阅读 ProcessNotify_Simple.c (20分钟)
   ↓
第4步: 修改代码并重新编译 (10分钟)
```

**目标**：能够加载驱动并看到输出

---

### 路径 2: 深入理解（4小时）

```
第1步: README.md - 技术原理 (30分钟)
   ↓
第2步: ProcessNotify.c - 完整实现 (60分钟)
   ↓
第3步: USAGE_EXAMPLES.md - 代码示例 (60分钟)
   ↓
第4步: 实践项目 - 实现过滤功能 (90分钟)
```

**目标**：理解进程监控原理并能独立开发

---

### 路径 3: 精通驱动开发（2-4周）

```
Week 1: 基础
  - 所有文档完整阅读
  - 理解内核概念（IRQL、内存管理）
  - 完成基本示例

Week 2: 进阶
  - 实现进程白名单
  - 添加用户模式通信
  - 学习调试技巧

Week 3: 优化
  - 性能优化（Lookaside List）
  - 错误处理完善
  - 代码重构

Week 4: 项目
  - 开发完整的进程监控工具
  - 添加图形界面
  - 实现高级功能
```

**目标**：成为内核驱动开发专家

---

## 🔍 按功能查找

### 我想了解...

#### 基本概念
- **什么是进程创建回调？** → [README.md](README.md) § 技术要点
- **什么是 IRQL？** → [USAGE_EXAMPLES.md](USAGE_EXAMPLES.md) § 核心概念
- **什么是 PagedPool？** → [README.md](README.md) § 内存管理

#### 具体实现
- **如何注册回调？** → [ProcessNotify_Simple.c](ProcessNotify_Simple.c) L34
- **如何获取进程路径？** → [ProcessNotify.c](ProcessNotify.c) L170-L220
- **如何处理内存？** → [ProcessNotify.c](ProcessNotify.c) L225-L245
- **如何处理错误？** → [ProcessNotify.c](ProcessNotify.c) § 错误处理

#### 高级话题
- **如何优化性能？** → [USAGE_EXAMPLES.md](USAGE_EXAMPLES.md) § 性能优化
- **如何实现过滤？** → [USAGE_EXAMPLES.md](USAGE_EXAMPLES.md) § 示例2
- **如何用户通信？** → [USAGE_EXAMPLES.md](USAGE_EXAMPLES.md) § 示例4
- **如何调试崩溃？** → [BUILD_INSTRUCTIONS.md](BUILD_INSTRUCTIONS.md) § 故障排查

#### 构建和部署
- **如何编译？** → [BUILD_INSTRUCTIONS.md](BUILD_INSTRUCTIONS.md) § 构建方法
- **如何签名？** → [BUILD_INSTRUCTIONS.md](BUILD_INSTRUCTIONS.md) § 代码签名
- **如何安装？** → [QUICKSTART.md](QUICKSTART.md) § 步骤4
- **如何调试？** → [QUICKSTART.md](QUICKSTART.md) § 调试技巧

---

## 🆘 故障排查索引

### 编译问题
- **找不到 ntddk.h** → [BUILD_INSTRUCTIONS.md](BUILD_INSTRUCTIONS.md) § 故障排查
- **链接错误** → [BUILD_INSTRUCTIONS.md](BUILD_INSTRUCTIONS.md) § 编译错误
- **警告过多** → [ProcessNotify.h](ProcessNotify.h) § 调试宏

### 运行时问题
- **驱动加载失败** → [QUICKSTART.md](QUICKSTART.md) § Q1
- **看不到输出** → [QUICKSTART.md](QUICKSTART.md) § Q2
- **系统蓝屏** → [QUICKSTART.md](QUICKSTART.md) § Q4
- **内存泄漏** → [USAGE_EXAMPLES.md](USAGE_EXAMPLES.md) § 问题4

---

## 📊 文档统计

| 类型 | 数量 | 总行数 | 总字数 |
|------|------|--------|--------|
| 源代码 | 3 | ~550 | ~8K |
| 配置文件 | 4 | ~200 | ~1K |
| 文档 | 6 | ~2000 | ~30K |
| 脚本 | 2 | ~100 | ~1K |
| **总计** | **15** | **~2850** | **~40K** |

---

## 🎓 推荐阅读顺序

### 对于初学者

```mermaid
graph TD
    A[QUICKSTART.md] --> B[ProcessNotify_Simple.c]
    B --> C[安装测试]
    C --> D[README.md]
    D --> E[ProcessNotify.c]
```

1. **QUICKSTART.md** - 了解基本操作
2. **ProcessNotify_Simple.c** - 理解代码结构
3. **动手实践** - 编译、安装、测试
4. **README.md** - 深入技术原理
5. **ProcessNotify.c** - 学习完整实现

### 对于有经验的开发者

```mermaid
graph TD
    A[PROJECT_OVERVIEW.md] --> B[ProcessNotify.c]
    B --> C[BUILD_INSTRUCTIONS.md]
    C --> D[编译测试]
    D --> E[USAGE_EXAMPLES.md]
    E --> F[自定义开发]
```

1. **PROJECT_OVERVIEW.md** - 快速了解架构
2. **ProcessNotify.c** - 直接看完整实现
3. **BUILD_INSTRUCTIONS.md** - 配置开发环境
4. **实际操作** - 编译部署
5. **USAGE_EXAMPLES.md** - 参考高级用法
6. **自定义开发** - 实现特定需求

---

## 🔗 外部资源链接

### 工具下载
- [DebugView](https://live.sysinternals.com/DebugView.exe)
- [WinDbg Preview](https://www.microsoft.com/store/productId/9PGJGD53TN86)
- [Windows Driver Kit](https://docs.microsoft.com/windows-hardware/drivers/download-the-wdk)

### 官方文档
- [PsSetCreateProcessNotifyRoutine](https://docs.microsoft.com/windows-hardware/drivers/ddi/ntddk/nf-ntddk-pssetcreateprocessnotifyroutine)
- [ZwQueryInformationProcess](https://docs.microsoft.com/windows/win32/api/winternl/nf-winternl-ntqueryinformationprocess)
- [Driver Development Best Practices](https://docs.microsoft.com/windows-hardware/drivers/gettingstarted/)

### 社区资源
- [OSR Online](https://www.osronline.com/)
- [ReactOS Kernel Code](https://github.com/reactos/reactos)
- [Windows Internals Book](https://www.microsoftpressstore.com/store/windows-internals-part-1-9780735684188)

---

## 📝 文档版本

| 文档 | 版本 | 更新日期 |
|------|------|---------|
| 所有文档 | v1.0.0 | 2025-01-16 |

---

## ✨ 特别说明

### 文档特点

- ✅ **中文编写** - 适合中文开发者
- ✅ **详细注释** - 代码每行都有说明
- ✅ **实用示例** - 真实场景应用
- ✅ **循序渐进** - 从简单到复杂
- ✅ **完整覆盖** - 从编译到部署

### 使用建议

1. **不要跳过基础** - 即使有经验，也建议快速浏览 QUICKSTART.md
2. **动手实践** - 光看不练等于零，一定要自己编译运行
3. **理解原理** - 不要死记代码，理解为什么这样写
4. **遇到问题** - 先查文档，再查官方资料，最后提问
5. **安全第一** - 内核驱动有风险，测试要在虚拟机中进行

---

## 🎯 学习检查点

完成学习后，你应该能回答：

### 基础问题（必须掌握）
- [ ] 什么是进程创建回调？
- [ ] ZwQueryInformationProcess 如何使用？
- [ ] PagedPool 和 NonPagedPool 的区别？
- [ ] 如何正确释放内核内存？

### 进阶问题（深入理解）
- [ ] 为什么要两次调用 ZwQueryInformationProcess？
- [ ] IRQL 是什么？在什么级别可以调用什么API？
- [ ] NT路径和DOS路径的区别？
- [ ] 如何处理进程退出事件？

### 高级问题（专家水平）
- [ ] 如何优化内存分配性能？
- [ ] 如何实现与用户模式的通信？
- [ ] 如何防止驱动被恶意卸载？
- [ ] 如何处理进程句柄泄漏？

---

## 💬 反馈和改进

如果你发现：
- 📝 文档有错误或不清楚的地方
- 💡 有更好的实现方法
- 🐛 代码有bug
- ✨ 有功能建议

请随时反馈！

---

**祝学习愉快！🚀**

> "学习内核开发就像探索冰山下的世界，复杂但充满乐趣。"

---

**最后更新**: 2025-01-16  
**文档维护**: ProcessNotify Driver Project
