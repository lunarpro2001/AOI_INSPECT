# 本机接口和离线通信

## 启动

`AOIStudio.exe` 默认不创建控制管道，也不会主动连接网络或写入串口。`AOIStudio.exe --ipc` 启用图形界面与本机 IPC，`AOIStudio.exe --headless` 隐藏主窗口并启用同一套 IPC。两者都需要 Windows 桌面会话。每个会话仅运行一个提供此服务的实例。

管道 `\\.\pipe\AOIControlPipe` 拒绝远程客户端，管道和共享内存使用所有者访问控制。输入为 UTF-8，每行一个对象，长度小于 16384 字节。字段可放在最外层或 `params` 中。使用整数 `id`，命令名可用 `method` 或 `name`。接受整数、布尔值、字符串和 UTF-16 代理对的 JSON 转义，不支持批请求、任意嵌套对象或通用远程过程调用。

## 指令

| 命令 | 参数和行为 |
| --- | --- |
| `ping` | 检查窗口响应并返回窗口标题。轮询 `busy` 等待异步任务结束 |
| `open_model` | `machine` 为 1 至 20，`bot` 是布尔值。外部配方使用绝对 `path`，示例使用 `model`。存在未保存修改时先执行 `save_recipe` |
| `load_image` | `side` 推荐用 `Pad`、`PSR` 或 `ReInsp`。数字按图像侧顺序 0、1、2。`image_idx` 选中指定通道，仍然加载该面全部通道 |
| `trigger_insp` | 同样支持三个面名。按 GDD 的检测指令约定，数字 1 为 Pad、0 为 PSR、2 为 ReInsp。可指定 `image_idx` |
| `trigger_teach` | `open` 为 true 时创建示教窗口，为 false 时关闭。无头模式下窗口不可见 |
| `read_dlg_values` | 传入 `dlg` 和 `control`，读取一个指定控件。受当前模式显隐规则约束 |
| `write_dlg_value` | 额外传入 `value`。支持可编辑文本、复选框、单选按钮和下拉索引。不能通过此接口读取或设置登录密码 |
| `click_menu` | `cmd` 投递原型菜单或工具栏命令。需要交互式选文件、确认或硬件的命令应在可见界面中使用 |
| `save_recipe` | 保存沙盒副本，返回新 `.rcp` 的绝对路径 |
| `show_native` | `visible` 控制主窗口显隐 |
| `quit_engine` | 退出前尝试保存尚未保存的配方，若保存失败则拒绝退出 |

请求示例可参考源码中的 `tests/ipc_test.py`。下列每行都要单独发送。加载与检测返回后需轮询 `ping`，确认 `busy` 为 0，再发送依赖其结果的下一条命令。

```json
{"id":1,"method":"open_model","params":{"machine":3,"bot":false,"model":"MODEL-C03"}}
{"id":2,"method":"load_image","params":{"side":"Pad","image_idx":1}}
{"id":3,"method":"ping"}
{"id":4,"method":"trigger_insp","params":{"side":"Pad"}}
{"id":5,"method":"ping"}
```

返回值含 `id`、`ok`、`result` 或 `error`、`busy`、`defects`。异步请求的 `ok` 仅代表成功启动，最终判定应检查共享内存中的 `state`、`verdict` 和 `event`。不要仅凭数量为 0 判为合格。

## 共享内存

名称 `Local\AOIFrameSHM`，小端字节序，结构紧密排列，完整定义在 `src/ipc.c` 的 `Shared` 和 `SharedDefect`。映射开头为 0x414F4948，版本为 2。读取时先记下 `seq`，若为奇数则重试。复制后再读一次序号，两次相同且均为偶数才使用该快照。

| 字节偏移 | 字段 |
| --- | --- |
| 0 | magic、version、seq、pid，各 4 字节 |
| 16 | 主窗口句柄，8 字节 |
| 24 | ready、visible、工位、Bot 标识、busy，各 4 字节 |
| 44 | GDI、USER、进程句柄计数，各 4 字节 |
| 56 | 缺陷总数、状态 0 空闲或无结果、1 检测中、2 已有结果 |
| 64 | 是否有帧、宽、高、行跨度、帧序号 |
| 84 | 工作集及私有内存，两个 float，单位 MiB |
| 92 | UTF-8 型号路径 512 字节、窗口标题 256 字节、事件 256 字节、缺陷计数文本 64 字节 |
| 1180 | 块数、检测面、耗时毫秒、检测序号、通道、整条宽高、存入的缺陷数 |
| 1212 | 判定文字 8 字节和执行器名称 32 字节 |
| 1252 | 1024 个 52 字节记录，各有五个 int32 表示左上、右下坐标和通道，随后为 32 字节 UTF-8 标签 |
| 54500 | 当前通道从视口纵向起点取出的灰度数据，最多 8192 × 2048 字节 |

## 外设边界

TCP 配置在对话框 116，手动 Reconnect 后尝试连接 Handler、Buddy。对话框 134 查看记录。这里只实现文档公开命令的部分流程，采用自定义 CRLF 行协议。入站为十进制命令和可选整数参数，出站依次为命令、当前图像侧、缺陷数、块数、当前通道平均灰度，空格分隔。测试在回环地址验证分段输入的 14 能得到 36。原厂线协议帧、相机及运动控制不在此验证范围内。

对话框 262 的 `Save contents` 在 Sandbox 下保存 4 字节小端延时 `RS232.ini` 及 UTF-8 文本 `RS232.txt`、`RS232PAD.txt`、`RS232PSR.txt`。使用原型中标有 Commands on startup 的多行框 1695，1696 是一次性指令。端口默认 COM1，沿用系统端口配置。只有显式点击写入按钮才会写端口。未连接实物进行验证。

本地角色通过进程环境变量 `AOI_ADMIN_PASSWORD` 和 `AOI_SEM_PASSWORD` 启用。未设置时不接受对应登录。角色只用于离线会话显示，不能作为生产鉴权或设备联锁。

