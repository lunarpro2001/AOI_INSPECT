# AOI 离线示教与光学检测平台 — 通用设计文档（GDD）

> **文档版本**：v4.0-CleanRoom  
> **文档状态**：已核验洁净室全量基线（整合 `menu/toolbars/dialogs/strings.json`、`ko-KR` `.rdata` 审计、`gdb` 实测断点矩阵、全 10 页 `Control 179` + 13 高频子窗共 `2,241` 控件、82 菜单+33 工具栏行为矩阵、22+5 类配方二进制 Schema、`DLG 272` 精确着色/48+1 映射、`0x0F4B10`/`0x160FA0` 深化、TCP/RS-232 协议）  
> **界面语言基线**：以**原生已脱敏韩文（`ko-KR`）**作为主 UI 命名基线，正文技术说明保持中文；**诚实边界**：经二进制资源审计，基线可执行文件的全部 `RT_MENU`、`RT_STRING`（108）、`RT_TOOLBAR`（5）、`RT_DLGINIT`（9）及全部 `159` 个 `RT_DIALOG` 模板（含 90 个标记 `0x12` 的模板）原生均为英文 ASCII（`0` 个韩文字符）；真实原生韩文（**`419` 条**已脱敏）位于 `.rdata` 运行时表。因此文档对存在原生韩文的条目优先标注韩文并附英文 RC ID，其余 `.rc` 控件保留原生英文，**绝不编造虚假韩文翻译**（详见 **4.8** 与 **附录 D**）。  
> **脱敏声明**：本文档及配套 HTML 原型已完成全面脱敏处理，**不包含任何企业名称、商业品牌、商标型号、客户名称、产品料号、个人姓名或真实本地路径**；所有机台、配方、图像、底层符号与版权文案均使用中性通用代号替代。  
> **范围说明**：本版文档完整固化现有应用的功能逻辑、界面结构、数据格式、核心算法伪代码与检测管线，作为后续评审、白盒重构与验收依据。

---

## 文档目录（TOC）

- [一、产品概述与业务定位](#一产品概述与业务定位)
- [二、系统总体架构](#二系统总体架构)
- [三、核心业务流程与状态机](#三核心业务流程与状态机)
- [四、界面结构与 1:1 交互规范](#四界面结构与-11-交互规范)
  - [4.2 完整菜单树（7 大顶层菜单 / 82 叶命令）](#42-完整菜单树7-大顶层菜单3-个子菜单82-个叶命令项15-条分隔符)
  - [4.3 全量 5 套工具栏资源](#43-全量-5-套工具栏资源与主工具栏按钮清单)
  - [4.6 核心对话框逐页规格（重点 27 页）](#46-核心对话框逐页规格重点-27-页)（含 `Teach 111` / `Control 179` / `Thread 292` / `Defect 173`）
  - [4.7 全量 159 个对话框功能域分类汇总](#47-全量-159-个对话框功能域分类汇总严格互斥完备合计--159)
  - [4.8 原生 `ko-KR` 语言基线审计](#48-原生-ko-kr-语言基线审计与命名约定)
- [五、数据目录与配方文件格式规范](#五数据目录与配方文件格式规范)
- [六、多通道几何拼接与坐标体系](#六多通道几何拼接与坐标体系)
- [七、检测引擎与掩膜子系统设计](#七检测引擎与掩膜子系统设计)
- [八、线程模型、通信协议与运行约束](#八线程模型通信协议与运行约束)
- [九、已知边界、风险与非功能需求](#九已知边界风险与非功能需求)
  - [9.2 已知原版缺陷与净室还原边界总表](#92-已知原版缺陷与净室还原边界总表)
- [十、核心算法与处理管线伪代码（脱敏白盒规格）](#十核心算法与处理管线伪代码脱敏白盒规格)
  - [10.1 多通道条带加载、底→顶行翻转、瓦片分块、拼接与视口裁剪贴图](#101-多通道条带加载底顶行翻转瓦片分块拼接与视口裁剪贴图)
  - [10.2 `.avd` 九块 RLE 掩膜编解码器（Encode & Decode）](#102-avd-九块-rle-掩膜编解码器encode--decode)
  - [10.3 二进制与文本配方解析器全集（22 类文件）](#103-二进制与文本配方解析器全集22-类文件)
  - [10.4 直方图、水平剖面、奇偶列均值、参考灰度与基础算子库](#104-直方图水平剖面奇偶列均值参考灰度与基础算子库)
  - [10.5 完整 Pad / PSR / ReInsp / Open 检测管线与 14 级缺陷优先级归并](#105-完整-pad--psr--reinsp--open-检测管线与-14-级缺陷优先级归并)
  - [10.6 Teach Mode（DLG 111）完整状态机、20 模式显隐表与编辑/保存分发](#106-teach-modedlg-111完整状态机20-模式显隐表与编辑保存分发)
  - [10.7 多线程调度、IPC 共享内存/管道协议与容错保护状态机](#107-多线程调度ipc-共享内存管道协议与容错保护状态机)
- [附录 A：术语表](#附录-a术语表)
- [附录 B：脱敏替换映射声明](#附录-b脱敏替换映射声明)
- [十一、`Teach status (DLG 272)` 与 `Teach (DLG 111)` 闭环规范及断点实测](#十一teach-status-dlg-272-与-teach-dlg-111-闭环规范及断点实测)
- [十二、配方与配置二进制结构全量 Schema（含 5 个新发现扩展名）](#十二配方与配置二进制结构全量-schema含-5-个新发现扩展名)
- [十三、核心检测管线深化（`0x0F4B10` / `0x160FA0`）、TCP/RS-232 通信与工具协议](#十三核心检测管线深化0x0f4b10--0x160fa0tcprs-232-通信与工具协议)
- [附录 C：全量 159 个对话框精确索引清单（已脱敏）](#附录-c全量-159-个对话框精确索引清单已脱敏)
- [附录 D：原生韩文（`ko-KR`）界面与运行时字符串对照表（已脱敏）](#附录-d原生韩文ko-kr界面与运行时字符串对照表已脱敏)
- [附录 E：`Control window (DLG 179)` 全 10 子页与 13 高频子对话框全量控件清单](#附录-econtrol-window-dlg-179-全-10-子页与-13-高频子对话框全量控件清单)
- [附录 F：全量 `82` 菜单项 + `33` 工具栏按钮 + 附加命令处理器净室行为矩阵](#附录-f全量-82-菜单项--33-工具栏按钮--附加命令处理器净室行为矩阵)

---

## 一、产品概述与业务定位

### 1.1 系统定位
**AOI 离线示教与检测平台（AOI Inspection Studio，简称 AOI-Teach）** 是一套面向高密度基板 / PCB 光学自动检测（AOI）产线的桌面端工程软件。软件支持两大核心场景：
1. **产线在线模式（参考接口）**：对接多通道高速线阵相机采集与运动控制，执行周期性连续检测、不良图像复核与上位机结果回传。
2. **离线示教与参数整定模式（核心范围）**：在无相机硬件条件下加载已采集的多通道 8 位灰度条带图像，完成配方编辑、几何标定、区域掩膜（Mask）示教、公差整定与 NG/OK 模拟复判，生成的配方目录可直接回导入产线机台使用。

### 1.2 光学模式与工位模型
系统通过 **模式配置 + 工位编号 + 面别** 三维定位当前作业环境：

| 维度 | 取值范围 | 说明 |
|---|---|---|
| **光学模式（`.set`）** | `Mode-A（标准）` / `Mode-B（高度融合）` / `Mode-C（高分辨率 2μm）` | 启动时按需加载对应光学配置，定义像素分辨率与成像参数 |
| **工位编号** | `M1` – `M20`（目录 `ST01` – `ST20`） | 共 20 个可选检测工位，对应独立配方与图像子目录 |
| **板面面别** | `Top`（正面） / `Bot`（反面） | 与工位组合决定加载正面或反面配方分支 |
| **检测侧（Image Side）** | `Pad side`（焊盘面）/ `PSR side`（防焊层）/ `ReInsp side`（复检面） | 决定加载的图像后缀与通道视图标签前缀（`TG` / `TP` / `TR`） |

---

## 二、系统总体架构

系统采用经典的“原生桌面窗口 + 图像缓冲抽象 + 二维基础算子库 + 配方持久化”分层架构：

```mermaid
flowchart TD
    UI["交互与可视化层\n主窗口三栏视图 / 5 套工具栏 / 159 个功能对话框 / REJECT VIEWER / HISTOGRAM"]
    GEO["配方与多通道几何层\n.rcp / .sin / .ipd / .vsd / .histo / .avd / 14 项定长二进制参数与 ASCII 扩展"]
    BUF["图像缓冲与解码层\n多通道 8-bit 灰度条带流 (8192x2048 分片) / 魔数嗅探编解码"]
    ALGO["检测与掩膜核心层\n对位校正 / 线宽测量 / 区域掩膜 RLE 检索 / 缺陷合并去重"]
    PRIM["基础算子与压缩层\n7 项二维滤波·旋转·形态学原语 / 1 项清零原语 / 通用 zlib 压缩"]
    IO["外部接口层\nTCP 上位机通信 / 串口照明控制 / 采集硬件抽象 / 本地文件系统"]

    UI --> GEO
    UI --> BUF
    UI --> ALGO
    ALGO --> GEO
    ALGO --> BUF
    ALGO --> PRIM
    GEO --> PRIM
    UI --> IO
    ALGO --> IO
```

### 2.1 核心依赖边界（静态导入审计）
经过完整导入表核查，核心业务并非闭源黑盒视觉套件，外部依赖边界极度收敛：
- **基础图像处理原语（7 项）**：中值滤波、中心旋转、通用腐蚀/膨胀、3×3 腐蚀/膨胀、区域常量填充（全部为 8 位单通道灰度 `8u_C1`）。
- **基础内存原语（1 项）**：字节块清零。
- **数据压缩（2 项）**：通用无损 `compress` / `uncompress`。
- **硬件采集抽象层**：仅负责线阵相机抓图与缓冲区句柄封装，不承担缺陷判定逻辑。离线模式下若采集层为空桩，需通过标准 8 位灰度图像解码器补充加载/保存能力。

---

## 三、核心业务流程与状态机

### 3.1 标准离线操作时序

```mermaid
sequenceDiagram
    actor User as 工艺工程师
    participant App as 主窗口界面
    participant Sel as 工位与侧别对话框
    participant Store as 配方与图像存储
    participant Engine as 检测与掩膜引擎

    User->>App: 启动并选择光学模式 (Mode-A / B / C)
    User->>App: 点击 File > Open 或工具栏 Open
    App->>Sel: 弹出工位选择器 (ID 150: M1-M20, Top/Bot)
    User->>Sel: 选择工位与面别并确认 OK
    App->>Store: 从 Workspace/Data/STxx/ 浏览并打开 MODEL.rcp
    App->>App: 保持三栏空视图 (TG-0 | TG-1 | 2) + 显示校准竖线与 .histo 初值
    User->>App: 点击 Load Image / Load A Image
    App->>Sel: 弹出 Select image side (ID 227: Pad / PSR / ReInsp)
    User->>Sel: 选择侧别并确认 OK
    App->>Store: 从 Workspace/Image/STxx/MODEL/ 并发加载所有通道切片
    App->>App: 并排刷新三栏视图 (TG-0/1/2 或 TP-0/1/2 或 TR-0/1/2) 及直方图统计
    opt 区域示教
        User->>App: 点击 Teach Image (CMD 32913 / 32944)
        App->>Engine: 打开 Teach window (ID 111) 编辑 Surface/Edge/Mask/CAM data
        User->>App: 保存到沙盒配方副本
    end
    opt 离线复检
        User->>App: 点击 Pad Insp / PSR Insp / Re Insp
        App->>Engine: 执行对位、掩膜筛选、公差判定与缺陷去重
        Engine-->>App: 返回 Defects 计数、Blocks 计数、外扩矩形列表与耗时
        App->>App: 填充右上 REJECT VIEWER (5x5 网格) 与坐标跳转
    end
```

### 3.2 主窗口视图状态机

```mermaid
stateDiagram-v2
    [*] --> EmptyNoModel: 启动完成
    EmptyNoModel --> ModelOpenedEmptyPanes: 打开 .rcp 配方 (显示 TG-0/TG-1/2 空栏 + 校准线)
    ModelOpenedEmptyPanes --> PadLoaded: Select image side -> Pad side (TG-*)
    ModelOpenedEmptyPanes --> PsrLoaded: Select image side -> PSR side (TP-*)
    ModelOpenedEmptyPanes --> ReInspLoaded: Select image side -> ReInsp side (TR-*)
    PadLoaded --> PsrLoaded: 切换 PSR side
    PadLoaded --> ReInspLoaded: 切换 ReInsp side
    PsrLoaded --> PadLoaded: 切换 Pad side
    PadLoaded --> Teaching: 打开 Teach window (111)
    Teaching --> PadLoaded: 保存/退出示教
    PadLoaded --> Inspecting: 触发 Pad/PSR/Re Insp
    PsrLoaded --> Inspecting: 触发 PSR Insp
    Inspecting --> PadLoaded: 回填 REJECT VIEWER 缺陷缩略图
```

> **交互原则（严格遵循原版习惯）**：  
> 打开配方后**不得弹出阻塞式中心引导卡片**，直接呈现空三栏黑底画布与校准竖线；点击 `Load Image` / `Load A Image` 时弹出 `Select image side`（ID `227`）三选一单选框，确认后同时加载该侧别的全部通道并排对齐显示（顶对齐，可见顶部定位孔与首批单元）。

---

## 四、界面结构与 1:1 交互规范

### 4.1 主窗口整体布局
主窗口采用经典浅灰（`#F0F0F0`）立体凸凹边框桌面风格，固定为三段水平结构：

```
+------------------------------------------------------------------------------+
| 标题栏: AOI Inspection Studio 300 frame C0 PC0 - <path>\MODEL.rcp  [_][□][X] |
+------------------------------------------------------------------------------+
| 菜单栏: File(F)  View(V)  Teach(T)  VS(S)  TCP  Administration  Help(H)      |
+------------------------------------------------------------------------------+
| 工具栏: [TB-190 示教与文件组 (20 按钮/6 分隔)] | [TB-193 联机与运行组 (13 按钮/3 分隔)] |
+--------------------------------------------------+---------------------------+
| 坐标栏: x=0000, y=0000, GV=000 1X  [Copy][Paste] | Defects: 0  REJECT VIEWER |
+----------------+----------------+----------------+ +----+----+----+----+---+ |
|                |                |                | |    |    |    |    |   | |
|     [TG-0]     |     [TG-1]     |       [2]      | |    | 5x5 蓝框网格    | |
|                |                |                | |    |    |    |    |   | |
|  通道 0 灰度图 |  通道 1 灰度图 |  通道 2 / 空   | +-------------------------+ |
|  蓝左/青右竖线 |  蓝右/黄右竖线 |                |         HISTOGRAM         |
|                |                |                | [Histogram 曲线区]        |
|                |                |                | [Profile 剖面曲线区]      |
|                |                |                | Refence GV / PSR Refence  |
|                |                |                | Upper / Offset / Lower    |
|                |                |                | Average GV / Odd-Even Avg |
+----------------+----------------+----------------+---------------------------+
```

- **左侧图像工作区**（约占宽 `68%–72%`）：顶部为 24px 坐标与剪贴板栏（对应模板 `105`），下方均分为 **3 个等宽垂直通道栏**（每栏宽 `= canvas_w / 3`），黑底渲染，顶部对齐。
- **右侧常驻监控列**（固定宽约 `320–360px`）：上半部 `REJECT VIEWER`（5×5 蓝线缩略图矩阵，对应模板 `109`），下半部 `HISTOGRAM`（直方图、水平剖面与亮度控制表，对应模板 `236`）。

### 4.2 完整菜单树（7 大顶层菜单，3 个子菜单，82 个叶命令项，15 条分隔符）

| 顶层菜单 | 叶项数 / 分隔符 | 全部菜单项（含精确命令 ID 与目标对话框映射） |
|---|---:|---|
| **`File(&F)`** | `26` / `5` | **`새로만들기(&N)`** (`&New`, `Ctrl+N`, `57600`) · **`열기(&O)`** (`&Open`, `Ctrl+O`, `57601`→ID `150`) · **`저장하기(&S)`** (`Save all`, `Ctrl+S`, `57603`) · 子菜单 **`Save`**（`&Teach data` `32771` / `&Option` `32773` / `&Tolerance` `32774` / `&Parameter` `32775`）· **`다른이름으로 저장하기(&A)`** (`Save &as`, `57604`) · *(分隔)* · **`윈도우위치 저장`** (`Set &window positions`, `32872`) · *(分隔)* · 子菜单 **`Save default parameter and tolerances`**（`Normal` `32947` / `LCD` `32948` / `HP` `32949` / `Flux` `32950` / `CSP` `32974` / `BGA` `32975`）· 子菜单 **`Load default parameter and tolerances`**（`Normal` `32951` / `LCD` `32952` / `HP` `32953` / `Flux` `32954` / `CSP` `32976` / `BGA` `32977`）· *(分隔)* · `Print(&P)...` (`Ctrl+P`, `57607`) · `Print preview(&V)` (`57609`) · `Print setup(&R)...` (`57606`) · *(分隔)* · `Recent model` (`57616`，MRU 槽位扩展范围 `57616–57631`) · *(分隔)* · `Exit(&X)` (`57665`) |
| **`View(&V)`** | `17` / `2` | `&History` (`32782`→ID `107`) · `&Message box` (`32784`→ID `106`) · `SPC` (`32938`→ID `216`) · `Histogram viewer` (`32962`→面板 `236`) · `RS-232 Comm dlg` (`32967`→ID `262`) · `Teach status dlg` (`32970`→ID `272`) · `Inspection area viewer` (`32971`→ID `275`) · `Control window` (`32871`→ID `179`) · `Thread setting` (`32999`→ID `292`) · `Illumination Calibration` (`33002`→ID `296`) · `View Gray Value` (`33016`) · `Image Processing Dlg` (`33017`→ID `360`) · *(分隔)* · `T&CP log` (`32785`→ID `134`) · `Parameter sync.` (`32963`→ID `243`) · `System info dlg` (`33003`→ID `255`) · *(分隔)* · `Defect priority` (`32816`→ID `173`) · `TCP connect window` (`33000`→ID `116`) |
| **`Teach(&T)`** | `15` / `6` | `Teach &image` (`32944`→ID `111`) · *(分隔)* · `&Unit pitch` (`32797`→ID `147`) · `Strip position` (`32945`→ID `154`) · `Strip &information` (`32787`→ID `146`) · `Image guide` (`32840`→ID `178`) · *(分隔)* · `Save &image` (`32788`) · `Save image &as` (`32789`) · `Load image` (`32796`→ID `227`) · `Save ROI` (`33011`) · `Save ROI_X` (`33012`) · *(分隔)* · `Clear image window` (`32956`) · *(分隔)* · `Snap and Save(PAD)` (`32993`) · `Snap and Save(PSR)` (`32995`) · *(分隔)* · `Snap One Image` (`32996`) · *(分隔)* · `&Mask Modifier` (`33010`→ID `334`) |
| **`VS(&S)`** | `5` / `2` | **`동일점(IP) 설정`** (`IP Setting`, `32874`→ID `150`) · **`VS 기준 설정`** (`Set Origin Point`, `32818`→ID `175`) · *(分隔)* · `IP Setting - Convert` (`33004`) · `Set Unit Origin` (`33018`→ID `372`) · *(分隔)* · `IP Setting - Cam Image` (`33022`) |
| **`TCP`** | `1` / `0` | **`TCP 통신 다시 연결`** (`Reconnect`, `32801`) |
| **`Administration`** | `4` / `0` | `Log in` (`32965`→ID `327`) · `Log out` (`32966`) · `SEM Log In` (`33007`) · `SEM Log Out` (`33008`) |
| **`Help(&H)`** | `14` / `0` | `About AOI Inspection Studio(&A)...` (`57664`→ID `100`，已脱敏) · `Splash window` (`32937`) · `Snap` (`32941`) · `X1` (`32955`) · `Validate strip data` (`32957`) · `Save VS data` (`32958`) · `Find edges` (`32969`) · `DUAL` (`32978`) · `P1` (`32979`) · `P2` (`32980`) · `Start live` (`32981`) · `End live` (`32982`) · `Send Result to Handler` (`33019`，原资源拼写 `Send Reuslt to Handler`) · `TEST` (`33025`) |

> 菜单资源主 ID 为 `128`，共 `7` 个顶层弹出菜单、`3` 个二级子菜单、`82` 个唯一叶命令 ID（`0` 重复）与 `15` 条分隔符。  
> **语言来源说明**：以上加粗的 8 项韩文文案直接取自基线程序 `.rdata` 原生韩文运行表；其余菜单项在原始 `RT_MENU`（`lang=0x09`）中均为英文 ASCII，按真实基线保留英文标签（不编造韩文）。全量 `82` 项菜单与 `33` 项工具栏的前置条件、精确动作、读写文件与异常行为矩阵见 **附录 F**。

### 4.3 全量 5 套工具栏资源与主工具栏按钮清单

#### 4.3.1 全部 5 套工具栏汇总（均使用 `30×30 px` 图标图块）

| 工具栏 ID | 按钮数 | 分隔符数 | 总项数 | 图带尺寸 | 精确序列（`0` 表示分隔符） | 用途 |
|---|---:|---:|---:|---:|---|---|
| **`TB-128`** | `3` | `0` | `3` | `90×30` | `[57600, 57601, 57603]` | 精简文件栏（新建/打开/保存） |
| **`TB-190`** | `20` | `6` | `26` | `600×30` | `[57600, 57601, 57603, 0, 32913, 0, 32915, 32918, 32917, 32916, 0, 32968, 32909, 0, 32912, 32914, 33005, 33006, 32933, 32943, 32991, 0, 32961, 0, 32964, 33010]` | 主工具栏（含掩膜修改按钮） |
| **`TB-193`** | `13` | `3` | `16` | `390×30` | `[32928, 32929, 0, 32930, 32942, 32987, 32996, 0, 32931, 32932, 0, 32959, 32972, 32973, 32983, 32984]` | 副工具栏（通信、抓拍与运行控制） |
| **`TB-194`** | `19` | `6` | `25` | `570×30` | 同 `TB-190`，去除末尾 `33010`（`Mask MDF`） | 主工具栏变体（无掩膜修改入口） |
| **`TB-195`** | `13` | `4` | `17` | `390×30` | `[32928, 0, 32929, 0, 32930, 32942, 32987, 32996, 0, 32931, 32932, 0, 32959, 32972, 32973, 32983, 32984]` | 副工具栏变体（`32928` 与 `32929` 间多 1 分隔符） |

> 主窗口并排显示 **`TB-190`（20 按钮 + 6 分隔符）+ `TB-193`（13 按钮 + 3 分隔符）**，合计 **`33` 个有效按钮**。

#### 4.3.2 主工具栏 `TB-190` 逐项清单（20 按钮，6 分隔符）

| 序号 | 命令 ID | 按钮标签 | `strings.json` 提示文案 | 分组 | 主要职责 |
|---:|---:|---|---|---|---|
| 1 | `57600` | `New` | `New file` | 文件 | 新建空工程 |
| 2 | `57601` | `Open` | `Open` | 文件 | 选择工位/面别（ID `150`）并打开 `.rcp` 配方 |
| 3 | `57603` | `Save` | `Save` | 文件 | 保存当前配方全部变更（沙盒受控） |
| — | `0` | *分隔符 1* | — | — | — |
| 4 | `32913` | `Teach Image` | `Teach image` | 示教 | 打开主示教窗口（ID `111`） |
| — | `0` | *分隔符 2* | — | — | — |
| 5 | `32915` | `Strip Info` | `Strip information` | 布局 | 打开条带/单元行列信息（ID `146`） |
| 6 | `32918` | `Unit Pitch` | `Unit pitch` | 布局 | 单元节距示教（ID `147`） |
| 7 | `32917` | `Strip Pos` | `Strip position` | 布局 | 条带位置示教（ID `154`） |
| 8 | `32916` | `Img Guide` | `Image guide` | 布局 | 子图像左右引导边界表（ID `178`） |
| — | `0` | *分隔符 3* | — | — | — |
| 9 | `32968` | `Load A Image` | `Load A Image` | 载图 | 弹出 `Select image side` (ID `227`) 并载入全通道图像 |
| 10 | `32909` | `Load Image` | `Load teach image` | 载图 | 弹出 `Select image side` (ID `227`) 载入指定侧别图像 |
| — | `0` | *分隔符 4* | — | — | — |
| 11 | `32912` | `Save Image` | `Save teach image` | 存图 | 保存当前视图为灰度图 |
| 12 | `32914` | `Save As` | `Save image as` | 存图 | 另存灰度图 |
| 13 | `33005` | `Save RAR` | `Save Rar image` | 归档 | 导出压缩图像/报告归档 |
| 14 | `33006` | `Load RAR` | `Load Rar image` | 归档 | 加载归档图像/缺陷报告 |
| 15 | `32933` | `Pad Insp` | `Test inspection` | 检测 | 触发焊盘面（Pad）检测 |
| 16 | `32943` | `PSR Insp` | `Test PSR inspection` | 检测 | 触发防焊面（PSR）检测 |
| 17 | `32991` | `Re Insp` | `Test Open inspection` | 检测 | 触发开路/复检面（ReInsp）检测 |
| — | `0` | *分隔符 5* | — | — | — |
| 18 | `32961` | `Copy Image` | `CopyImage` | 工具 | 复制当前图像/ROI 信息 |
| — | `0` | *分隔符 6* | — | — | — |
| 19 | `32964` | `Data Conv` | `Data Convert` | 转换 | 打开检测数据转换器（ID `143`） |
| 20 | `33010` | `Mask MDF` | *(无字符串表条目，沿用菜单 `&Mask Modifier`)* | 掩膜 | 打开掩膜修改器（ID `334`） |

#### 4.3.3 副工具栏 `TB-193` 逐项清单（13 按钮，3 分隔符）

| 序号 | 命令 ID | 按钮标签 | `strings.json` 提示文案 | 分组 | 主要职责 |
|---:|---:|---|---|---|---|
| 1 | `32928` | `TCP Log` | `TCP log dialog` | 通信 | 打开 TCP 日志窗口（ID `134`） |
| 2 | `32929` | `Msg Dlg` | `Message dialog` | 消息 | 打开拒绝信息框（ID `106`） |
| — | `0` | *分隔符 1* | — | — | — |
| 3 | `32930` | `Snap Image` | `Snap image` | 抓拍 | 抓拍 Pad 图像 |
| 4 | `32942` | `Snap PSR` | `Snap PSR image` | 抓拍 | 抓拍 PSR 图像 |
| 5 | `32987` | `Snap Open` | `Snap Open image` | 抓拍 | 抓拍开路/复检图像 |
| 6 | `32996` | `Snap One` | `Snap One image` | 抓拍 | 单帧抓拍 |
| — | `0` | *分隔符 2* | — | — | — |
| 7 | `32931` | `Auto Run` | `Auto run` | 运行 | 启动自动连续检测 |
| 8 | `32932` | `Auto Stop` | `Stop auto run` | 运行 | 停止自动连续检测 |
| — | `0` | *分隔符 3* | — | — | — |
| 9 | `32959` | `One Cycle` | `OneCycle` | 调试 | 执行单周期检测 |
| 10 | `32972` | `T UI` | `TUI` | 布局 | 窗口重排至示教模式 |
| 11 | `32973` | `R UI` | `Inspection Item` | 布局 | 窗口重排至运行监控模式 |
| 12 | `32983` | `Auto Foc` | `Auto Focus` | 硬件 | 启动自动对焦 |
| 13 | `32984` | `Cal Illum` | `Auto Illumination` | 硬件 | 打开自动照明校准（ID `296`） |

#### 4.3.4 附加命令与状态字符串资源（来自 `strings.json`，非菜单/工具栏直出）

| 资源 ID / 范围 | 脱敏语义与说明 |
|---|---|
| `104` / `105` | `Initialization failure of TCP socket`（已脱敏）/ `Communication data receive` |
| `57344` / `57345` | 应用短标题（脱敏为 `AOI Inspection Studio`）/ 状态栏默认就绪文本 `Ready` |
| `32927` | `Control dialog`（独立控制对话框快捷键命令，等价打开 ID `179`） |
| `32934` / `57645` / `57654` | 过孔/独立触发框上下文菜单：`ID_PU_VH_DRAW_TRIGGERBOX` / `ID_PU_VH_SELECT_TRIGGERBOX` / `Set individual trigger box` |
| `57602` / `57605` | `Close opened file` / `Save print setup` |
| `57610–57615` | 画布右键编辑模式：`select` / `change direction` / `set on/off` / `modify` / `draw` / `irregular mask check` |
| `57616–57631` | 最近打开模型槽位 `MRU_FILE1..16`（共 16 个） |
| `57632–57637` / `57640–57644` | 标准编辑命令：`CLEAR` / `CLEAR_ALL` / `COPY` / `CUT` / `FIND` / `PASTE` / `REPEAT` / `REPLACE` / `SELECT_ALL` / `UNDO` / `REDO` |
| `57638` / `57639` / `57646` / `57647` | 示教上下文命令：`Select pattern trigger pair` / `Check strip level fence` / `Set origin mode` / `Set fiducial mark mode` |
| `57653` / `57680` / `57681` | 窗格分割与切换：`SPLIT` / `NEXT_PANE` / `PREV_PANE` |
| `59136–59141` | 状态栏键盘指示灯：`EXT` / `CAP` / `NUM` / `SCRL` / `OVR` / `REC` |
| `59392` / `59393` | 界面可见性开关：`VIEW_TOOLBAR` / `VIEW_STATUS_BAR` |
| `61184–61190`, `61202–61203`, `61445` | 窗口系统命令（缩放/移动/最小化/最大化/还原/关闭/任务列表/预览关闭） |
| `61446` | `ID_TCP_RECEIVE`（内部 TCP 接收消息触发 ID） |

### 4.4 三栏通道视图规范
- **通道标签（右上角浅黄矩形角标 `#FFFFA8` + 黑边黑字）**：
  - 未载入或 `Pad side`：`TG-0`、`TG-1`、`2`（3 通道机型显示 `TG-2`）
  - `PSR side`：`TP-0`、`TP-1`、`2`（3 通道机型显示 `TP-2`）
  - `ReInsp side`：`TR-0`、`TR-1`、`2`（3 通道机型显示 `TR-2`）
- **校准竖线颜色规范（基于实机采样）**：
  - **通道 0**：左边框青色线（`#00EEEE`），内部左边缘（对应 `.sin` 的 `orig_x0`）蓝色竖线（`#0044FF`），右边框青色竖线。
  - **末有效通道（2 通道机型为通道 1）**：内部右边缘（靠近板边）蓝色竖线，右边框黄色竖线（`#FFEE30`）。
  - **3 通道机型的中间通道**：右边框青色竖线。
- **顶部信息栏**：左对齐 `x = 0000, y = 0000, GV = 000  1X`（实时随鼠标移动拾取当前栏像素坐标与灰度值），右侧紧接 `Copy`、`Paste` 两个立体按钮。

### 4.5 右侧 `REJECT VIEWER` 与 `HISTOGRAM` 规范
- **`REJECT VIEWER`（模板 `109`）**：
  - 顶部栏：`Defects : N` 只读输入框 + 居中斜体标题 `REJECT VIEWER` + 右侧页码微调框（`0` + 上下箭头）。
  - 内容区：**5 列 × 5 行（每页 25 格）**，黑底、`#0000FF` 蓝色网格线；检出后填充不良局部截图，点击任意格子可定位回主视图对应缺陷框。
- **`HISTOGRAM`（模板 `236`）**：
  - 居中标题 `HISTOGRAM`。
  - **Histogram 图表**：白底灰框，纵轴频次、横轴 `0–255` 灰度级；四分竖线 + 中央洋红竖线（`Refence GV`）+ 左右黄色竖线（阈值参考标记，约 `22%` 与 `78%` 处）+ 红色边界线。
  - **Profile 图表**：空载白底、载图深蓝填充剖面带，水平洋红线（`Refence GV`）+ 黄色上下限线（`Upper` / `Lower`）+ 红色底边线（`0`）。
  - **底部参数两列对齐表**（保留原界面拼写 `Refence GV`）：
    - `Refence GV`（默认 `128`，带微调） | `PSR Refence GV`（默认 `0`，带微调）
    - `[v] Upper threshold`（默认 `255`） | `Offset`（来自 `.histo`，示例 `78`）
    - `[v] Lower threshold`（默认 `60`） | `Average`（空载 `0`）`GV`
    - `Left odd avg` / `Left even avg` | `Right odd avg` / `Right even avg`（载图后更新为实际通道奇偶像素均值，如边缘白区 `254`）

### 4.6 核心对话框逐页规格（重点 27 页）

| ID | 标题 | DLU 尺寸 | 控件(总/可见) | 核心结构与职责 |
|---:|---|---:|---:|---|
| `150` | `Vision PC Selector` | `137×140` | `26/26` | `Select Machine`（`M1–M20` 4×5 单选）+ `Select Side`（`Top`/`Bot`）+ `OK`/`Cancel` |
| `227` | `Select image side` | `187×74` | `5/5` | 3 个水平单选（`P&ad side` / `P&SR side` / `ReInsp side`）+ `OK`/`Cancel` |
| `111` | `Teach window` | `640×513` | `195/179` | 详见下方 **4.6.1 `Teach window (111)` 全量分区规格**（含 `Mask mode`、`CAM data` 与模式重叠控件） |
| `179` | `Control window` | `415×479` | `3/2` | 主选项卡容器（Tab `1174`）承载 10 个子页，详见下方 **4.6.2 `Control window (179)` 精确选项卡映射表** |
| `292` | `Thread setting window` | `128×321` | `63/63` | 对应 `.ThreadSetting`（`80 B = 20×i32`），运行时重命名 `ITEM0..8`/`0..10` 为检测子模块，详见 **4.6.3** |
| `275` | `Inspection area viewer` | `360×362` | `4/3` | `Pad image` / `PSR image` 切换 + `Display parameters` 开关 + **17 项独立区域图例**（`LPR`, `PSR mask`, `PSR mask II`, `PSR ptn mask`, `PSR ptn maskII`, `Ext1`–`Ext12`）；注：该 17 项为检出区域层，区别于 `.avd` 文件的 9 个顶层 `CODE 0x0A` 通道块 |
| `272` | `Teach status` | `184×298` | `53/53` | 顶部 `Converted` 状态 + 三列示教完成度清单：`Pad` 20 项（含 `Punch`）、`PSR` 19 项（无 `Punch`）、`ReInsp` 9 项（`StripPos, Block Pitch, Unit Pos, Surface, Edge Line, Fence, T.target, IP Setting, Set Orign`；资源原拼写 `Set Orign`） |
| `181` | `Jog dlg` | `142×300` | `2/0` | 平台运动微调窗口（模板内按钮隐藏，运行时自绘/扩展） |
| `146` | `Strip information` | `178×377` | `83/83` | 条带块数/节距、单元行列/节距与最多 12 张子图像（`Image 0–11`）各自 Row/Col 分配 |
| `147` | `Unit pitch teach` | `429×374` | `1/1` | 交互式单元节距拉框示教 |
| `154` | `Strip position teach` | `429×374` | `1/1` | 交互式条带定位边示教 |
| `175` | `Set strip origin` | `429×374` | `1/1` | 交互式条带原点标定 |
| `372` | `Unit Origin teach` | `429×374` | `1/1` | 交互式单元原点标定 |
| `178` | `Image guide data dialog` | `187×237` | `39/39` | `Sub-Image 0–11` 的 `Left` / `Right` 像素边界编辑表 |
| `296` | `Illumination Calibration Setting` | `390×453` | `39/39` | 上部亮度图；下部 `Pad` / `PSR` 各 5 阶（`Stage 1–5`）数值、`Bright Pxl` 开关与 `Reset` |
| `334` | `Mask Modifier` | `166×75` | `11/11` | `Bright Mask` / `Dark Mask` 下拉 + `Draw` / `Modify` + `Paint Hole`（`Laser Viahole` / `ViaHole`） |
| `360` | `Image Processing Dlg` | `128×152` | `10/10` | `Shift` / `Mirror` / `Flip` / `Median` / `Rotation` 预处理工具 |
| `143` | `Inspection data converter` | `640×512` | `154/100` | `Load S image`/`Load D image`/`Load S - D Image`、`Convert insp data`、`Pad`/`PSR`/`ReInsp` 各 `Img 0–11` 勾选、`TabPad`、`CROSS TYPE`、`Erosion`/`Dilation`、`Reference Pos '1'`、`Convert image only` |
| `173` | `Defect priority window` | `230×190` | `46/46` | 14 级缺陷优先级与代码对照表（`1/a`–`14/n`），详见 **4.6.4** |
| `116` | `TCP connect data` | `186×199` | `31/31` | `PCs for this cam`、`Cam ID`、`PC ID`、`Handler IP/Port`、`Use 4 cameras`、`Buddy IP/Port`、`Auto close` |
| `134` | `TCP log dialog` | `215×259` | `6/6` | 接收消息日志、`Enabled` 开关、`Check network`、`Clear`、`Close` |
| `262` | `RS-232 Comm window` | `243×322` | `15/15` | `Commands on snap image`（`Pad imaging` / `PSR imaging`）、`Commands on startup`、`Save contents`、`Write contents to port`、`Command :` / `Write`、`Command delay` |
| `243` | `Parameter sync. window` | `219×76` | `5/5` | `Path of buddy` 输入框（脱敏示例 `\\ST01\Workspace\Data`）、`Synchronize`、`Close` |
| `255` | `System infomation window` | `224×343` | `2/2` | 系统诊断日志文本框（保留原拼写 `infomation`）与 `Close` |
| `107` | `Operation history` | `220×284` | `3/3` | 操作审计文本流与 `Clear` / `Close` |
| `106` | `Message dialog` | `280×136` | `6/6` | 双栏 `Reject item` / `Reject data` 文本框、`Clear` / `Close` |
| `216` / `327` / `100` | `SPC dlg` / `LOGIN` / `System Information` | `226×243` / `128×45` / `235×168` | `2/2` / `2/2` / `7/7` | `SPC` 列表视图；管理员口令登录框；脱敏版系统版本信息（标题 `System Information`，发布号 `2.0.0-Baseline`）与模块列表 |

#### 4.6.1 `Teach window (111)` 全量分区规格（`195` 控件 = `179` 可见 + `16` 隐藏）

> **运行时动态显隐机制（二进制核验）**：`Teach window` 启动与切换右上 `ComboBox 1020`（共 **20 个模式**：`0: Unit position` · `1: Lead width/space` · `2: Surface` · `3: Via hole` · `4: Pattern` · `5: Image edit` · `6: Dam trace` · `7: CAM data` · `8: Laser via hole` · `9: Trigger target` · `10: SR alignment` · `11: Area ratio` · `12: Slit` · `13: SR alignment II` · `14: Zero Paint` · `15: 2DMatrix Barcode` · `16: Slot` · `17: PSR Edge` · `18: Column Mapping` · `19: Punch`）时，先调用 `ResetHideAll`（`RVA 0x2DB1C0`）隐藏 `166` 个动态控件，再按跳转表 `RVA 0x3058BC` 显示当前模式专属控件（例如 `Unit position` 仅显示 `Teached objects` / `Search level %` / `EBGV` / `Min width` / `Draw reject` / `Simple draw` 与底排按钮；`CAM data` 仅在模式 `7` 显示）。逐模式完整 ID 与动态重命名表见 **10.6.3–10.6.4**。

- **左侧画布与顶栏**：主示教三栏画布（`1006`, `488×488 DLU`）+ `Swap Image` (`1722`) + `Erosion from 100GV` (`2123`/`2124`) + `Paint mask` (`2170`)；隐藏 `Load Cam` (`1724`)。
- **右上核心示教参数区**（群组 `498,7,139,305`）：
  - 类型下拉 `1020`（`Surface` 等模式驱动以下重叠面板显隐）。
  - `Teached objects :` (`1024`/`1052`)、偏移/翼宽/搜索级等输入 (`1025–1033`, `1691`, `1546`)、`EBGV` (`1007`)、`Line`/`Fence`/`Center`/`Path` (`1159–1162`)。
  - 标志位复选与单选：`Prevent dual mask` (`2610`)、`Min width` (`1690`)、`Fix line` (`1493`)、`Same GV` (`1257`)、`Draw reject` (`1387`)、`Box teach` (`1050`)、`By width ratio` (`1765`)、`Tip cutting` (`1051`)、`Dark pattern` (`1148`)、`Exp EdgeLine` (`1755`)、`Bright mask` (`1022`)、`By Island` (`2125`)、`Tip1`/`Tip2` (`1640`/`2328`)、`Simple draw` (`1228`)、`Strip level` (`1023`)、`Tie-Bar` (`1058`)、`Cross type` (`1673`)、`Reserve skeleton` (`1685`)、`SR Edge Cutter` (`1686`)、`Fence type` (`1674`)、`Erode from` (`1258`/`1699`/`2657`)、`Merge SR Cutter` (`1720`)、`Auto Position` (`1719`)。
- **`Mask mode` 分组（`1054`, `500,146,133,85`）**：
  - 顶部：`Display All` (`2611`)、`Paint EdgeLine` (`1718`)；底部：`Use CAM image` (`1966`)。
  - **模板共 `27` 项单选（`19` 可见 + `8` 隐藏）**，下表同时记录资源原标签与运行时 `Surface` 模式实测标签：
    - 模板可见 `19` 项：`Edge line` (`1038`)、`Sub-pixel mask I` (`1039`)、`Sub-pixel mask II` (`1040`)、`PSR mask` (`1041`)、`PSR ptn mask` (`1042`)、`Fence mask` (`1043`)、`Fence mask II` (`1044`)、`Fence mask III` (`1046`)、`Fence mask IV` (`1047`)、`Fence mask IIV` (`1048`，原拼写)、`Fence mask IIIV` (`1049`，原拼写)、`Fence mask X` (`1053`)、`Fence mask XI` (`1056`)、`Fence mask XII` (`1057`)、`ExtPM1` (`2347`)、`ExtPM2` (`2348`)、`Bump SPM` (`1641`)、`Morpholog` (`1639`)、`Morpholog Area` (`2832`)。
    - 模板隐藏 `8` 项：`2629–2636`（编号 `5`–`12`）。
    - 运行时界面重排/重命名后显示 `25` 项标签：`Edge line` · `SPM` · `SPM II` · `LPR` · `PSR mask` · `PSR mask II` · `PSR ptn mask` · `PSR ptn mask II` · `E1`–`E12` · `ExtPM1` · `ExtPM2` · `Bump SPM` · `Morpholog` · `Morpholog Area`。
- **模式复用/重叠控件组**（按 `1020` 下拉切换显示）：
  - 尺寸与像素修改：`Size check` (`1352`, `m`/`M`)、`By size` (`1388`, `W`/`H`)、`Change pxls ... to ...` (`1713–1716`)、`Modify` (`1756`)、`Chg Ptn`/`BVH`/`DVH`/`BLVH`/`DLVH` (`1001–1005`)。
  - 自动触发与直径计算：`USE AutoTirgger` (`2126`，原拼写；配 `X Size`/`Y Size`/`DustGV`/`Distance`/`Inner`/`Outer`/`Similarity`/`DeleteR`)、`Diameter Calculation Method` (`2849`: `A type`, `B type`, `B+ type`, `C type`, `C+ type`, `D type`)、`Median` (`2861`, 单选 `3`/`5`/`7`)、`Insp Radius` (`1212`/`2856`)、`Insp Freq.` (`1213`/`2858`)、`Create bmp` + `W`/`H` (`1347`/`1201`/`1202`)。
- **底排动作按钮**：`Del` (`1017`)、`Sel all` (`1763`)、`Ok` (`1018`)、`Cancel` (`1019`)、`Save` (`1055`)、`Del all` (`1021`)、隐藏 `&Recover` (`1764`)、`T. table` (`1721`→ID `270`)、`Exit` (`1037`)。
- **`CAM data` 区（`1193`, `498,316,139,179`；组内与底缘 `Create bmp` 行共 `38` 个可见控件：`33 + 5`；注：在真实运行态下属于 **`ComboBox 1020` 模式 `7: CAM data`** 专属面板，而非堆叠在模式 `2: Surface` 下方；完整 20 模式显隐分发见 **10.6.3**）**：
  - 数据载入与创建：`Load ptn data` (`1185`) / `Create ptn data` (`1008`)、`Load hole data` (`1184`) / `Create hole data` (`1196`)。
  - 几何过滤与阈值：`Min length` (`1206`/`1197`)、`CAM width` (`1209`/`1200`)、`Threshold` (`1351`/`1350`)、`ZoomDlg` (`1345`)、`Set` (`1346`)、`Filter hole` (`1338`/`1339`)。
  - `CAM operation mode` 子组 (`1223`)：`1. Global scaling` (`1219`)、`2. Set ROI` (`1227`)、`3. Local scaling` (`1220`)、`R#` (`1207`/`1198`)、`C#` (`1208`/`1199`)。
  - 配准与变换：`Save Cor. data` (`1195`)、`Match image` (`1231`)、`Transpose` (`1225`)、`Horizontal flip` (`1221`)、`Rotate CCW` (`1226`)、`Vertical flip` (`1224`)。
  - 底缘导出：`Create bmp` (`1347`)、`W` (`1210`/`1201`)、`H` (`1211`/`1202`)；顶部 `Insp Radius` (`1212`/`2856`)、`Insp Freq.` (`1213`/`2858`)。
- **其余隐藏旧模板控件**：`Image mode`（`Top image` `1034` / `Bottom image` `1035`）、`Paint pad` (`1150`)、`Undo` (`1151`)、`Auto Surface` (`1723`)。

> **关键行为提醒（`Teach window 111` 动态核验根因）**：经静态反编译与隔离桌面动态实测确认，中/右两栏出现纯 `#F0F0F0` 底色仅叠加矢量线的根因是基线程序 **`Circulate buffer on teach`** 选项（`Setting` 页 `DLG 195` 控件 `1547` / `0x60B` → `[dlg195+0x2B0]` → 运行时全局 **`g_Option+0x28`**，构造默认置 `1` 于 `RVA 0x24D68C`，唯一写入点 `RVA 0x24CB50`→`0x24CD89`，每次检测准备 `RVA 0x34D340` 均会重刷回写；**注意：与配方 `.opt` (`312 B`) 的 `0x074` 槽属两个独立对象**，见 **12.2.1–12.2.2**）。在多通道模式（`pass_count > 1`，典型 `3`）且 `Option+0x28 == 1` 时：`RVA 0x35D3A0`/`0x35D950`/`0x35E2A0` 会释放 `main+280[idx+1]`（抹除第 2 通道像素），随后低内存构造 `RVA 0x2E0E30`（`0x2E13B0..0x2E13E1`）分配 `pane[0..2]` 并设置 `pane[0]=tmp_buf`、硬编码 `pane[1]=NULL`、`pane[2]` 未初始化且保持 `pane_count=3`；重绘 `RVA 0x2E1D30` 触发 `NULL` 保护跳过贴图（详见 **10.6.1–10.6.2**）。在多通道模式下仅于内存中在 `RVA 0x24CB50` 返回后将 `Option+0x28` 清 `0`（不改写磁盘 `.inspoption` / `.opt`），即可恢复完整缓冲构造 `RVA 0x2E0450`，使三栏完整显示 `pass 0` / `pass 1` / 黑底（无 `pass 2` 时）且 `NULL` 保护命中为 `0`。重构验收中必须确保三栏底图缓冲初始化与销毁成对闭环。

#### 4.6.2 `Control window (179)` 精确 10 选项卡映射表

> 全 10 个子页共计 **`1,729` 个控件**的逐控件 ID、DLU `(x,y,w,h)`、分组语义与单位清单（含 `13` 个高频子对话框共 `512` 控件）见 **附录 E**。

| 索引 | 选项卡标签 | 对应对话框 ID | DLU 尺寸 | 控件(总/可见) | 页面职责 |
|---:|---|---:|---:|---:|---|
| 0 | **`Cov`** | **`256`** | `54×39` | `1/1` | `Cover Page` 封面页（重构版可扩展为配方摘要与沙盒编辑器） |
| 1 | **`Pos`** | **`228`** | `553×436` | `175/175` | `Shape position` / `Dark GV level` / `Boat Search lev` 定位与搜索参数 |
| 2 | **`PadTol`** | **`286`** | `395×435` | `294/276` | 焊盘检测公差主表（`AbsGV` / `OL` / `Pattern tolerance` / `Fence mask`） |
| 3 | **`PadPrm`** | **`287`** | `568×433` | `181/178` | 焊盘检测参数主表（`Via hole` / `Trigger dist` / `Ring` / `Search lev`） |
| 4 | **`Pad II`** | **`232`** | `350×367` | `150/147` | `SPM II Tolerance` 与扩展焊盘公差 |
| 5 | **`PSRTol`** | **`169`** | `400×435` | `254/254` | 防焊检测公差主表（`SPM` / `SR` / `MR` / `Open` / `Pit`） |
| 6 | **`PSRPrm`** | **`164`** | `399×432` | `187/184` | 防焊检测参数主表（`Tip Cutting` / `Shrinkage` / `Width·Space lev`） |
| 7 | **`ReInspExt`** | **`377`** | `363×466` | `316/316` | 复检扩展围栏公差（`Fence mask - Ext1..Ext10+`） |
| 8 | **`Option`** | **`114`** | `350×385` | `66/63` | 开关选项（`Enable inspection`, `Reject history`, `Display *`, `Save defect`） |
| 9 | **`Setting`** | **`195`** | `368×367` | `105/100` | 全局设置（`Check illumination`, `Reference GV`, `Resolution`, `Invalid frame`） |

#### 4.6.3 `Thread setting window (292)` 运行时重命名映射（`20×i32` = `80 B`）

| 组别 | 索引 | 模板标签 | 运行时实测标签 | 可选线程/核心 |
|---|---|---|---|---|
| **PSR (`ITEM0–8`)** | `0..8` | `ITEM0..ITEM8` | `Ground` · `Epoxy` · `Marking` · `Gold tab` · `Routing` · `Ground1` · `Pattern` · `Ext 1` · `Ext 2` | `0` / `1` |
| **Pad (`ITEM0–10`)** | `0..10` | `ITEM0..ITEM10` | `PSR mask` · `PSR ptn mask` · `LPR` · `PSR mask II` · `Ext 1` · `Ext 2` · `Ext 3` · `Ext 4` · `PSR ptn mask` *(注：界面与 ITEM1 重名，语义对应 `PSR ptn mask II`)* · `Ext PM 1` · `Ext PM 2` | `0` / `1` |

#### 4.6.4 `Defect priority window (173)` 缺陷优先级表

| 优先级 | 代码 | 缺陷名称 | 优先级 | 代码 | 缺陷名称 |
|---:|:---:|---|---:|:---:|---|
| 1 | `a` | Short *(参见 `쇼트밝기`)* | 8 | `h` | Missing or excessive metal on pattern |
| 2 | `b` | Pit, discolor, scratch *(`흑점` / `변색` / `상처`)* | 9 | `i` | Missing through hole |
| 3 | `c` | Missing metal on finger | 10 | `j` | Through hole shift |
| 4 | `d` | Shrinkage(over etching) *(参见 `패드축소율` / `에칭펙터`)* | 11 | `k` | Pin hole on wide pattern |
| 5 | `e` | No plating *(`미도금` / `패드미도금`)* | 12 | `l` | SR crack |
| 6 | `f` | Missing SR, SR foreign material, SR scratch | 13 | `m` | Solder ball shift |
| 7 | `g` | Pattern open *(参见 `결손길이`)* | 14 | `n` | SPM position error |

### 4.7 全量 159 个对话框功能域分类汇总（严格互斥完备，合计 = 159）

> 逐个 ID、DLU 尺寸、总/可见控件数与脱敏标题见 **附录 C**。下表与附录 C 已通过脚本校验：**无遗漏、无重复、无越界**。

| 功能域 | 数量 | 精确对话框 ID 集合 |
|---|---:|---|
| **框架与嵌入式面板** | **7** | `105, 109, 131, 179, 236, 256, 275` |
| **系统、权限与通用窗口** | **15** | `100, 106, 107, 108, 125, 158, 160, 172, 174, 230, 255, 295, 327, 361, 385` |
| **示教、几何标定与掩膜工具** | **25** | `111, 146, 147, 154, 175, 178, 180, 192, 227, 235, 270, 272, 279, 285, 288, 290, 328, 329, 331, 334, 338, 340, 372, 384, 386` |
| **参数与公差配置（含 Control 子页与历史变体）** | **65** | `113, 114, 148, 151, 162, 163, 164, 166, 167, 168, 169, 195, 207, 217, 218, 219, 220, 222, 223, 224, 225, 228, 231, 232, 233, 234, 237, 238, 239, 240, 242, 244, 245, 248, 251, 252, 253, 267, 280, 282, 283, 284, 286, 287, 294, 298, 299, 300, 309, 311, 319, 321, 323, 324, 364, 365, 368, 369, 370, 371, 373, 374, 377, 380, 382` |
| **参数锁（Lock）受控副本** | **25** | `301, 302, 303, 304, 305, 306, 307, 308, 310, 312, 313, 314, 315, 316, 317, 318, 320, 322, 325, 326, 375, 376, 378, 379, 381` |
| **采集、CAM、数据转换与硬件辅助** | **19** | `101, 103, 132, 143, 150, 153, 155, 157, 173, 181, 216, 221, 243, 254, 278, 292, 293, 296, 360` |
| **通信接口（TCP / RS-232）** | **3** | `116, 134, 262` |
| **合计** | **`159`** | `7 + 15 + 25 + 65 + 25 + 19 + 3 = 159` |

---

### 4.8 原生 `ko-KR` 语言基线审计与命名约定

| 资源类型 | 原始语言标签 | 条目数 | 原生韩文字符数 | 基线处理策略 |
|---|---|---:|---:|---|
| **`RT_MENU`** | `0x09 (English)` | `7` 顶层 / `82` 叶 | `0` | 对 `.rdata` 中存在原生韩文的 8 项动作优先标注韩文，其余保留原生英文 |
| **`RT_STRING`** | `0x09 (English)` | `108` | `0` | 保留原生英文（已脱敏） |
| **`RT_TOOLBAR`** | `0x09 (English)` | `5` | `0` | 保留原图带英文短标（与 `RT_STRING` 一致） |
| **`RT_DLGINIT`** | `0x09` / `0x12` | `9` | `0` | 保留原生英文下拉列表（如 `Teach 111` 20 模式） |
| **`RT_DIALOG`** | `90` 标 `0x12` / `69` 标 `0x09` | `159` | `0` | 保留原生英文模板文字（仅脱敏标题 `100` 与路径 `243`） |
| **`.rdata` 运行时表** | 原生韩文双字节字符集 | `419`（去噪/脱敏后） | `419` | **全量作为主 `ko-KR` 字符串基线**（2 处品牌/客户文本已脱敏；详见 **附录 D**） |

## 五、数据目录与配方文件格式规范

### 5.1 本地化工作目录结构（无系统盘根目录写入依赖）
```text
<APP_ROOT>/
├── Config/                      # 按光学模式隔离的 .set 配置文件
│   ├── ModeA/default.set
│   ├── ModeB/default.set
│   └── ModeC/default.set
└── Workspace/
    ├── Data/
    │   └── ST01/                # 对应 M1 (Top/Bot 分支可并存)
    │       └── MODEL-A01/
    │           ├── MODEL-A01.rcp        # 主配方索引 (0B 占位)
    │           ├── MODEL-A01.sin        # 308 B 条带与单元网格几何
    │           ├── MODEL-A01.ipd        # 192 B 多通道边界与拼接表
    │           ├── MODEL-A01.vsd        # 256 B 虚拟画布尺寸
    │           ├── MODEL-A01.histo      # 12 B 直方图参考与偏置
    │           ├── MODEL-A01.avd        # ~6 MB 九块掩膜与 RLE 扫描线库
    │           ├── MODEL-A01.tol        # 2,873 B 焊盘基础公差
    │           ├── MODEL-A01.tol_PSR    # 2,676 B 防焊基础公差
    │           ├── MODEL-A01.Open_Tol   # 672 B 开路公差
    │           ├── MODEL-A01.par        # 1,641 B 焊盘检测参数
    │           ├── MODEL-A01.prm_PSR    # 740 B 防焊检测参数
    │           ├── MODEL-A01.bump       # 1,020 B 凸点参数
    │           ├── MODEL-A01.pos        # 570 B 定位数据
    │           ├── MODEL-A01.ThreadSetting  # 80 B (20×i32 线程核心分配)
    │           ├── MODEL-A01.Unitorg    # 32 B 单元原点标定
    │           ├── MODEL-A01.aic        # 218 B 辅助检查配置
    │           ├── MODEL-A01.igd        # 96 B 图像引导边界
    │           ├── MODEL-A01.ctt        # 164 B 焊盘触发配置
    │           ├── MODEL-A01.ctt_PSR    # 144 B 防焊触发配置
    │           ├── MODEL-A01.ctt_ReInsp # 96 B 复检触发配置
    │           ├── MODEL-A01.tol_exp    # ASCII 扩展公差键值文本
    │           ├── MODEL-A01.ctt1       # ASCII 触发距与内外拉伸文本
    │           └── MODEL-A01.prm_PSR1   # ASCII PSR 复检触发距文本
    ├── Image/
    │   └── ST01/MODEL-A01/
    │       ├── MODEL-A01-TeachImage_pad0-0.img    # 通道 0 切片 0
    │       ├── MODEL-A01-TeachImage_pad0-0.img001 # 通道 0 切片 1..N (001..029)
    │       ├── MODEL-A01-TeachImage_pad0-1.img    # 通道 1 切片 0..N
    │       ├── MODEL-A01-TeachImage_PSR0-0.img    # PSR 通道 0
    │       └── MODEL-A01-TeachImage_pad2-0.img    # ReInsp 通道 0
    ├── Temp/                    # 导出位图与临时沙盒
    ├── History/                 # 操作历史
    ├── Log/StripInfo/           # 运行日志
    └── VSData/                  # 视觉站标定交换目录
```

> 图像切片命名采用标准有损灰度流格式（无后缀为第 0 片，第 `k` 片追加 3 位补零序号 `001..029`），解码时必须依据文件魔数嗅探而非扩展名。  
> **基线二进制扩展名说明**：在基线主程序字符串表中未检出 `.rcp`/`.img` 引用，其实际分片命名模板为 **`%1d-%1d.jpg`** / **`_pad.jpg`** / **`_PSR.jpg`** / **`_Open.jpg`**（见 **12.1**）；本文 `.rcp`/`.img` 仅用于脱敏工作区概念示意图。

### 5.2 已完全验证的二进制与文本文件结构

#### 5.2.1 几何、直方图与 14 项定长二进制参数清单（跨多机种一致）

| 文件 | 字节大小 | 编码方式 | 关键字段偏移与语义 |
|---|---:|---|---|
| **`.sin`** | `308 B` | 小端二进制 | `0x04`: `block_count`；`0x08`: `strip_len`；`0x0C`: `unit_cols`；`0x10`: `unit_rows`；`0x14`: `unit_col_pitch`；`0x18`: `unit_row_pitch`；`0x20/0x24`: `first_x/y`；`0x28/0x2C`: `orig_x0/y0`；`0x40/0x44`: `orig_x1/y1`；`0x50`: 魔数 `"VERSION CODE 1"`；`0x100..0x12C`: `cols_per_pass[12]`；`0x130`: `pass_count`（校验：`orig_y1 - orig_y0 == strip_len`、`sum(cols_per_pass) == unit_cols`） |
| **`.ipd`** | `192 B` | 小端二进制 | 12 组通道边界，每组 `4×i32`：`start_x, start_y, end_x, end_y`（坐标空间为 `8192 * p` 虚拟画布） |
| **`.vsd`** | `256 B` | 小端二进制 | `0x54`: `vsd_w - 1`；`0x58`: `vsd_h - 1`；`0x6C`: 魔数 `"VERSION CODE 1"`（2 通道典型 `16384×60000`，3 通道典型 `24576×60000`） |
| **`.histo`** | `12 B` | 小端二进制 | `0x00`: `Offset`（如 `78`）；`0x04`: `Refence GV`（如 `128`）；`0x08`: `PSR Refence GV`（如 `0`） |
| **`.tol`** | `2,873 B` | 小端结构体 | 焊盘基础公差（无加密定长结构体） |
| **`.tol_PSR`** | `2,676 B` | 头 + 结构体 | 起始 `128 B` `"VERSION CODE 1"` 文本头，后接固定字节公差结构体 |
| **`.Open_Tol`** | `672 B` | 小端结构体 | 开路检测公差 |
| **`.par`** | `1,641 B` | 小端结构体 | 焊盘检测参数 |
| **`.prm_PSR`** | `740 B` | 小端结构体 | 防焊检测参数 |
| **`.bump`** | `1,020 B` | 小端结构体 | 凸点检测参数 |
| **`.pos`** | `570 B` | 小端结构体 | 定位数据（待接入独立编辑器） |
| **`.ThreadSetting`** | `80 B` | 小端二进制 | 连续 `20×i32`，对应 `PSR ITEM0–8`（9 项）+ `Pad ITEM0–10`（11 项）目标工作队列（`0` / `1`） |
| **`.Unitorg`** | `32 B` | 小端结构体 | 单元原点标定（待接入独立编辑器） |
| **`.aic`** | `218 B` | 小端结构体 | 辅助检查配置 |
| **`.igd`** | `96 B` | 小端结构体 | 图像引导边界（对应 `ID 178`） |
| **`.ctt`** | `164 B` | 小端结构体 | 焊盘触发距/拉伸配置 |
| **`.ctt_PSR`** | `144 B` | 小端结构体 | 防焊触发距/拉伸配置 |
| **`.ctt_ReInsp`** | `96 B` | 小端结构体 | 复检触发距/拉伸配置 |
| **`.opt`** | `312 B` | 小端+128B头 | 配方级选项（`0x084` `VERSION CODE 0`），**独立于** `DLG 195` / `g_Option+0x28`（详见 **12.2.1**） |
| **`.barcode`** / **`.gps`** / **`.mdt`** / **`.prm_PSR_ptn`** / **`.stg_lot`** | `8+46N` / `16` / `5` / `52` / `8 B` | 小端结构体 | 5 项新核验辅助配方文件（详见 **12.3**） |

#### 5.2.2 ASCII 文本扩展参数文件（`77–322 B`）
- **`.tol_exp`**：键值对（`Key:Value`），包含 `Scratch Level / Size / MaskSize`、`Ext5`、`PSR MaskII`、`Bright Pit Lvl / Size`、`Pit Lvl / Size`、`Discolor`、`Open Level`、`AbsGV`、`AMM`、`RS`、`AbsOpen GV` 区间等字段。
- **`.ctt1` / `.prm_PSR1`**：制表符/键值文本，记录 `Normal` / `LPR` / `PSR` / `PSR ReInsp` 的 `TriggerDist`、`Inner Stretching`、`OuterStretching` 等参数。

### 5.3 `.avd` 九块掩膜数据库结构（核心格式）
`.avd` 文件由 **128 字节定长段头** 分隔，包含 **9 个顶层 `CODE 0x0A` 块**（`0..2` = PAD 通道 `0..2`，`3..5` = PSR 通道 `0..2`，`6..8` = ReInsp 通道 `0..2`；空块固定 `5,428 B`）：
- **`CODE 0x0E`（主多边形与 RLE 掩膜段，占文件约 96%）**：
  - 含 `n_units` 个单元多边形记录，可选 `VERSION CODE 1..5` 头控制扩展字段（`uid`、`g16/g12/g8`、`n_pts` 个 `(x, y)` 顶点）。
  - 每个单元挂接 `n_shapes` 个 **`CODE 0x64` RLE 水平扫描线子块**：记录外接矩形 `(x0, y0, x1, y1)`（相对多边形外框内缩 `2 px`）、面积 `s44` 与 `nc` 条相对 `i16` 扫描线段 `(x0_rel[nc], x1_rel[nc], y_rel[nc])`。
- **其余配套子块**：
  - `CODE 0x0C`：`72 B` 单元索引表 + 嵌套 `0x0F`；
  - `CODE 0x0D`：`48,064 B` 模板数组；
  - `CODE 0x0F`：`0xFE0 B` + `0x88 B` 扩展掩膜对象；
  - `CODE 0x11`：`56 B`（`0x38 B`）项数组。
- **坐标映射公式**：
  - `image_x = avd_x + pass_dx[block_idx % 3]`
  - `image_y = (vsd_h - avd_y) + pass_dy[block_idx % 3]`
- **安全写入要求**：任何自动化或离线编辑操作必须在沙盒副本目录中执行，严禁直接覆盖原始配方目录；且追加矩形掩膜时必须同步生成合法 `CODE 0x64` RLE 扫描线以保证与产线引擎双向兼容。

---

## 六、多通道几何拼接与坐标体系

1. **分片结构**：单通道宽固定 `8192 px`，每片高 `2048 px`（末片按实际余高，例如 `608 px`）；典型 30 片全板单通道高约 `61,440 px`。
2. **坐标方向约定**：
   - 切片图像存储为 **顶→底（Top-Down）**，`y = 0` 位于条带顶部安装定位孔附近。
   - `.sin` / `.ipd` / `.vsd` / `.avd` 几何字段采用 **底→顶（Bottom-Up）**，转换时须执行 `img_y = vsd_h - geom_y`。
3. **相邻通道重叠偏移公式**：
   - `step_dx = (end_x[p-1] - (p-1)*8192) - (start_x[p] - p*8192)`
   - `step_dy = start_y[p] - end_y[p-1]`（因图像 Y 方向翻转，若实测 `s1[y - dy, x] == s0[y, dx + x]` 则 `dy` 符号与 `.ipd` 一致）
   - 若 `.ipd` 为零，回退至 `.sin` 中 `cols_per_pass[p-1] * unit_col_pitch`。
4. **双区块垂直排列**：`block_count >= 2` 的机种按 `blk_top = (vsd_h - orig_y1) - blk * strip_len` 自下而上排列多个逻辑条带块。
5. **接缝均衡**：多通道并排展示或整板拼接时，可在重叠带计算均值偏差做加性亮度均衡，降低不同相机增益带来的接缝阶跃。

---

## 七、检测引擎与掩膜子系统设计

### 7.1 调用链路
```mermaid
flowchart TD
    E1["Pad / PSR 检测入口"] --> PREP["子图缓冲准备与裁剪"]
    E2["辅助 PSR 检测入口"] --> PREP
    E3["ReInsp 复检入口"] --> PREP
    PREP --> ALIGN["对位校验: StripPos / Origin / Angle Error"]
    ALIGN --> BIND["参数绑定 (11 项子检测模块)"]
    BIND --> CORE["核心不良检出引擎\n(Surface / Edge / SPM / Fence / Ext1..12)"]
    CORE --> WIDTH["线宽与最小最大宽度测量 (MMW)"]
    CORE --> REC["缺陷汇总: 坐标换算 / ±10px 外扩 / 重叠去重"]
    WIDTH --> REC
    REC --> OUT["输出: Defects 计数 / Blocks 计数 / 耗时 ms / 框列表"]
```

### 7.2 掩膜区域层级语义（与 `DLG 111` / `DLG 275` / `DLG 292` 一致）
系统内部共识别约 92 条掩膜语义字符串，并在 `Teach window`（ID `111`）按以下层级独立示教与启用：
- **基础轮廓与边缘**：`Edge line`、`Surface`（自动/手动表面提取）
- **精密焊盘与子像素**：`SPM`（Sub-pixel mask I）、`SPM II`、`LPR`、`Bump SPM`
- **防焊与图形屏蔽**：`PSR Mask1/2`（`PSR mask` / `PSR mask II`）、`PSR Pattern Mask1/2`（`PSR ptn mask` / `PSR ptn mask II`）、`Morpholog` / `Morpholog Area`
- **围栏与扩展区（`Fence mask` 家族）**：`Zero Paint`、`Pattern`、`Ground`、`Ground1`、`Routing`、`Gold tab`、`Marking`、`Epoxy`、`Tab pad`、`Tape inner`、`Dam bar inner`、`PI hole`、`SR`、`PI`、`Blank` 及 `Ext1`–`Ext12`（`E1`–`E12`）、`ExtPM1` / `ExtPM2`（`PM1`/`PM2`）、`Scratch mask size`
- **辅助选项**：`Prevent dual mask`、`Box teach`、`Tip1`/`Tip2`、`Tie-Bar`、`Tip cutting`、`SR Edge Cutter`、`Use CAM image`、`CAM data` 配准变换

---

## 八、线程模型、通信协议与运行约束

- **多线程分配**：通过 `.ThreadSetting`（`20×i32`）静态控制 `PSR`（9 项）与 `Pad`（11 项）子检测任务绑定的执行队列（`0` / `1`）。
- **上位机通信（TCP）**：提供 `TCP connect data`（ID `116`）与 `TCP log`（ID `134`），支持连接重连（CMD `32801`）、网络状态检查、`ID_TCP_RECEIVE`（`61446`）与检测结果回传给下料/分选机。
- **串口辅助通信（RS-232）**：提供 `RS-232 Comm window`（ID `262`），主要用于光源控制器亮度调节与握手。
- **单实例控制**：默认通过命名互斥体限制单机单实例；测试/并行离线分析场景需按进程隔离互斥体标识。
- **资源生命周期硬约束**：
  - 图像缓冲构造后必须显式清零再初始化，防止复用旧堆块导致异常拷贝；
  - 绘图上下文与画笔/画刷句柄必须严格成对释放，杜绝长时间运行后句柄耗尽与闪退。

---

## 九、已知边界、风险与非功能需求

| 维度 | 现状与风险 | 设计/验收要求 |
|---|---|---|
| **离线图像解码** | 原生离线环境的采集库为空桩，无法独立解码分片灰度图 | 重构/工具端必须自带基于流魔数嗅探的 8 位灰度解码与保存能力 |
| **Teach 三栏灰底缺陷** | 基线 `Circulate buffer on teach`（`DLG 195` 控件 `1547` → `g_Option+0x28`, 默认 `1`；独立于 `.opt 312 B`）在多通道下释放相邻槽位并经 `RVA 0x2E0E30` 置 `pane[1]=NULL`/`pane[2]` 未初始化，导致中/右栏 `#F0F0F0` 仅余矢量线 | 运行时多通道模式须旁路该低内存循环策略（`0x24CB50` 后清 `g_Option+0x28=0` 走 `0x2E0450`），重构端须确保三栏独立缓冲成对初始化与销毁并做回归验证 |
| **坐标覆盖重影** | 顶部状态文字（如 `X/Y/GV`）直接覆盖绘制易产生旧字残影 | 状态条刷新前须先清除背景区域或使用双缓冲绘制 |
| **编码与多语言** | 界面与历史配方路径存在双字节本地字符集混用风险 | 内部统一采用 UTF-8 / UTF-16，对外部旧配方路径提供编码回退探测 |
| **数据安全** | 产线配方文件一旦被误改写将直接影响良率 | 所有离线编辑工具默认启用**沙盒写保护**，未显式导出不得覆写原配方 |
| **性能与内存** | 单板多通道全分辨率约数百 MB 至 GB 级像素 | 采用分片按需流式解码 + 降采样金字塔/LRU 缓存，交互帧率目标 ≥ 60 FPS |
| **验证隔离** | 自动化 E2E 回归不得抢占用户桌面焦点 | 应在隔离虚拟桌面运行，验证无崩溃、无未处理异常且退出后无残留进程 |

### 9.2 已知原版缺陷与净室还原边界总表

#### 已知原版缺陷（已由反汇编与实测双重确认）
| # | 位置 / 标识符 | 缺陷现象 | 洁净室重建处置建议 |
|---:|---|---|---|
| 1 | `DLG 195` `1547` → `g_Option+0x28`（`0x24CB50` / `0x2E0E30`） | `Circulate buffer on teach` 默认 `1`；多通道下释放相邻槽位并硬编码 `pane[1]=NULL`/`pane[2]` 未初始化，致 `Teach` 中/右栏纯 `#F0F0F0` 灰底 | 始终为各通道独立维护像素缓冲（兼容垫片在 `0x24CB50` 返回后于内存清 `g_Option+0x28=0`） |
| 2 | `DLG 272` `Converted (2839 / 0xB17)`（`0x3198D0` / `0x319A00` / `0x319E30`） | 写入传 `0x1E`、全清传 `0xB17`，均不在 `col0/1/2` 内，导致 1 B 下溢写 `[this+0x1D7]` 且顶部横幅**恒蓝底白字 `#0000FF`** | 复刻 1:1 可保持恒蓝并备注；修正版为 `2839` 增独立布尔槽并加 `if (slot >= 0)` 边界保护 |
| 3 | `DLG 272` `StripPos (2171)` vs `Block Pitch (2172)` | 逻辑 ID 与数据源交叉：`2171` 验 `u32[+0x528]==8`，`2172` 验 `u32[+0x5C]==6`；`IP Setting` 仅置 `1` 不清零；`Set Orign` 判 `==0` 置绿 | 严格按 **11.1.4** 表对齐；文档与测试显式标注交叉 |
| 4 | `DLG 272` `ReInsp` 不存在槽位映射 | 跳转表输出不在 `col2[0..8]` 的 ID 时，`0x318CB0` 返回 `-1` 触发下溢写 | 写入前必须检查 `slot >= 0` |
| 5 | `DLG 111` `style=0x90C000C0`（`ClipChildren=false`）+ `0x318770` | 自绘白底会遮蔽底层虚拟静态叠加层上的 `Teached objects :`；且 `DLG 272` 剥离原生 `Static` 后丧失 `WM_CTLCOLORSTATIC` 着色 | 垫片对 `Teach window` (`195` 控件) 与 `Teach status` (`53` 控件) 跳过虚拟化（已验证恢复）；净室端统一按层级顺序渲染 |
| 6 | `0x0F4B10` `ReExt11` / `ReExt12` Pit 分支 | 缺陷标签字符串误写为 `"ReExt10"`（复制粘贴错误）；另 `0x2F0620` 中 `1058` 未纳入使能表、`0x2E1D30` 常量 `0x00FF0000` 为纯蓝 | 洁净室实现修正为 `"ReExt11"`/`"ReExt12"`（如与基准日志对拍则保留兼容开关） |

#### 仍标记 `unknown / 未展开边界` 清单
- **大型复合配方内部子字段**：`.tol` / `.par` / `.tol_PSR` / `.Open_Tol` / `.bump` / `.pos` / `.aic` / `.barcode` 嵌套子对象全部字段与界面 DDX 逐格绑定（已给出全部序列化器 RVA 与 `VERSION CODE` 块偏移；控件清单见 **附录 E**）。
- **`.opt` 与 `.set`**：`.opt` 偏移 `0x028/0x02C/0x034/0x03C/0x040` 为未清零栈残值（洁净室统一写 `0`）；`.set` 除 `u32[12]+1` 外 21 槽语义与 `92 B` 尾 `u32` 含义未从反汇编确认。
- **深层检测算子**：`0x0CC240` (`Pit`)、`0x0CCE70` (`Dsc`)、`0x2B97D0` (`Open`)、`0x2A9350`（条带定位）、`0x15D790`（引线找边）、`0x15CB50`（亚像素宽度）、`0x0066C0`（剖面二值采样）。
- **外设与工具**：TCP 入站 `2..5` / `64`、出站 `1021` 及 `61446` 最外层套接字事件泵；`DLG 143` 4 个内部转换子函数；`DLG 360` `Flip/Median/Rotation` 处理器；`DLG 296` 5 阶段校准步进收敛公式；`0x23E0F0` 内部字段与 `1058` 灰显外部条件。

---

## 十、核心算法与处理管线伪代码（脱敏白盒规格）

> 本章全文整合自经静态反编译、汇编核验与跨引擎往返验证的脱敏白盒伪代码基线（逐行完整收录，零删节）。所有底层符号均使用中性抽象名（`RawImgBuf`、`HalBuf`、`SimdImg`、`AOIPlatform`、`AOIStudio`、`ST01`、`MODEL-A01`、`<APP_ROOT>\`）；尚待进一步逐行展开的子模块已在相应小节诚实标注 `未展开边界`。

### 10.1 多通道条带加载、底→顶行翻转、瓦片分块、拼接与视口裁剪贴图

#### 10.1.1 全局常量与坐标约定
```text
CONST PASS_WIDTH_PX   = 8192        // 单通道标称像素宽
CONST STRIP_HEIGHT_PX = 2048        // 典型单切片高度（末片按实际余高，如 608）
CONST MAX_PASSES      = 12          // .sin / .ipd 最多描述 12 个扫描通道
CONST MAX_STRIPS      = 200         // 单通道分片扫描上限（实拍常见 30 片：无后缀 + 001..029）
CONST HAL_PRM_ADDRESS = 0x00080008  // 底层图像缓冲区物理像素指针属性 ID (524296)
CONST RAWBUF_MAX_SLOT = 32          // 离线灰度解码缓冲槽位上限
CONST RAWBUF_MAGIC    = 0x5A9B0001  // 离线虚拟句柄起始值
CONST RAWBUF_STRUCT_SZ = 0x488      // RawImgBuf 实例大小（构造前必须全量清零）
CONST HD_CACHE_MAX    = 6           // 原分辨率 8K 切片 GPU LRU 缓存槽位数
CONST HD_ZOOM_THRESH  = 0.35        // 缩放 >= 0.35 时叠加原生 8K 像素切片
```
- **图像切片方向**：顶→底（Top-Down），`img_y = 0` 位于条带顶部安装定位孔附近。
- **配方几何方向（`.sin` / `.ipd` / `.vsd` / `.avd`）**：底→顶（Bottom-Up），转换公式：
  `img_y = vsd_h - geom_y`。

#### 10.1.2 离线灰度解码与魔数嗅探（`RawImgBuf` 替代层）
```text
STRUCT RawBufSlot:
    owner_ptr : ptr          // 对应 RawImgBuf 对象地址
    pixels    : byte*        // 8-bit 灰度像素内存（虚拟页分配）
    w, h      : u32          // 解码宽高（上限 65536 x 65536）
    pitch     : u32          // 4 字节对齐行步长: (w + 3) & ~3
    bytes     : size_t       // pitch * h
    used      : atomic_i32

FUNC resolve_wide_path(filename_bytes) -> wide_path:
    src = path_remap_sandbox_or_drive(filename_bytes)
    // 多编码回退探测：优先韩文 CP949 -> 宿主本地 ACP -> UTF-8
    FOR cp IN [949, host_default_acp(), UTF8]:
        IF cp == 0 OR (cp already tried): CONTINUE
        wpath = multi_byte_to_wide(cp, src)
        IF file_exists_and_not_dir(wpath):
            RETURN wpath
    RETURN multi_byte_to_wide(949, src)   // 日志回退

FUNC decode_gray8_by_stream_sniff(wpath) -> (ok, pixels, w, h, pitch, bytes):
    // 关键：通过字节流打开而非文件扩展名，确保 .img001..029 / 无后缀 JPEG 流可被正确嗅探
    stream  = ImgCodec_OpenFileStream(wpath, READ)
    decoder = ImgCodec_CreateDecoderFromStream(stream)
    frame   = decoder.GetFrame(0)
    (w, h)  = frame.GetSize()
    IF w == 0 OR h == 0 OR w > 65536 OR h > 65536: RETURN false
    IF frame.GetPixelFormat() == FORMAT_8BPP_GRAY:
        src = frame
    ELSE:
        src = ImgCodec_ConvertFormat(frame, FORMAT_8BPP_GRAY, DITHER_NONE)
    pitch  = (w + 3) & ~3                    // 4 字节行对齐，匹配 RVA 0x3500A0
    bytes  = size_t(pitch) * size_t(h)
    pixels = OS_VirtualAlloc(bytes, RW)
    src.CopyPixels(full_rect, stride=pitch, buf_size=bytes, dst=pixels)
    RETURN (true, pixels, w, h, pitch, bytes)

FUNC RawImgBuf_Load(self, filename, options, start_idx, num_frames) -> bool:
    IF self < 0x10000 OR empty(filename): RETURN false
    wpath = resolve_wide_path(filename)
    (ok, px, w, h, pitch, bytes) = decode_gray8_by_stream_sniff(wpath)
    IF NOT ok: atomic_inc(err_count); RETURN false
    LOCK(g_slots_mutex):
        slot = find_slot_by_owner(self) OR find_first_unused_slot()
        IF slot == NONE: UNLOCK; OS_VirtualFree(px); RETURN false
        free_slot(slot)
        slot = { self, px, w, h, pitch, bytes, used=1 }
    UNLOCK
    // 写回 RawImgBuf 成员 m_Width (+0x54 == i32[21]) 和 m_Height (+0x58 == i32[22])
    i32_ptr(self)[21] = i32(w)
    i32_ptr(self)[22] = i32(h)
    RETURN true

FUNC RawImgBuf_GetHandle(self) -> handle:
    LOCK(g_slots_mutex):
        FOR i IN 0..RAWBUF_MAX_SLOT-1:
            IF slot[i].used AND slot[i].owner_ptr == self AND slot[i].pixels != NULL:
                RETURN handle(RAWBUF_MAGIC + i)
    RETURN NULL

FUNC HalBuf_GetParam(handle, prm, out_val) -> status:
    IF RAWBUF_MAGIC <= handle < RAWBUF_MAGIC + RAWBUF_MAX_SLOT:
        idx = handle - RAWBUF_MAGIC
        IF prm == HAL_PRM_ADDRESS AND out_val != NULL:
            *out_val = slot[idx].pixels
            RETURN (slot[idx].pixels != NULL) ? 0 : 1
        RETURN 1
    RETURN -1   // 非本层托管句柄，交回原始实现

FUNC RawImgBuf_Save(self, filename) -> bool:
    // 快照拷贝后再编码，避免长 I/O 期间持锁
    LOCK(g_slots_mutex): snap = copy_slot_pixels(self)
    IF snap == NULL: RETURN false
    fmt = match_ext_lower(filename):
        ".bmp" -> CONTAINER_BMP
        ".png" -> CONTAINER_PNG
        ELSE   -> CONTAINER_JPEG     // 默认 JPEG（含 .img/.jpgNNN）
    // 若目标容器拒绝 8bppGray（如部分 BMP 编码器），回退为 24bppBGR 三通道复制
    RETURN encode_gray8_or_bgr24_fallback(filename, fmt, snap)
```

#### 10.1.3 单通道多切片装载与底→顶行翻转（`RVA 0x3500A0`）
```text
FUNC load_strip_sequence_bottom_up(ctx, pass_idx, base_path):
    dst_h      = i32(ctx + 110596)               // 目标通道总高度
    dst_w      = i32(ctx + 110592)               // 目标通道总宽度（典型 8192）
    row_table  = get_row_ptr_array(ctx.buffers[pass_idx])
    dst_cursor = &row_table[dst_h - 1]           // 指向最末行，自底向上递减写入
    y_acc      = 0
    part_idx   = 0
    LOOP:
        part_path = base_path
        IF part_idx > 0:
            part_path = base_path + format("%03d", part_idx)   // "001", "002", ...
        IF NOT file_exists(part_path): BREAK

        // 离线 Guard 7：RawImgBuf 堆分配后先清零 0x488 字节再调构造
        buf = zeroed_alloc(RAWBUF_STRUCT_SZ)
        RawImgBuf_Ctor(buf, part_path, 0, HalLocation(0, 0))
        RawImgBuf_Load(buf, part_path, "-format jpg", -1, 0)
        HalBuf_GetParam(buf.GetHandle(), HAL_PRM_ADDRESS, &src_ptr)

        src_w = buf.m_Width                      // +0x54
        src_h = buf.m_Height                     // +0x58
        // 4 字节步长对齐
        IF (src_w & 3) != 0:
            pitch = 4 * (src_w / 4) + 4
        ELSE:
            pitch = src_w

        copy_w = min(dst_w, pitch)
        copy_h = min(src_h, dst_h - y_acc)
        FOR r IN 0 .. copy_h - 1:
            memcpy(*dst_cursor, src_ptr, copy_w)
            dst_cursor -= 1                      // 顶→底切片翻转为底→顶内部行表
            src_ptr    += pitch
        y_acc    += copy_h
        part_idx += 1
        RawImgBuf_Destroy(buf)
```

#### 10.1.4 通道重叠校准有效性校验（`RVA 0x156C30`）
```text
FUNC validate_overlap_calibration(bounds_table, pass_count, pass_w) -> bool:
    IF global_bypass_flag != 0:
        RETURN true                              // 单机/强制放行模式跳过边界检验
    n_seams = pass_count - 1
    valid   = true
    // 每组 seam i 对应相邻通道 p=i 的 end_x 与 p=i+1 的 start_x（4 路循环展开的等价逻辑）
    FOR i IN 0 .. n_seams - 1:
        boundary_x = (i + 1) * pass_w
        left_start = bounds_table[i].overlap_start_x     // 位于 [i*W, (i+1)*W)
        right_end  = bounds_table[i].overlap_end_x       // 位于 [(i+1)*W, (i+2)*W)
        IF NOT ( (i + 0.2) * pass_w < left_start < boundary_x ):
            valid = false
        IF NOT ( boundary_x < right_end < (i + 1.8) * pass_w ):
            valid = false
    RETURN valid
```

#### 10.1.5 多通道 `.sin + .ipd` 拼接、加性亮度均衡与接缝羽化
```text
FUNC compute_pass_offsets(layout) -> (pass_dx[12], pass_dy[12]):
    pass_dx[0] = 0; pass_dy[0] = 0
    FOR p IN 1 .. layout.pass_count - 1:
        step_dx = 0; step_dy = 0
        pb0 = layout.pass_bounds[p - 1]
        pb1 = layout.pass_bounds[p]
        IF layout.ipd_loaded AND pb0.end_x > 0 AND pb1.start_x > 0:
            // 将 8192*p 虚拟画布全局坐标折算为单通道局部坐标
            eloc = pb0.end_x   - (p - 1) * 8192
            sloc = pb1.start_x -  p      * 8192
            cand = eloc - sloc
            IF 1024 <= cand <= 8192:
                step_dx = cand
                // 图像顶→底存储，.ipd Y 底→顶存储，故 Y 差符号翻转
                step_dy = pb1.start_y - pb0.end_y
                IF step_dy < -256 OR step_dy > 256: step_dy = 0
        IF step_dx == 0 AND layout.sin_loaded:
            cand = layout.cols_per_pass[p - 1] * layout.unit_col_pitch
            step_dx = (1024 <= cand <= 8192) ? cand : 6552
        pass_dx[p] = pass_dx[p - 1] + step_dx
        pass_dy[p] = pass_dy[p - 1] + step_dy

// 实拍像素 MAE 接缝校核算法
FUNC verify_seam_alignment(left_px, right_px, w, h, approx_dx, approx_dy, search_r)
        -> (best_dx, best_dy, best_mae):
    best_mae = 1e9; best_dx = approx_dx; best_dy = approx_dy
    ov_w = w - approx_dx
    IF ov_w < 64: RETURN
    x_step = max(4, ov_w / 256)
    y_step = max(4, h / 256)
    FOR dy IN [approx_dy - search_r .. approx_dy + search_r]:
        FOR dx IN [approx_dx - search_r .. approx_dx + search_r]:
            ov = w - dx
            IF ov < 32: CONTINUE
            sum = 0; cnt = 0
            // 符号约定：当右通道放置在 (dx, +dy) 时，right[y - dy, x] 与 left[y, dx + x] 对齐
            FOR y IN range(max(0, dy), min(h, h + dy), y_step):
                FOR x IN range(0, ov, x_step):
                    sum += abs(int(left_px[y * w + (dx + x)]) - int(right_px[(y - dy) * w + x]))
                    cnt += 1
            IF cnt > 0 AND (float(sum) / cnt) < best_mae:
                best_mae = float(sum) / cnt; best_dx = dx; best_dy = dy

FUNC load_stitched_multipass_overview(pass_paths[], n_pass, scale_div):
    // Pass 1: 仅读取各分片头获取宽高，不驻留全分辨率像素
    n_strips = count_contiguous_strips(pass_paths[0])
    strip_hs[k]    = max(1, height(pass0_strip[k]) / scale_div)
    strip_y0_ov[k] = prefix_sum(strip_hs[0..k-1])
    total_out_h    = sum(strip_hs)
    out_w          = max(1, (pass_dx[n_pass - 1] + pass_w_full) / scale_div)
    canvas         = alloc_zero(out_w * total_out_h)

    // Pass 2: 逐通道拼接 + 接缝中线均衡 + 线性羽化融合
    FOR p IN 0 .. n_pass - 1:
        dx_ov = pass_dx[p] / scale_div
        dy_ov = pass_dy[p] / scale_div
        seam_left = 0; seam_mid = 0; blend_half = 16; pass_bias = 0
        IF p > 0:
            ov_w       = max(0, (pass_dx[p - 1] + pass_w_full) / scale_div - dx_ov)
            seam_mid   = ov_w / 2
            blend_half = min(16, max(1, ov_w / 4))
            seam_left  = max(0, seam_mid - blend_half)
            // 使用代表性中段条带 k_ref = min(10, n_strips/2) 测量亮度增益差，避开顶部黑边 S00
            sprev = 0; scur = 0; scnt = 0
            FOR (dy, dx) IN overlap_grid(k_ref, step=(2, 4), margin=4):
                pv = canvas[dst_y, dst_x]
                cv = strip_k_ref[dy * scale_div, dx * scale_div]
                IF pv > 16 AND cv > 16:
                    sprev += pv; scur += cv; scnt += 1
            IF scnt >= 200:
                pass_bias = clamp((sprev - scur) / scnt, -20, +20)   // 加性均衡

        FOR k IN 0 .. n_strips - 1:
            img_k = decode_gray8(strip_path(p, k))
            FOR dy IN 0 .. strip_hs[k] - 1:
                dst_y = strip_y0_ov[k] + dy + dy_ov
                IF NOT (0 <= dst_y < total_out_h): CONTINUE
                FOR dx IN seam_left .. min(pass_w_full, img_k.w) / scale_div - 1:
                    dst_x = dx_ov + dx
                    nv = clamp(box_avg(img_k, dx*scale_div, dy*scale_div, scale_div) + pass_bias, 0, 255)
                    IF p > 0 AND dx < seam_mid + blend_half:
                        t_num = dx - seam_left
                        t_den = max(1, blend_half * 2)
                        canvas[dst_y, dst_x] = (canvas[dst_y, dst_x] * (t_den - t_num) + nv * t_num) / t_den
                    ELSE:
                        canvas[dst_y, dst_x] = nv
```

#### 10.1.6 瓦片分块遍历、视口裁剪与底→顶 DIB 贴图（`RVA 0x0B1270` / `0x0B8DB0` / `0x041B40`）
```text
// 多栏总渲染（RVA 0x0B4980）：将总宽等分为 pass_count 栏
FUNC draw_all_panes(view, dc):
    pane_w = view.total_w / global_pass_count
    FOR i IN 0 .. view.pane_count - 1:
        dst_rect = Rect(x0 = i * pane_w, y0 = 0, x1 = pane_w, y1 = view.total_h)
        src_rect = view.viewport_rect            // 当前滚动/缩放视口
        IF view.tile_list[i] != NULL:            // Guard 4: NULL 时跳过，避免崩退
            draw_tiled_image(view.tile_list[i], dc, dst_rect, src_rect)

// 瓦片遍历（RVA 0x0B1270）
FUNC draw_tiled_image(tile_list, dc, dst_rect, src_rect):
    IF tile_list == NULL: RETURN                 // Guard 4 保护点
    FOR t IN 0 .. tile_list.tile_count - 1:
        // 按值复制 dst_rect / src_rect，避免单瓦片裁剪修改外层循环矩形
        draw_single_tile(tile_list.tiles[t], dc, copy(dst_rect), copy(src_rect))

// 单瓦片视口裁剪与屏幕投影（RVA 0x0B8DB0）
FUNC draw_single_tile(tile, dc, dst_rect, src_wh):
    src_rect = Rect(src_wh.x, src_wh.y, src_wh.x + src_wh.w - 1, src_wh.y + src_wh.h - 1)
    IF NOT rect_intersects(tile.bounds, src_rect):
        RETURN
    clip = rect_intersect(tile.bounds, src_rect)
    src_h_full = src_rect.y1 - src_rect.y0 + 1
    // 将裁剪区间线性映射回目标屏幕 Y 区间
    clip_w = clip.x1 - clip.x0 + 1
    clip_h = clip.y1 - clip.y0 + 1
    dst_y0 = int( float(clip.y0 - src_rect.y0) / src_h_full * dst_rect.h ) + dst_rect.y0
    dst_y1 = int( float(clip.y1 - src_rect.y0 + 1) / src_h_full * dst_rect.h + 0.5 ) + dst_rect.y0
    local_src = Rect(clip.x0 - tile.bounds.x0, clip.y0 - tile.bounds.y0, clip_w, clip_h)
    proj_dst  = Rect(dst_rect.x0, dst_y0, dst_rect.w, dst_y1)
    blit_dib_bottom_up(tile, dc, proj_dst, local_src)

// 底→顶 DIB 行翻转与 StretchBlit（RVA 0x041B40）
FUNC blit_dib_bottom_up(tile, dc, dst, local_src) -> bool:
    IF tile.dib_bits == NULL: RETURN false
    IF tile.palette != NULL: OS_RealizePalette(dc, tile.palette)
    OS_SetStretchBltMode(dc, COLORONCOLOR /*3*/)
    // DIB 内存原点位于左下角，将顶→底 local_src.y 翻转为底→顶 src_y_dib
    src_y_dib = tile.height - local_src.h - local_src.y
    OS_StretchBlit(
        dc,
        dst.x, dst.y, dst.w, dst.h,
        local_src.x, src_y_dib, local_src.w, local_src.h,
        tile.dib_bits, tile.bitmap_info,
        DIB_RGB_COLORS /*0*/, SRCCOPY /*0xCC0020*/
    )
    RETURN true
```

#### 10.1.7 `block_count >= 2` 多块网格与 8K 原生切片 LRU 流式渲染
```text
// 单元网格绘制（支持上下双块）
FUNC draw_unit_grid(layout):
    y_top0 = layout.vsd_h - layout.orig_y1
    FOR blk IN 0 .. layout.block_count - 1:
        blk_top = y_top0 - blk * layout.strip_len
        FOR r IN 0 .. layout.unit_rows - 1:
            uy0 = blk_top + r * layout.unit_row_pitch
            FOR c IN 0 .. layout.unit_cols - 1:
                ux0 = layout.first_x + c * layout.unit_col_pitch
                draw_rect(ux0, uy0, layout.unit_col_pitch, layout.unit_row_pitch)

// 8K 高清流式叠加：缩放 >= 0.35 时按可见中线裁剪提交纹理
FUNC update_hd_strip_cache(viewport, zoom):
    IF zoom < HD_ZOOM_THRESH: RETURN
    needed = enumerate_visible_strips(viewport)   // (pass, strip_idx)
    FOR key IN needed:
        IF key IN lru_cache[HD_CACHE_MAX]: touch_lru(key)
        ELSE: enqueue_background_decode(key)      // 解码完毕按接缝中线裁剪上传 GPU
```

---

### 10.2 `.avd` 九块 RLE 掩膜编解码器（Encode & Decode）

#### 10.2.1 二进制段头与块布局
```text
CONST AVD_SEG_SIZE     = 128
CONST AVD_PREFIX_25    = "AOI INSP DATA SENTENCE CO" // 脱敏魔数前缀（原 25 字节定长前缀）
CONST AVD_EMPTY_BLOCK  = 5428                         // 空顶层块固定字节数
CONST TAG_BLOCK_ROOT   = 0x0A   // 顶层块 0..8：0..2=PAD p0..2, 3..5=PSR p0..2, 6..8=ReInsp p0..2
CONST TAG_UNIT_TABLE   = 0x0C   // 72 B 单元表 + 嵌套 0x0F（解析器 RVA 0x33A6F0）
CONST TAG_TEMPLATE_ARR = 0x0D   // 48,064 B 模板数组（解析器 RVA 0x15CAA0 + 0x177740）
CONST TAG_MASK_DB      = 0x0E   // 主多边形与 RLE 掩膜库（约占文件 96%）
CONST TAG_EXT_MASK_OBJ = 0x0F   // 0xFE0 B + 0x88 B 扩展掩膜对象（解析器 RVA 0x276E60）
CONST TAG_ITEM_ARR     = 0x11   // 0x38 B (56 B) 项数组（解析器 RVA 0x21B0A0）
CONST TAG_RLE_SPAN     = 0x64   // RLE 水平扫描线子块

// 128 字节段头结构:
//   [0..24]  AVD_PREFIX_25
//   [25..26] "DE"
//   [27]     segment_tag (u8: 0x0A / 0x0C / 0x0D / 0x0E / 0x0F / 0x11 / 0x64)
//   [28..127] 0x00 填充

// 可选版本头（镜像 RVA 0x002120）
FUNC avd_read_version_header(reader) -> i32:
    IF reader.remaining() < 128: RETURN -1
    IF bytes(reader.pos, 12) != "VERSION CODE": RETURN -1   // 不推进游标
    skip spaces after +12, parse decimal integer v
    reader.pos += 128
    RETURN has_digit ? v : 0
```

#### 10.2.2 解码器（读取全部 9 块多边形与 `CODE 0x64` RLE 扫描线）
```text
FUNC decode_avd_all_blocks(avd_bytes, vsd_h) -> (blocks[9], rle_spans[]):
    // 1. 扫描所有顶层 CODE 0x0A 块起始偏移
    root_offsets = []
    scan = 0
    WHILE len(root_offsets) < 16:
        pos = find_marker_128(avd_bytes, TAG_BLOCK_ROOT, scan, len(avd_bytes))
        IF pos < 0: BREAK
        root_offsets.append(pos)
        scan = pos + 128

    // 2. 逐块解析 CODE 0x0E
    FOR bi IN 0 .. min(len(root_offsets), 9) - 1:
        bstart = root_offsets[bi]
        bend   = (bi + 1 < len(root_offsets)) ? root_offsets[bi + 1] : len(avd_bytes)
        c14    = find_marker_128(avd_bytes, TAG_MASK_DB, bstart, bend)
        IF c14 < 0: CONTINUE

        r = Reader(avd_bytes[0..bend], pos = c14 + 128)
        _hdr_a  = r.read_i32_le()
        _skip8  = r.skip(8)
        n_units = r.read_i32_le()
        IF n_units < 0 OR n_units > 10000: CONTINUE

        FOR u IN 0 .. n_units - 1:
            uid = u
            IF avd_read_version_header(r) > 0:
                uid = r.read_i32_le()
            g16 = 0; g12 = 0; g8 = 0
            IF avd_read_version_header(r) > 1:
                g16 = r.read_i32_le()
                g12 = r.read_i32_le()
                g8  = r.read_i32_le()
            n_shapes = r.read_i32_le()
            n_pts    = r.read_i32_le()
            IF n_shapes < 0 OR n_pts < 0 OR n_pts > 4096: BREAK

            pts = [(r.read_i32_le(), r.read_i32_le()) FOR _ IN 0..n_pts-1]
            f32_a, f36_b = r.read_i32_le(), r.read_i32_le()
            IF avd_read_version_header(r) > 3:
                _g864 = r.read_i32_le()
            _p840, _p848 = r.skip(16)
            IF avd_read_version_header(r) > 4:
                _b868 = r.read_u8()

            // 3. 解析该单元挂接的 n_shapes 个形状（新版 CODE 0x64 / 旧版无头）
            FOR s IN 0 .. n_shapes - 1:
                IF peek_avd_prefix(r):
                    r.pos += 128                         // 跳过 CODE 0x64 头
                    IF avd_read_version_header(r) > 0: _sid = r.read_i32_le()
                    IF avd_read_version_header(r) > 1: _s76 = r.read_i32_le()
                    // 外框注意存储顺序为 (x1, y1, x0, y0)
                    x1 = r.read_i32_le(); y1 = r.read_i32_le()
                    x0 = r.read_i32_le(); y0 = r.read_i32_le()
                    nc = r.read_i32_le()                 // RLE 水平扫描线条数
                    IF nc < 0 OR nc > 1_000_000: BREAK
                    _pad = r.read_i32_le()               // 4 B
                    area = r.read_i32_le()               // s44: 掩膜像素面积
                    _s64 = r.read_i32_le()               // 4 B
                    _s68 = r.read_u8()                   // 1 B（合计 13 B 元数据）
                    // 三段独立连续数组：rx0[nc], rx1[nc], ry[nc]，均为小端 i16
                    a_off = r.pos
                    b_off = a_off + nc * 2
                    c_off = a_off + nc * 4
                    FOR k IN 0 .. nc - 1:
                        rx0 = read_i16_le(r.buf, a_off + k * 2)
                        rx1 = read_i16_le(r.buf, b_off + k * 2)
                        ry  = read_i16_le(r.buf, c_off + k * 2)
                        // 转换至单通道顶→底图像坐标
                        img_y = vsd_h - (y0 + i32(ry))
                        rle_spans.append({ x0: x0 + rx0, x1: x0 + rx1, y: img_y, g16, g12 })
                    r.pos += nc * 6
                ELSE:
                    // 旧版无段头格式：16 B bbox + nc + 13 B + nc * 12 B (i32 三元组)
                    r.skip(16)
                    nc = r.read_i32_le()
                    r.skip(13 + nc * 12)
```

#### 10.2.3 坐标映射与条带光栅化
```text
// .avd 坐标 -> 拼接画布坐标
image_x = avd_x + pass_dx[block_idx % 3]
image_y = (vsd_h - avd_y) + pass_dy[block_idx % 3]

FUNC rasterize_strip_mask(spans[], w, h, strip_y0) -> (mask[w*h], active_px_count):
    memset(mask, 0, w * h)
    active_px_count = 0
    y_end = strip_y0 + h
    FOR sp IN spans:
        IF sp.y < strip_y0 OR sp.y >= y_end: CONTINUE
        lx0 = clamp(sp.x0, 0, w - 1)
        lx1 = clamp(sp.x1, lx0, w - 1)
        row = (sp.y - strip_y0) * w
        FOR x IN lx0 .. lx1:
            IF mask[row + x] == 0:
                mask[row + x] = 255
                active_px_count += 1
```

#### 10.2.4 编码器（沙盒受控追加矩形掩膜与 `CODE 0x64` RLE）
```text
FUNC append_avd_rect_mask(rcp_path, block_idx, x0, y0, x1, y1, g16, g12, g8, sandbox_only) -> bool:
    IF NOT (0 <= block_idx < 9): RETURN false
    IF x1 <= x0 + 4 OR y1 <= y0 + 4: RETURN false
    IF sandbox_only AND NOT (contains_ci(rcp_path, "sandbox") OR contains_ci(rcp_path, "_tmp")):
        RETURN false                             // 严格拒绝直接改写原始配方！

    buf = read_file(stem(rcp_path) + ".avd")
    locate block[block_idx] -> CODE 0x0E
    walk all existing n_units units to find max_uid and exact tail offset insert_at
    n_units_off = c14 + 128 + 12

    // 与原版一致：RLE 外接框相对多边形外框内缩 2 px
    bx0 = x0 + 2; by0 = y0 + 2; bx1 = x1 - 2; by1 = y1 - 2
    w_span = bx1 - bx0
    nc     = (by1 - by0) + 1
    IF nc > 32760 OR w_span > 32760: RETURN false

    rec = ByteWriter()
    rec.header128("VERSION CODE 1"); rec.i32(max_uid + 1)
    rec.header128("VERSION CODE 2"); rec.i32(g16); rec.i32(g12); rec.i32(g8)
    rec.i32(1)                                   // n_shapes = 1
    rec.i32(4)                                   // n_pts = 4
    rec.i32(x0, y0); rec.i32(x0, y1); rec.i32(x1, y1); rec.i32(x1, y0)
    rec.i32(0, 0)                                // f32_a, f36_b
    rec.header128("VERSION CODE 4"); rec.i32(0)  // g864
    rec.i32(0, 0, 0, 0)                          // p840, p848
    rec.header128("VERSION CODE 5"); rec.u8(0)   // b868

    // Shape 0: CODE 0x64 RLE 水平扫描线记录
    rec.header128(AVD_PREFIX_25 + "DE", tag=0x64)
    rec.header128("VERSION CODE 1"); rec.i32(1)  // sid
    rec.header128("VERSION CODE 2"); rec.i32(-1) // s76
    rec.i32(bx1, by1, bx0, by0)                  // 注意 (x1,y1,x0,y0) 顺序
    rec.i32(nc)
    rec.i32(0)                                   // pad
    rec.i32((w_span + 1) * nc)                   // s44 面积
    rec.i32(0)                                   // s64
    rec.u8(0)                                    // s68
    FOR row IN 0 .. nc - 1: rec.i16(0)           // rx0[row]
    FOR row IN 0 .. nc - 1: rec.i16(w_span)      // rx1[row]
    FOR row IN 0 .. nc - 1: rec.i16(row)         // ry[row]

    // 写回：仅递增 n_units 并插入 rec，前后字节逐字节不变
    out = buf[0 .. insert_at] + rec + buf[insert_at .. end]
    write_i32_le(out, n_units_off, n_units + 1)
    RETURN write_file(avd_path, out)
```
> **往返验证结论**：向沙盒克隆副本的 Block 0 追加矩形掩膜后，未修改的基准引擎直接加载即触发新掩膜内检出增量（Block 0 `311->312`、总多边形 `1074->1075`、`CODE 0x64` `3270->3271`，PAD `NG 371 -> NG 373`），原始目录 SHA-256 保持零变化。

---

### 10.3 二进制与文本配方解析器全集（22 类文件）

#### 10.3.1 定长几何与直方图解析器
```text
// 1. .sin (308 B) — 条带与单元网格几何
IF len(sb) >= 308 AND sb[0x50..0x5E] == "VERSION CODE 1":
    block_count    = i32_le(sb, 0x04)
    strip_len      = i32_le(sb, 0x08)
    unit_cols      = i32_le(sb, 0x0C)
    unit_rows      = i32_le(sb, 0x10)
    unit_col_pitch = i32_le(sb, 0x14)
    unit_row_pitch = i32_le(sb, 0x18)
    first_x        = i32_le(sb, 0x20)
    first_y        = i32_le(sb, 0x24)
    orig_x0        = i32_le(sb, 0x28)
    orig_y0        = i32_le(sb, 0x2C)
    orig_x1        = i32_le(sb, 0x40)
    orig_y1        = i32_le(sb, 0x44)
    cols_per_pass  = [i32_le(sb, 0x100 + i*4) FOR i IN 0..11]
    pass_count     = clamp(i32_le(sb, 0x130), 0, 12)
    ASSERT (orig_y1 - orig_y0 == strip_len) AND (sum(cols_per_pass) == unit_cols)

// 2. .ipd (192 B) — 12 组通道边界（8192*p 虚拟坐标）
IF len(ib) >= 192:
    FOR p IN 0..11:
        pass_bounds[p] = { start_x: i32(ib, p*16+0), start_y: i32(ib, p*16+4),
                           end_x:   i32(ib, p*16+8), end_y:   i32(ib, p*16+12) }

// 3. .vsd (256 B) — 虚拟画布尺寸
IF len(vb) >= 124 AND vb[0x6C..0x7A] == "VERSION CODE 1":
    vsd_w = i32_le(vb, 0x54) + 1   // 典型 2 通道 16384，3 通道 24576
    vsd_h = i32_le(vb, 0x58) + 1   // 典型 60000

// 4. .histo (12 B) — 直方图偏置与参考灰度
IF len(hb) >= 8:
    histo_offset = i32_le(hb, 0x00)
    histo_ref_gv = i32_le(hb, 0x04)
    psr_ref_gv   = (len(hb) >= 12) ? i32_le(hb, 0x08) : 0

// 5. .set (88 B) — 光学模式配置（ModeA / ModeB / ModeC）
raw_words = [u32_le(data, i*4) FOR i IN 0..min(len(data)/4, 22)-1]
```

#### 10.3.2 定长二进制参数清单（跨 11 机种逐字节校验，无加密）
| 扩展名 | 字节数 | 读写入口（RVA） | 已核验结构 / 反面分支 |
|---|---:|---|---|
| `.tol` / `.tol_bot` | `2,873 B` | `0x0238D0` / `0x024300` | 由 `bot_side_flag` 切换后缀；头部 4×`i32` 保留后连续序列化 `obj+0x13C..`（含 `0x168/0x16C/0x174/0x178/0x16C` 交换序） |
| `.tol_PSR` | `2,676 B` | `0x02CA50` / `0x02CD50` | 起始 `128 B` `"VERSION CODE 1"` + 严格字段序（见下） |
| `.Open_Tol` | `672 B` | `0x087100` / `0x0880B0` | 开路检测公差小端结构体（边界：逐字段业务名未完全标注） |
| `.par` / `.par_bot` | `1,641 B` | `0x01A740` / `0x01AE50` | 由 `bot_side_flag` 切换后缀；起自 `obj+0x11C(284)`，含 `u8` 布尔位 `obj+0x134(308)` |
| `.prm_PSR` | `740 B` | `0x201AD0` / `0x201FA0` | 防焊参数结构体；读前将 `obj[87]=obj[96]=0`，读入 18×`i32` 后映射 `obj[77]` 等并调子反序列化 `0x1EAE10` |
| `.bump` | `1,020 B` | `0x060870` / `0x060F90` | 凸点参数，按非单调成员偏移顺序（`+312,320,328,336,308,344,348,300,296,304,316,324,340,352,356,292,332,...`）逐 `i32` 写出 |
| `.pos` | `570 B` | — | 定位数据定长结构体（**未展开边界**：待接入独立编辑器） |
| `.ThreadSetting` | `80 B` | `0x31EB90` / `0x31EE70` | 仅在 `pass_count >= 2` 时启用；加载前设默认值 `this[62,64,73]=0, this[63,65,74]=1`，顺序读取 `20×i32` |
| `.Unitorg` | `32 B` | — | 单元原点标定（**未展开边界**：待接入独立编辑器） |
| `.aic` | `218 B` | — | 辅助检查配置（**未展开边界**：待映射字段） |
| `.igd` | `96 B` | — | 图像引导边界表，对应 `DLG 178`（最多 12 子图 `Left/Right`） |
| `.ctt` | `164 B` | — | 焊盘触发距/拉伸二进制配置 |
| `.ctt_PSR` | `144 B` | — | 防焊触发距/拉伸二进制配置 |
| `.ctt_ReInsp` | `96 B` | — | 复检触发距/拉伸二进制配置 |

##### `.tol_PSR` 精确序列化字段序列（`RVA 0x02CA50`）
```text
FUNC serialize_tol_PSR(obj, path):
    // 打开二进制写流，写入 128 B 头部（标志位 36865 = 0x9001: write + versioned）
    write_header128("VERSION CODE 1")
    write_i32(obj+232, obj+236, obj+240, obj+244, obj+248, obj+252)
    write_i32(obj+264, obj+272, obj+268, obj+276)      // 注意 268/272 交叉顺序
    write_i32(obj+256, obj+260, obj+280, obj+284)
    write_u8 (i32(obj+288) != 0)                       // 1 字节布尔压缩
    write_i32(obj+292, obj+296, obj+300, obj+304, obj+308)
    write_i32(obj+316, obj+312)                        // 注意 312/316 交叉顺序
    write_i32(obj+324, obj+320, obj+328)               // 注意 320/324 交叉顺序
    // 注：文件总长 2,676 B，后续区段由关联子对象连续追加序列化
```

#### 10.3.3 ASCII 文本扩展配方解析与沙盒回写（`.tol_exp` / `.ctt1` / `.prm_PSR1`）
```text
// .tol_exp (CRLF 键值行 "Key:Value") — 共 17 个已知键
KEYS_TOL_EXP = [
    "PSR Pattern maskII Enable",
    "Scratch Level", "Scratch Size", "Scratch mask Size",
    "Ext5 Enable",
    "Bright Pit Level", "Bright Pit Size",
    "Pit Level", "Pit Size",
    "Discolor Level", "Discolor Size",
    "Open Level", "AbsGV", "AMM", "RelativeSpec(RS)",
    "AbsOpen MinGV", "AbsOpen MaxGV"
]

// .ctt1 (4 行制表符分隔文本) 与 .prm_PSR1 (1 行)
// 格式: "<Name> TriggerDist : <i32>\t  Inner Stretching : <f32>\tOuterStretching : <f32>\r\n"
// 行前缀匹配: "Normal", "LPR", "PSR", "Slot"（.prm_PSR1 为 "PSR ReInsp"）

FUNC save_text_or_thread_recipe(rcp_path, rec, sandbox_only) -> bool:
    IF sandbox_only AND NOT (contains_ci(rcp_path, "sandbox") OR contains_ci(rcp_path, "_tmp")):
        RETURN false
    write_crlf_kv_file(stem(rcp_path) + ".tol_exp", rec)
    write_ctt_rows(stem(rcp_path) + ".ctt1", rec)
    IF exists(stem(rcp_path) + ".prm_PSR1"): write_psr_reinsp_row(...)
    write_20_i32_le(stem(rcp_path) + ".ThreadSetting", rec.thread_settings[0..19])
```

---

### 10.4 直方图、水平剖面、奇偶列均值、参考灰度与基础算子库

#### 10.4.1 统计量、水平剖面与奇偶列均值计算
```text
FUNC compute_image_stats(pixels, w, h, row_y) -> Stats:
    hist[0..255] = 0
    min_gv = 255; max_gv = 0; sum = 0; sampled = 0

    // 自适应步长采样：保证 16Kx16K 超大图仍可实时更新
    total = i64(w) * i64(h)
    stride = 1
    IF total >  4_000_000: stride = 2
    IF total > 16_000_000: stride = 4

    FOR y IN range(0, h, stride):
        row = y * w
        FOR x IN range(0, w, stride):
            v = pixels[row + x]
            hist[v] += 1
            min_gv = min(min_gv, v)
            max_gv = max(max_gv, v)
            sum += v
            sampled += 1
    avg_gv = (sampled > 0) ? float(sum) / sampled : 0.0

    // 水平剖面采样（固定长度 profile_cap，等距重采样至整行）
    ry = clamp(row_y, 0, h - 1)
    plen = min(w, len(profile))
    FOR i IN 0 .. plen - 1:
        x = (w > plen) ? (i * w) / plen : i
        profile[i] = pixels[ry * w + x]

    // 精确奇偶列均值（遍历完整宽度 w，避免 8192 宽条带降采样丢奇数像素导致 odd_avg=0.0）
    half = w / 2
    sum_le = sum_lo = sum_re = sum_ro = 0
    cnt_le = cnt_lo = cnt_re = cnt_ro = 0
    FOR x IN 0 .. w - 1:
        v = pixels[ry * w + x]
        IF x < half:
            IF (x & 1) == 0: sum_le += v; cnt_le += 1
            ELSE:            sum_lo += v; cnt_lo += 1
        ELSE:
            IF (x & 1) == 0: sum_re += v; cnt_re += 1
            ELSE:            sum_ro += v; cnt_ro += 1
    left_even_avg  = float(sum_le) / max(cnt_le, 1)
    left_odd_avg   = float(sum_lo) / max(cnt_lo, 1)
    right_even_avg = float(sum_re) / max(cnt_re, 1)
    right_odd_avg  = float(sum_ro) / max(cnt_ro, 1)
```

#### 10.4.2 参考灰度与上下阈值线几何映射
```text
// 直方图区（宽 H_W, 高 H_H）：横轴 GV ∈ [0, 255]
x_ref   = (clamp(ref_gv,   0, 255) / 255.0) * H_W    // 洋红竖线 (Refence GV)
x_upper = (clamp(upper_gv, 0, 255) / 255.0) * H_W    // 黄线（启用 Upper threshold 时显示）
x_lower = (clamp(lower_gv, 0, 255) / 255.0) * H_W    // 黄线（启用 Lower threshold 时显示）
// 若启用 Offset 校准显示：eff_ref = clamp(ref_gv + offset_gv, 0, 255)

// 剖面图区（宽 P_W, 高 P_H）：纵轴 GV ∈ [0, 255]（底=0，顶=255）
y_ref   = (1.0 - clamp(ref_gv,   0, 255) / 255.0) * P_H
y_upper = (1.0 - clamp(upper_gv, 0, 255) / 255.0) * P_H
y_lower = (1.0 - clamp(lower_gv, 0, 255) / 255.0) * P_H
```

#### 10.4.3 `SimdImg` 7+1 基础二维原语（替代闭源 SIMD 库）
全程序仅依赖以下 7 个图像处理原语 + 1 个内存清零原语 + 2 个无损压缩原语：
```text
1. SimdImg_Zero8u(dst, len)                  : 字节块清零
2. SimdImg_Set8u(dst, step, w, h, val)       : 矩形 ROI 填充常量 val
3. SimdImg_Erode3x3(src, dst, w, h)          : dst[y,x] = min(src[clamp(y+dy), clamp(x+dx)]), dy,dx ∈ {-1,0,1}
4. SimdImg_Dilate3x3(src, dst, w, h)         : dst[y,x] = max(src[clamp(y+dy), clamp(x+dx)]), dy,dx ∈ {-1,0,1}
5. SimdImg_ErodeGeneric(src, dst, mask, sz)  : 任意核大小就地腐蚀（8u_C1IR）
6. SimdImg_DilateGeneric(src, dst, mask, sz) : 任意核大小就地膨胀（8u_C1IR）
7. SimdImg_Median3x3(src, dst, w, h)         : 3x3 邻域排序网络/插入排序取中值 win[4]
8. SimdImg_RotateCenter(src, dst, w, h, deg) : 反向映射：
     rad = -deg * PI / 180; cx = (w-1)*0.5; cy = (h-1)*0.5
     sx = round((x-cx)*cos(rad) - (y-cy)*sin(rad) + cx)
     sy = round((x-cx)*sin(rad) + (y-cy)*cos(rad) + cy)
     dst[y,x] = in_bounds(sx, sy) ? src[sy, sx] : 0
9. Codec_Compress / Codec_Uncompress         : 通用无损压缩（zlib 语义）
```

#### 10.4.4 白盒局部偏差候选检出与 Oracle 对齐（原型算法层）
```text
FUNC detect_candidates_in_strip(gray, w, h, strip_y0, spans[], bright_lvl, dark_lvl, min_area):
    b_thr = clamp(bright_lvl, 12, 240)
    d_thr = clamp(dark_lvl,   12, 240)
    hit[0..w*h-1] = 0
    // 仅在 CODE 0x64 RLE 有效掩膜扫描线内执行局部均值偏差判定
    FOR sp IN spans IF strip_y0 <= sp.y < strip_y0 + h:
        lx0 = clamp(sp.x0, 0, w-1); lx1 = clamp(sp.x1, lx0, w-1)
        IF lx1 - lx0 < 4: CONTINUE
        mean_gv = mean(gray[sp.y - strip_y0, lx0..lx1])
        FOR x IN lx0 .. lx1:
            gv = gray[sp.y - strip_y0, x]
            IF gv - mean_gv >= b_thr: hit[ly, x] = 1   // bright_pit
            ELIF mean_gv - gv >= d_thr: hit[ly, x] = 2 // dark_pit
    // 显式栈 4 连通域聚类（单团块上限 4,000 px 防爆炸）
    FOR each unvisited hit pixel (sx, sy) with kind k:
        flood_fill_4conn_stack -> bbox(bx0, by0, bx1, by1), area
        IF area >= max(2, min_area): emit AlgoDefect(bx0, strip_y0+by0, bx1, strip_y0+by1, area, k)

// 与基准引擎结果比对（Y 轴翻转后中心距容差匹配）
FUNC compare_with_oracle(native[], oracle[], strip_h, tol_px) -> (matched, oracle_only, native_only):
    FOR nd IN native:
        match first unused od IN oracle where:
            iy0 = strip_h - od.y1; iy1 = strip_h - od.y0
            |center_x(nd) - center_x(od)| <= tol_px AND |center_y(nd) - center_y(iy)| <= tol_px
```

---

### 10.5 完整 Pad / PSR / ReInsp / Open 检测管线与 14 级缺陷优先级归并

#### 10.5.1 总控调用链与多模式/多相机组调度
```text
// 1. 主检测入口: Pad / PSR（RVA 0x378310）
FUNC run_inspection_main(ctx, side_a2, flag_a3):
    reset_defect_collector(ctx + 108224)
    reset_stage_counters(ctx + 109984)
    timer_start(GLOBAL_TIMER)
    sub_count = get_sub_image_count(ctx + 3488)
    cam_group = global_cam_group_mode            // 1 / 2 / 4 头相机组

    IF global_insp_mode == 2:                    // 模式 2：逐子图准备后按指定 side 强制 flag=1
        FOR i IN 0 .. sub_count - 1:
            IF global_multi_side_flag: prep_buffers_by_side(ctx, side_a2)   // RVA 0x34D340
            ELSE:                      prep_buffers_default(ctx)            // RVA 0x3556E0
            IF i >= ctx.total_image_num: log("Sub image num is bigger than total image number"); CONTINUE
            dispatch_sub_heads(ctx, i, i, side_a2, 1, cam_group)
    ELIF global_insp_mode != 0:                  // 模式 1：先一次准备，随后强制 side=1, flag=1（头 0）
        prep_buffers_default(ctx)
        FOR j IN 0 .. sub_count - 1:
            IF j >= ctx.total_image_num: log(...); CONTINUE
            dispatch_sub_heads(ctx, j, j, primary_side=1, 1, cam_group)
    ELSE:                                        // 模式 0：标准逐子图准备并按入参 side_a2/flag_a3 调度
        FOR k IN 0 .. sub_count - 1:
            IF global_multi_side_flag: prep_buffers_by_side(ctx, side_a2)
            ELSE:                      prep_buffers_default(ctx)
            IF k >= ctx.total_image_num: log(...); CONTINUE
            dispatch_sub_heads(ctx, k, k, side_a2, flag_a3, cam_group)

    elapsed_ms = timer_stop_ms(GLOBAL_TIMER)
    ctx.SetModifiedFlag(false)

FUNC dispatch_sub_heads(ctx, sub_i, sub_j, side, flag, cam_group):
    run_block_inspection(ctx, sub_i, sub_j, side, flag, head=0)  // RVA 0x373C50
    IF cam_group == 2:
        run_block_inspection(ctx, sub_i, sub_j, side, flag, head=1)
    IF cam_group == 4:
        run_block_inspection(ctx, sub_i, sub_j, side, flag, head=1)
        run_block_inspection(ctx, sub_i, sub_j, side, flag, head=2)
        run_block_inspection(ctx, sub_i, sub_j, side, flag, head=3)

// 2. 辅助/分面检测入口（RVA 0x354810）
FUNC run_inspection_aux(ctx, side_idx /*0=Pad, 1=PSR, 2=ReInsp*/):
    reset_collector_and_timer()
    bind_sub_modules(bank_0[0], g_tol, g_par)    // RVA 0x0CDE80
    bind_sub_modules(bank_1[0], g_tol, g_par)
    bind_sub_modules(bank_2[0], g_tol, g_par)
    FOR i IN 0 .. sub_count - 1:
        prep_buffers_by_side(ctx, side_idx)
        selected_bank = (side_idx == 1) ? bank_0 : (side_idx == 2) ? bank_2 : bank_1
        run_side_inspector(selected_bank[i], row_ptrs(ctx.frames[i]), i, i, selected_bank, flag)

// 3. ReInsp 单子图复检入口（RVA 0x389920）
FUNC run_reinsp_single(ctx, sub_idx, ref_idx, side_u8, flag):
    reset_collector_and_timer()
    IF sub_idx >= total_strip_count: log("Sub image num is bigger than total image number"); RETURN
    prep according to global_insp_mode (same 0 / 1 / 2 branching as RVA 0x378310)
    dispatch_sub_heads(ctx, sub_idx, ref_idx, side_u8, flag, cam_group)
```

#### 10.5.2 检测前缓冲准备与 `CBlockPitch` 广播（`RVA 0x3556E0` / `0x34D340`）
```text
FUNC prep_buffers_by_side(ctx, side):
    bind_strip_info(g_strip_info, ctx.cfg_a, side)
    reset_caches(g_align, g_pos, g_cam_data)
    IF g_opt.low_mem_mode:
        g_mem_pool.offset += ctx.rows_per_block * (ctx.strip_h - g_opt.cached_rows)
    IF side == 1: bind_pad_models(g_pad_tol, g_pad_par)
    ELIF side == 2: bind_reinsp_models(g_reinsp_cfg)
    ELIF side == 0: bind_psr_models(g_psr_tol, g_psr_par, g_optional_ext)
    // 将主通道 CBlockPitch 结构体（含 3×48 B 数组）复制广播至全部通道（1 / 2 / 4 相机头）
    master_pitch = ctx.bank_0[0].block_pitch
    FOR p IN 0 .. global_pass_count - 1:
        copy_block_pitch_to(ctx.bank_0[p], ctx.bank_1[p], ctx.bank_2[p], master_pitch)
        IF cam_group == 2: copy to ctx.head1_banks[0..2][p]
        IF cam_group == 4: copy to ctx.head1..3_banks[0..2][p]
```

#### 10.5.3 单块对位门禁与 11 子检测模块绑定（`RVA 0x373C50` / `0x0CDE80`）
```text
FUNC bind_sub_modules(unit_ctx, tol_ptr, par_ptr):    // RVA 0x0CDE80
    unit_ctx.tol = tol_ptr
    unit_ctx.par = par_ptr
    init_module_slot(unit_ctx[6])                     // 基础边缘/轮廓参数
    bind(unit_ctx[30], tol_ptr, par_ptr)              // Surface / 表面子模块
    bind(unit_ctx[8],  tol_ptr, par_ptr)              // Position / 对位子模块
    bind(unit_ctx[16], tol_ptr, par_ptr)              // Fence / Ext1..12 子模块
    bind(unit_ctx[14], tol_ptr, par_ptr)              // Lead / Pattern 子模块 A
    bind(unit_ctx[18], tol_ptr, par_ptr)              // ViaHole / LaserViaHole A
    bind(unit_ctx[21], tol_ptr, par_ptr)              // ViaHole / LaserViaHole B
    bind(unit_ctx[22], tol_ptr, par_ptr)              // Lead / Pattern 子模块 B
    bind(unit_ctx[27], tol_ptr, par_ptr)              // ExtPM / 扩展掩膜子模块
    bind(unit_ctx[10], tol_ptr, par_ptr)              // SPM / PSR 掩膜子模块 A
    bind(unit_ctx[11], tol_ptr, par_ptr)              // SPM / PSR 掩膜子模块 B

FUNC run_block_inspection(ctx, sub_i, sub_j, side, flag, head):  // RVA 0x373C50
    // Step 1: 按 head (0/1/2/3) 绑定 3 组银行对象并应用对应 tol/par
    bind_bank_pair(head_banks[head], side_tol[head], side_par[head])
    // Step 2: 几何前置校验门禁（任意门禁失败即中止本块并输出错误日志）
    IF missing(current_strip_position):   ABORT("Strip position of now image is required.")
    IF missing(first_strip_position):     ABORT("Strip position of first image is required.")
    IF NOT overlap_calibrated():          ABORT("IP setting is required.")
    // Step 3: 原点核验与旋转角校验
    IF side == PSR AND origin_invalid():  ABORT("PSR VS Origin-Point Error!!")
    IF side == PAD AND origin_invalid():  ABORT("Pad VS Origin-Point Error!!")
    IF |measured_angle - teach_angle| > angle_limit:
        ABORT("Angle Error (Angle:%d, Teach Angle:%d)")
    // Step 4: 执行核心不良检出引擎（RVA 0x0F4B10）与线宽测量（RVA 0x160FA0）
    run_core_defect_engine(unit_ctx, frame_ptrs, sub_i, sub_j, params...)
```

#### 10.5.4 核心不良检出引擎阶段全景（`RVA 0x0F4B10` & `0x160FA0`）
> **未展开边界声明**：`RVA 0x0F4B10`（5,026 行反编译）与 `RVA 0x160FA0`（1,066 行反编译）已完成入口、参数绑定、字符串与外部调用面审计；以下给出经实证确认的阶段序列与检出域清单，各子检测器内部像素级迭代系数将在后续专项反编译中逐一固化。

```text
FUNC run_core_defect_engine(unit_ctx, frame, sub_i, sub_j, ...):
    // 阶段 A: 条带级对位与旋转/平移超限拦截
    IF no_strip_position_boxes:           ABORT("Lack of Strip position box")
    IF |strip_shift| > translation_limit: ABORT("Strip translation limit error")
    IF |strip_angle| > rotation_limit:    ABORT("Strip rotation limit error")
    IF missing_unit_position_boxes:       LOG("Image %d, lack of UNIT POSITION boxes")
    IF opt_near_unit_only AND NOT near_target(unit):
        SKIP("Not inspected, Option-Near unit inspection")

    // 阶段 B: 图像预处理与局部几何校正
    optional SimdImg_Median3x3 (noise suppression)
    optional SimdImg_RotateCenter (fine angle/warpage correction)
    optional Tip Cutting & SR Edge Cutter clipping

    // 阶段 C: 多层区域检测模块分发（受 .ThreadSetting 队列与各模块 Enable 控制）
    FOR each enabled inspection layer IN:
        1.  Surface / Edge line          : 表面亮度偏差与边缘轮廓缺损
        2.  SPM I / SPM II (Sub-pixel)   : 子像素级 Pit / Discolor / Scratch / Open / 蚀刻因子
        3.  LPR (Guard / Low-Pressure)   : 导引/保护区异物、露铜、欠刻
        4.  PSR Mask 1 / 2               : 防焊开窗与偏移（含 PSR Alignment）
        5.  PSR Ptn Mask 1 / 2           : 防焊图形覆盖/缺失（Missing SR / Foreign material / Scratch）
        6.  Fence Mask — Zero Paint      : 零涂覆区防污
        7.  Fence Mask — Pattern         : 图形区 Open / Short / RShort / Missing / Bridge
        8.  Fence Mask — Ground / Ground1: 接地铜箔 FM_Ground / FM_Ground1 insp & dsc insp
        9.  Fence Mask — Routing         : 走线区开短路与宽度异常
        10. Fence Mask — Gold tab        : 金手指缺镀/污染/划伤（No plating / Pit / Scr）
        11. Fence Mask — Marking         : 丝印/标识区异常
        12. Fence Mask — Epoxy           : 封胶区异物/溢胶
        13. Fence Mask — Ext1..Ext12     : 12 组扩展围栏（ReExt1..12, ReExt*Open, FM_ReExt* insp, Trigger）
        14. Bump SPM & Morpholog         : 凸点偏移、最大/最小直径、种子生长形态学、Tipcutting
        15. Via Hole / Laser Via Hole    : 亮孔/暗孔/偏心/内外部亮度比/环宽/最小半径
        16. Warpage & Cross Alignment    : 翘曲补偿与十字对位修正
        17. Top Open Insp / ReInsp Open  : 绝对灰度开路检查 (AbsOpen MinGV..MaxGV / AMM / RS)
    DO:
        run_layer_detector -> emit raw candidate defect boxes (local coords + code)
        record_defect_box(...)            // RVA 0x2402E0

    // 阶段 D: 线宽 / 线距 / 最小最大宽度测量（RVA 0x160FA0）
    measure_minmax_lead_width():
        // 输出格式化键: "B%02dR%02dC%02d-F%02dM%02dLeadWidth" / "Lead out(W)" / "Width"
        // 同步输出 Short / RShort / Missing / Scratch / Discolor 报表键
        IF measured_w < spec_min OR measured_w > spec_max:
            record_defect_box(..., code="MMW")
```

#### 10.5.5 缺陷框偏移、外扩 `±10 px`、重叠去重与 Block 汇总（`RVA 0x2402E0`）
```text
FUNC record_defect_box(collector, rect_inout[4], tag_str, pass_idx):
    // 1. 计算全局水平中心（用于 Block 归组）
    cy = int( (rect[1] + rect[3]) * 0.5 )
    cx = int( (rect[0] + rect[2]) * 0.5 + pass_idx * global_pass_width )

    // 2. 强制四周外扩 ±10 px（提升人工复核框可见度）
    rect[0] -= 10; rect[1] -= 10
    rect[2] += 10; rect[3] += 10

    // 3. 容量检查与重叠去重（容差 tol_a=2, tol_b=-2）
    IF collector.defect_count >= collector.max_defects:
        RETURN
    is_dup = check_overlap_dedup(collector, rect, pass_idx, tol_a=2, tol_b=-2)  // RVA 0x23FFF0
    IF collector.dedup_enabled AND is_dup:
        // 恢复传入局部坐标后返回
        restore_local_x(rect, pass_idx); RETURN

    // 4. 写入缺陷条目数组
    idx = collector.defect_count
    collector.rects[idx]      = rect
    collector.pass_ids[idx]   = pass_idx
    collector.labels[idx]     = tag_str

    // 5. 按配置决定计数口径：按 Block 聚类去重 OR 按缺陷总数
    IF collector.group_by_block:
        IF cx != 0 AND cy != 0 AND collector.block_w > 0 AND collector.block_h > 0:
            bx = cx / collector.block_w
            by = cy / collector.block_h
        ELSE:
            bx = 0; by = 0
        IF (bx, by) NOT IN collector.blocks[0 .. block_count - 1]:
            IF collector.block_count < collector.max_defects - 1:
                collector.blocks[collector.block_count] = (bx, by)
                collector.block_pass[collector.block_count] = pass_idx
                collector.block_count += 1
        format_status("Blocks : %d", collector.block_count)
    ELSE:
        format_status("Defects : %d", collector.defect_count)

    // 6. 如启用内存抓图，裁剪缺陷 ROI 存入复判缩略图缓冲（RVA 0x23EF60）
    IF global_save_reject_img AND opt_save_in_memory:
        store_reject_thumbnail(collector.thumb_pool, idx + 1, collector.frames[pass_idx], rect)

    collector.defect_count += 1
    // 返回前将传入框恢复为单通道局部 X 坐标（减去 pass_idx * global_pass_width）
    rect[0] -= pass_idx * global_pass_width
    rect[2] -= pass_idx * global_pass_width
```

#### 10.5.6 14 级缺陷优先级归并（`DLG 173` 代码 `a..n`）
```text
CONST PRIORITY_ORDER = [
    ( 1, 'a', "Short"),
    ( 2, 'b', "Pit, discolor, scratch"),
    ( 3, 'c', "Missing metal on finger"),
    ( 4, 'd', "Shrinkage (over etching)"),
    ( 5, 'e', "No plating"),
    ( 6, 'f', "Missing SR, SR foreign material, SR scratch"),
    ( 7, 'g', "Pattern open"),
    ( 8, 'h', "Missing or excessive metal on pattern"),
    ( 9, 'i', "Missing through hole"),
    (10, 'j', "Through hole shift"),
    (11, 'k', "Pin hole on wide pattern"),
    (12, 'l', "SR crack"),
    (13, 'm', "Solder ball shift"),
    (14, 'n', "SPM position error"),
]

FUNC merge_unit_representative_defect(unit_defects[]) -> (code, label):
    // 当启用“仅显示区域代表不良”选项时，取 priority_rank 数值最小者（1 为最高）
    IF empty(unit_defects): RETURN (OK)
    RETURN argmin(unit_defects, key = d -> priority_rank(d.code))
```

---

### 10.6 Teach Mode（DLG 111）完整状态机、20 模式显隐表与编辑/保存分发

#### 10.6.1 进入示教与双内存路径构造（`RVA 0x35D950` / `0x35E2A0` / `0x2E0450` / `0x2E0E30`）
```text
FUNC enter_teach_mode(ctx, pass_idx, arg3, side /*0=PSR, 1=Pad, 2=ReInsp*/):
    IF ctx.busy_guard != 0 AND NOT confirm_abort_busy(): RETURN
    stop_live_if_active(ctx)
    prep_buffers_by_side(ctx, side)
    log("Enter teach mode")

    IF g_opt.low_mem_mode:   // 动态核验: DLG 195 控件 1547 "Circulate buffer on teach" -> g_Option+0x28 (独立于配方 .opt 312B; 默认 1 @ 0x24D68C, 唯一写入 0x24CB50->0x24CD89)
        // 低内存路径：临时释放相邻槽位 pass_next = (pass_idx + 1) % total_passes
        copy_h = min(g_opt.cached_rows * ctx.rows_per_block, ctx.strip_h)
        IF total_passes > 1:
            next_p = (pass_idx + 1) % total_passes
            destroy_and_null(ctx.frames[next_p])
        tmp_buf = copy_pixels(ctx.frames[pass_idx], rows=copy_h, w=ctx.strip_w)
        // 调用低内存构造 RVA 0x2E0E30 (0x2E13B0..0x2E13E1)：仅赋值 pane[0]=tmp_buf, 硬编码 pane[1]=NULL（pane[2]未初始化）, pane_count=3!
        // 动态验证确认：这正是多通道模式下 Teach 中/右栏渲染纯 #F0F0F0 灰底的真实根因；在 0x24CB50 返回后仅于内存置 Option+0x28=0 即可恢复走 0x2E0450。
        teach_dlg = TeachForm_Ctor_LowMem(ctx, pass_idx, tmp_buf, total_passes, ...)
        teach_dlg.DoModal()
        sync_overlays_back_to_passes(ctx)
        destroy(tmp_buf)
        IF total_passes > 1: reallocate(ctx.frames[next_p])
    ELSE:
        // 标准全内存路径：RVA 0x2E0450
        IF all_pass_flag:
            pane_count = total_passes
            FOR i IN 0 .. total_passes - 1: teach.panes[i] = ctx.frames[i]
            teach.secondary_pane = NULL
        ELSE:
            pane_count = 1
            teach.panes[0] = ctx.frames[pass_idx]
            teach.secondary_pane = (pass_idx == 0) ? ctx.frames[1] : ctx.frames[0]
        teach_dlg = TeachForm_Ctor_FullMem(ctx, pass_idx, ctx.frames, pane_count, ...)
        teach_dlg.DoModal()
        IF teach_dlg.modified AND g_opt.auto_save_mask:
            rebuild_side_preview(ctx.preview, ctx.frames[pass_idx], side)
```

#### 10.6.2 画布重绘与缩放/重采样循环（`RVA 0x2E1D30` / `0x2E9600`）
```text
// 画布重绘（RVA 0x2E1D30）
FUNC teach_on_paint(teach, dc):
    FOR v IN 0 .. teach.pane_count - 1:          // offset +5312
        tile_list = teach.panes[v]               // offset +544
        // Guard 4: 若某栏 tile_list 为 NULL，旧版保护跳过位图绘制，仅保留矢量黄/红/蓝覆盖层
        IF tile_list != NULL:
            draw_tiled_image(tile_list, dc, pane_dst[v], pane_src[v])
    draw_vector_overlays(teach, dc)              // RVA 0x2E3990：含 ±7 px 编辑控制点手柄

// 缩放/重采样循环（RVA 0x2E9600）
FUNC teach_zoom_resample(teach, target_rect):
    IF teach.dual_tile_mode != 0:
        IF teach.active_pass != 0:
            idx = teach.ring_idx % 4
            refresh_and_invalidate(teach.sub_views[idx])
            teach.ring_idx = (teach.ring_idx + 1) % 4
        RETURN
    // 最近邻逆映射重采样（尺寸 = 2 * view_w x 2 * view_h）
    inv_sx = 1.0 / scale_x
    inv_sy = 1.0 / scale_y
    dst_w = 2 * teach.half_view_w
    dst_h = 2 * teach.half_view_h
    FOR i IN 0 .. dst_h - 1:
        sy = int(i * inv_sy + origin_y + 0.5)
        IF NOT (0 < sy < src.height - 5): CONTINUE
        FOR j IN 0 .. dst_w - 1:
            sx = int(j * inv_sx + origin_x + 0.5)
            IF NOT (0 < sx < src.width - 5): CONTINUE
            dst[i][j] = src[sy][sx]              // 四舍五入最近邻 + 5 px 安全边距
    invalidate_canvas(teach.hwnd)
```

#### 10.6.3 模式下拉（`ComboBox 1020`）选择变更与 20 模式显隐表（`RVA 0x314DC0` / `0x2DB1C0` / `0x2FDA30`）
```text
// 消息入口: WM_COMMAND (CBN_SELCHANGE=1, ID=1020) -> RVA 0x314DC0
FUNC teach_on_mode_selchange(teach):
    teach.UpdateData(SAVE=true)
    IF current_layer_has_no_objects():
        CB_SETCURSEL(ctl=1020, index=0)
        state.set_mode(0); state.set_submode(0)
    ELSE:
        mode = CB_GETCURSEL(ctl=1020)            // 0..19
        state.set_mode(mode); state.set_submode(0)
    update_teach_mode_ui(teach)                  // RVA 0x2FDA30
    update_teach_enable_flags(teach, false)      // RVA 0x2F0620
    IF state.mode == 2 /*Surface*/:
        populate_3_edit_boxes(teach.surface_vals[state.submode])
    ELSE:
        populate_3_edit_boxes(teach.mode_vals[state.mode])
    teach.UpdateData(SAVE=false)
    teach.redraw_all()

// 显隐重置（RVA 0x2DB1C0）: 首先将全部 166 个动态控件设为 SW_HIDE (0)
// 永久常驻控件（不在 166 隐藏列表中）:
//   画布 1006, 模式下拉 1020, Swap Image 1722, Teached objects 1024/1052,
//   底排按钮 Del 1017 / Sel all 1763 / Ok 1018 / Cancel 1019 / Save 1055 / Del all 1021 / T. table 1721 / Exit 1037,
//   快捷控制 EBGV 1007 / Draw reject 1387 / Simple draw 1228 / Min width 1690 / Fix line 1493 / 1691
// 随后 update_teach_mode_ui (RVA 0x2FDA30) 通过跳转表 RVA 0x3058BC 精确分发 20 个模式:
```

| 索引 | `DLGINIT 111` 模式名 | `Edit 1025/1026/1027` 动态标签（单位） | 显式 `SW_SHOW` 控件 ID / 动态重命名 |
|---:|---|---|---|
| `0` | `Unit position` | `Search level` (`%`) | `1025, 1028, 1031` |
| `1` | `Lead width/space` | `Offset` / `Width length` / `Space length` (`pxl`) | `1025–1033, 1765, 2125, 1686(→"New Method"), 1159(→"Lead I"), 1160(→"Lead II")` |
| `2` | `Surface` | `Offset`/`Wing`/`F Search level` 或 `Ratio`/`Min width`/`Erosion`/`Dilation`/`Threshold` | 84 个控件：含 27 项掩膜单选（见 10.6.4 子表）、`2170(Paint mask), 2611(Display All), 2610(Prevent dual mask), 1050, 1051, 1058, 1640/2328, 1685, 1686, 1718–1720, 1755, 1756, 1966, 1002–1005(BVH/DVH/BLVH/DLVH), 1022, 1023, 1257, 1258, 1352–1361, 1388, 2123/2124, 3987` 等 |
| `3` | `Via hole` | `Hole size` (`pxl`) | `1025, 1028, 1031, 1718(→"SetViaHole"), 1756(→"Modify Hole")` |
| `4` | `Pattern` | `Threshold`(`GV`) / `Max width`(`pxl`) / `Search length`(`pxl`) | `1025–1033, 1159(→"Line"), 1160(→"Fence"), 1161(→"Center"), 1148(Dark pattern), 1001(Chg Ptn), 1188` |
| `5` | `Image edit` | `Gray value`(`GV`) / `Size`(`pxl`) | `1054(→"Edit type"), 1038(→"Point"), 1039(→"Circle"), 1040(→"Fill"), 1041(→"Line"), 1025/26/28/29/31/32, 1713–1716(Change pxls), 1022, 1257, 2861(Median), 2857/2859/2860(3/5/7)` |
| `6` | `Dam trace` | *(无)* | 直接跳转 `switch` 尾声（无额外动态控件） |
| `7` | `CAM data` | *(无)* | 34 个控件：`1193(CAM data 组框), 1185/1008(ptn), 1184/1196(hole), 1206/1197(Min length), 1209/1200(CAM width), 1351/1350(Threshold), 1223(CAM operation mode), 1219/1227/1220, 1207/1198(R#), 1208/1199(C#), 1338/1339(Filter hole), 1195/1231, 1225/1221/1224/1226, 1345/1346, 1347/1210/1201/1211/1202(Create bmp W/H)` |
| `8` | `Laser via hole` | `Hole size` (`pxl`) | `1025, 1028, 1031, 1718(→"SetTriggerBox"), 1756(→"Modify Hole"), 1673(→"Adjust Hole")` |
| `9` | `Trigger target` | `Ratio`(`%`) / `Min width`(`pxl`) | `1028–1032, 1023, 1159(→"Normal"), 1160(→"LPR"), 1161(→"PSR"), 1162(→"Slot"), 2126(USE AutoTirgger), 2835–2848/1059/1060` |
| `10` | `SR alignment` | `Search level` (`%`) | `1025, 1028, 1031, 1673(→"Cross Type"), 1674, 1023, 1038–1042(→"Type A".."Type E")` |
| `11` | `Area ratio` | `Search level` (`%`) | `1025, 1028, 1031` |
| `12` | `Slit` | `Search level`(`%`) / `Hole size`(`pxl`) | `1025, 1026, 1028, 1029, 1031, 1032` |
| `13` | `SR alignment II` | `Ratio`(`%`) / `Min width`(`pxl`) | `1025–1032` |
| `14` | `Zero Paint` | `Threshold`(`GV`) / `Erosion`/`Dilation`(`pxl`) | `1025–1033, 1022(Bright mask), 1023(Strip level), 3987` |
| `15` | `2DMatrix Barcode` | *(无)* | `1025, 1028, 1031, 1755(→"PositionMode"), 1038(→"Internal"), 1039(→"Customer")` |
| `16` | `Slot` | *(无)* | `1686(→"Slot NonExistence"), 1058(→"Dimension")` |
| `17` | `PSR Edge` | `Offset` / `Width length` / `Space length` (`pxl`) | `1025–1033, 1765, 2125, 1686(→"New Method")` |
| `18` | `Column Mapping` | `Num of Column` | `1025, 1028` |
| `19` | `Punch` | `F Search level` / `B Search level` (`%`) | `1025, 1026, 1028, 1029, 1031, 1032, 1159(→"Mask I"), 1160(→"Mask II")` |

#### 10.6.4 `Surface`（模式 `2`）27 项掩膜子模式标签簇与二级跳转表（`RVA 0x30590C`）
- **标签重命名簇**（按检测面/机型上下文切换 `1038..1057` / `2629..2636`）：
  - 默认 Pad 簇：`Edge line(1038)` · `SPM I(1039)` · `SPM II(1040)` · `PSR mask(1041)` · `PSR ptn mask(1042)` · `LPR(1043)` · `PSR mask II(1044)` · `Fence mask III..V(1046..1048)`
  - 封装内框簇：`Tape inner(1041)` · `Dam inner(1042)` · `External(1043)` · `Die pad(1044)`
  - PSR 围栏簇：`Ground(1041)` · `Epoxy(1042)` · `Marking(1043)` · `Gold tab(1044)` · `Routing(1046)` · `Ground1(1047)` · `Pattern(1048)` · `Ext1..Ext4(1049/1053/1056/1057)`
  - Tab/Pad 簇：`Tab pad(1041)` · `Pad(1042)` · `Ground(1043)` · `Hole(1044)` · `Land(1046)` · `Ext1..Ext4(1048/1049/1053/1056)` · `L-Pad(1057)`
  - 紧凑 `E1–E12` 簇：`E1..E4(1046..1049)` · `E5..E12(2629..2636)` · `PSR ptn mask II(1053)`

#### 10.6.5 编辑/删除/保存分发与按钮句柄（`RVA 0x2E30D0` / `0x2E9E00`）
```text
// 关键按钮处理器 RVA（来自消息映射表）:
//   1007 EBGV -> 0x2EB4F0 | 1017 Del    -> 0x2F7600 | 1018 Ok      -> 0x313970
//   1019 Cancel -> 0x2E0440 | 1021 DelAll -> 0x305F40 | 1037 Exit    -> 0x2F04D0
//   1055 Save -> 0x2DE000 | 1721 T.table(DLG 270) -> 0x2DDC00
//   1722 SwapImage -> 0x2EBBF0 | 1763 SelAll -> 0x306F80 | 2170 PaintMask -> 0x2DE160

// 删除选中对象分发（RVA 0x2E30D0）
FUNC teach_delete_selected(teach, mode):
    active_pass = resolve_active_pass(teach)     // 全栏模式按光标坐标命中并调 RVA 0x2DEB10 绑定对象指针
    SWITCH mode:
        CASE 0 (Unit pos)  : reverse_loop_delete(teach.unit_or_sub_list)
        CASE 1 (Lead)      : reverse_loop_delete(teach.lead_list)
        CASE 2 (Surface)   :
            IF submode == 0:                 delete_edge_list(pass)
            ELIF submode IN [1,2,14,25,26]:  delete_surface_list(pass)
            ELSE (3..13, 15..24):            delete_fence_mask_list(pass)
        CASE 3 (Via hole)  : delete_hole_list(teach.via_list)
        CASE 4 (Pattern)   : delete_pattern_list(teach.ptn_list)
        CASE 8 (Laser via) : delete_hole_or_trigger(teach.lvia_list, is_type11)
        CASE 9..19         : delete corresponding container (Trigger / SR align / Area / Slit / ...)

// 确认/提交示教对象分发（RVA 0x2E9E00）
FUNC teach_commit_object(teach):
    mode    = state.mode
    submode = state.submode
    bind_active_pass_layers(teach, resolve_active_pass(teach))   // RVA 0x2DEB10
    SWITCH mode:
        CASE 0:  commit_unit_or_sub(teach)
        CASE 1:  commit_lead(teach, teach.flag_423)
        CASE 2 (Surface):
            submode == 0           -> commit_edge_line(pass)
            submode == 1           -> commit_spm(pass, id=0)
            submode == 2           -> commit_spm(pass, id=1)
            submode IN 3..13,17..24-> commit_fence_mask(pass, submode - 3)
                                      (若 insp_mode==2 && submode==13 && flag==0，额外提交 id=11)
            submode == 14          -> commit_special_surface(pass, id=100)
            submode == 25          -> commit_special_surface(pass, id=101)
            submode == 26          -> commit_special_surface(pass, id=200)
            default                -> fallback_handler(teach, layer_idx)   // RVA 0x2D89E0
        CASE 3:  commit_via_hole(teach)
        CASE 4:  commit_pattern(teach)
        CASE 8:  commit_laser_via_hole(teach)
        CASE 9:  commit_trigger_target(teach)
        CASE 10: commit_sr_alignment(teach)
```

---

### 10.7 多线程调度、IPC 共享内存/管道协议与容错保护状态机

#### 10.7.1 `.ThreadSetting` 双队列静态线程分配
- 读取 80 B（`20×i32`），仅在 `pass_count >= 2` 时启用；值域 `{0, 1}` 表示绑定至执行队列 `0` 或 `1`。
- `ITEM 0..8`（PSR 面 9 项）：`Ground` · `Epoxy` · `Marking` · `Gold tab` · `Routing` · `Ground1` · `Pattern` · `Ext 1` · `Ext 2`。
- `ITEM 0..10`（Pad 面 11 项）：`PSR mask` · `PSR ptn mask` · `LPR` · `PSR mask II` · `Ext 1..4` · `PSR ptn mask II` · `Ext PM 1` · `Ext PM 2`。

#### 10.7.2 共享内存（SHM v2）与命名管道（JSON-RPC）协议
```text
CONST SHM_KEY     = "Local\\AOIFrameSHM"
CONST PIPE_KEY    = "\\\\.\\pipe\\AOIControlPipe"
CONST SHM_MAGIC   = 0x414F4948       // 脱敏示例魔数（"AOIH"；实机以协议版本字段成对校验）
CONST SHM_VERSION = 2
CONST MAX_DEFECTS = 1024
CONST MAX_FRAME   = 8192 * 2048      // 16 MiB 单通道帧缓存

STRUCT ShmHeader (packed):
    magic, version, seq, pid               : u32[4]
    main_hwnd                              : u64
    ready, native_visible, machine_id, side_id, busy : i32[5]
    gdi_count, user_count, handle_count    : u32[3]
    defects_count, insp_state              : i32[2]
    has_frame, frame_w, frame_h, frame_stride : i32[4]
    frame_seq                              : u32
    work_mb, priv_mb                       : f32[2]
    model_path[512], window_title[256], last_event[256], defects_text[64] : char[]
    blocks_count, insp_side, insp_ms, insp_seq, insp_image_idx : i32/u32
    strip_w, strip_h, defects_stored       : i32[3]
    insp_verdict[8], insp_runner[32]       : char[]
    defects[MAX_DEFECTS]                   : { x0, y0, x1, y1, frame_idx, label[32] }
    frame_data[MAX_FRAME]                  : u8[]

// 管道 JSON-RPC 指令状态机（要求解析器完整支持 \uXXXX 及 UTF-16 代理对转 UTF-8）
STATE_LOOP on PIPE_KEY:
    cmd = read_line_json_with_utf16_surrogate_decode()
    SWITCH cmd.name:
        "ping"           -> OS_SendMessageTimeout(main_hwnd, WM_NULL, 300ms) 防卡死核验并回写标题
        "open_model"     -> 切换工位 (1..20) + Top/Bot，校验窗口标题已更新至目标模型名
        "load_image"     -> 按 (image_idx, side) 触发条带载入
        "trigger_insp"   -> 异步运行 Pad(1) / PSR(0) / ReInsp(2)，更新 insp_verdict/insp_ms/defects
        "trigger_teach"  -> 在隔离桌面打开/关闭 Teach(111)
        "read_dlg_values"/ "write_dlg_value" -> 读写指定对话框控件状态
        "click_menu"     -> 投递菜单/工具栏命令 ID
        "save_recipe"    -> 沙盒模式强制校验路径含 sandbox/_tmp
        "show_native" / "quit_engine" -> 显示切换 / 优雅退出
```

#### 10.7.3 容错保护（Crash Guards 1–7）与隔离回归状态机
```text
STATE_MACHINE FaultGuards:
    // 严格动态库白名单：仅挂接 UI 运行时 / 采集抽象 / SIMD 基础库，跳过无关壳扩展 DLL
    GUARD_1 (RVA 0x2A40A0) : 文件打开回调入口，拦截 self==NULL 或 [self+0xF0]==NULL 并安全返回
    GUARD_2 (UIFramework UpdateData) : 拦截 this==NULL 空解引用并返回 FALSE
    GUARD_3 (Draw-Ctx Leak Auto-Release): 对 4 处已定位绘图函数的线程级 AcquireDrawCtx 配对自动 ReleaseDrawCtx
    GUARD_4 (RVA 0x0B1270) : Teach 叠加瓦片绘制入口，拦截 tile_list==NULL（防崩溃，需配合源端初始化）
    GUARD_5 (RVA 0x0B1420) : 绘图 Getter 1 拦截 self==NULL，返回 NULL
    GUARD_6 (RVA 0x0B1430) : 绘图 Getter 2 拦截 self==NULL，返回 0
    GUARD_7 (RawImgBuf Ctor): 构造前清零 0x488 字节，杜绝离线未初始化堆块在 memcpy 处触发异常
    VEH_LOGGER             : 捕获 0xE06D7363 标记 [CXX-EXC]，捕获硬件异常标记 [CRASH] + fault_addr

STATE_MACHINE IsolatedRegression:
    INIT    -> 创建独立虚拟桌面 "IsolatedTestDesktop"（严禁调用 OS_FocusDesktop 抢占焦点）
    LAUNCH  -> 以 lpDesktop="IsolatedTestDesktop" 启动无头引擎与前端宿主
    ASSERT1 -> 宿主当前桌面 OS_CountHostWindows 中属于被测进程的窗口数 == 0
    ASSERT2 -> 切换模型后通过 ping 校验窗口标题含目标模型名（防旧结果残留）
    CAPTURE -> 线程级 OS_BindThreadDesktop + OS_CaptureWindow(FULL_CONTENT) 离线截图
    TEARDOWN-> 优雅关闭进程，核查日志增量段 [CRASH]==0 && [CXX-EXC]==0 && 无残留进程
```

---

## 十一、`Teach status (DLG 272)` 与 `Teach (DLG 111)` 闭环规范及断点实测

> 本章整合静态反汇编闭环规范与隔离桌面 `gdb` 133 断点动态实测结果。涉及 `Option+0x28` 与 `.opt` 的关系以 **12.2** 核验结论为准（`DLG 195` 控件 `1547` → `g_Option+0x28`，独立于 `.opt 312 B`）。

> **文档性质**：基于目标主程序只读静态反汇编（`llvm-objdump` + 资源表解析）与隔离环境实机断点日志交叉核验整理；所有厂商、库名、客户及本地路径均已脱敏。未知语义统一标记为 `unknown/边界`。

---

### 11.1 示教状态面板 `DLG 272` 完整渲染与着色规范

#### 11.1.1 面板布局与控件总数
`DLG 272`（模板 `style = 0x90C000C0`，`ClipChildren = false`，`ClipSiblings = false`）共含 **53 个控件**：
- 按钮 `1` 个：`1962` (`Close`, `rect = (56, 277, 70, 14)`)
- 顶部横幅静态文本 `1` 个：`2839` (`0xB17`, `"Converted"`, `rect = (7, 7, 170, 9)`)
- 列标题静态文本 `3` 个（初始化时应用粗体 `weight = 700`，字体 `"Arial"`, 高度 `20`）：
  - `2169` (`0x879`): 默认 `"Pad"`；当全局双面切换标志 `byte [RVA 0x5164A1] != 0` 时，在 `OnInitDialog (RVA 0x319B80)` @ `0x319CF7` 动态改写为 `"Top"`（`RVA 0x4560E8`）。
  - `2168` (`0x878`): 默认 `"PSR"`；同一标志非零时动态改写为 `"Bot"`（`RVA 0x425228`）。
  - `2170` (`0x87A`): `"ReInsp"`（不随该标志改写）。
- 状态项静态文本 **`48` 个**（按 `RVA 0x318D70` 构造函数写入三个 `u32[20]` 控件 ID 数组）：
  - **Col 0 (`Pad/Top`)**: `[this + 0x0E8 .. +0x137]`，共 **20** 项；布尔状态数组 `[this + 0x1D8]`（`u8[20]`）。
  - **Col 1 (`PSR/Bot`)**: `[this + 0x138 .. +0x187]`，共 **19** 项（槽 19 未初始化，为 `0`）；布尔状态数组 `[this + 0x1EC]`（`u8[20]`）。
  - **Col 2 (`ReInsp`)**: `[this + 0x188 .. +0x1D7]`，共 **9** 项（槽 9..19 未初始化，为 `0`）；布尔状态数组 `[this + 0x200]`（`u8[20]`）。

> **重要发现（原程序缺陷记录）**：
> `RVA 0x3198D0` 以 `(col=0, logical_id=0x1E)` 调用写入函数 `RVA 0x319060`，而全清函数 `RVA 0x319A00` @ `0x319B33` 传入的是 `logical_id=0xB17 (2839, "Converted")`。但 `0x318CB0` 仅线性扫描 `col0[0..19]` / `col1[0..19]` / `col2[0..19]`，其中**既不包含 `0x1E`，也不包含 `0xB17`**。因此：
> 1. 写入路径返回 `idx = -1`，触发 1 字节下溢写 `[this + 0x1D8 - 1] = [this + 0x1D7]`（恰好落在未使用的 `col2[19]` 高字节）。
> 2. 着色判断函数 `RVA 0x319E30` 同样不匹配 `2839`，导致顶部 `"Converted" (2839)` 在原程序中**永远按未示教蓝色 `#0000FF` / 白字渲染**。洁净室重建若需正确显示转换状态，应显式为 `2839` 增加独立布尔字段（`converted_flag = byte [g_AppFlags_0x516610 + 0x08]`），并标注与原程序差异。

#### 11.1.2 精确 RGB 调色板（`RVA 0x319B80` 构造画刷 + `RVA 0x31A010` 静态着色回调）
所有 `static` 文本背景模式均设为 `TRANSPARENT (1)`，仅在消息类型参数 `r9d == 6`（静态文本控制着色）时接管；其余走基类默认分支：

| 类别 | 成员偏移 | 原生 32-bit `0x00BBGGRR` | 标准 RGB / Hex | 前景文字色 | 字体 | 判定函数 |
|---|---|---|---|---|---|---|
| 列标题（`2169/2168/2170`） | `[this + 0x228]` | `0x00FFFF00` | `RGB(0, 255, 255)` / `#00FFFF` | `RGB(0, 0, 0)` / `#000000` | Arial, h=20, weight=700 | `RVA 0x319D60` |
| 已示教（`flag == 1`） | `[this + 0x238]` | `0x0000FF00` | `RGB(0, 255, 0)` / `#00FF00` | `RGB(0, 0, 0)` / `#000000` | 默认对话框字体 | `RVA 0x319E30` 返回非 0 |
| 未示教（`flag == 0`）或未匹配（含 `2839`） | `[this + 0x218]` | `0x00FF0000` | `RGB(0, 0, 255)` / `#0000FF` | `RGB(255, 255, 255)` / `#FFFFFF` | 默认对话框字体 | `RVA 0x319E30` 返回 0 |

#### 11.1.3 全清、写入与逻辑 ID 重映射
- `ClearAll (RVA 0x319A00)`：遍历 `col ∈ {0, 1, 2}`，将 20 个逻辑 ID 全部置 `0`，最后强制重绘对话框窗口。
- `SetItem (RVA 0x319060, this, col, logical_id, flag)`：
  - `col == 0`：直接以 `logical_id` 在 `col0[0..19]` 查槽位，写入 `[this + 0x1D8 + slot]`。
  - `col == 1`：经跳转表 `RVA 0x3193E8 / 0x319440` 将 Pad 逻辑 ID 映射为 PSR 实际 ID，查 `col1[0..19]` 写入 `[this + 0x1EC + slot]`。
  - `col == 2`：经跳转表 `RVA 0x3192EC / 0x319348` 将 Pad 逻辑 ID 映射为 ReInsp 实际 ID，查 `col2[0..19]` 写入 `[this + 0x200 + slot]`；对不存在的槽位（如 `Lead XY`、`SPM`、`Via hole` 等），映射出的 ID 不在 `col2[0..8]` 中（`0x318CB0` 返回 `-1`，实际同样发生 `slot=-1` 下溢写，原程序依赖相邻零字节，洁净室重建时应做 `if slot >= 0` 边界检查！）。
- `Refresh (RVA 0x3194F0, this, col, pInspObj, ip0, ip1, ip2, origStatus, convertedFlag)` 调用点（`RVA 0x2D8D1E`、`RVA 0x2E1D0D` 等共 32 处）：
  - `ip0 = [form + 0x14A0]`、`ip1 = [form + 0x14A1]`、`ip2 = [form + 0x14A2]`
  - `origStatus = call RVA 0x23E0F0(g_OriginMgr_0x516738, col)`
  - `convertedFlag = byte [g_AppFlags_0x516610 + 0x08]`

#### 11.1.4 完整 48 + 1 项 + 3 标题映射总表（`col | slot | logical_id | ctrl_id | label | 数据源与布尔条件 | 配色`）

> 注意：`StripPos` 与 `Block Pitch` 的逻辑 ID 与 UI 文本在反汇编中呈交叉对应——`0x87C (2172, "Block Pitch")` 实测读取 `[obj+0x38]+0x5C == 6`（疑似 6 点定位框），而 `0x87B (2171, "StripPos")` 实测读取 `[obj+0xF0]+0x528 == 8`（疑似 8 点条带框）。下表严格按反汇编指令记录，并在"备注"中标明此交叉现象供核查。

| 组/列 | 槽位 | 逻辑 ID | 控件 ID (Hex) | 标签文本 | 获取链 / 字段偏移 | 判定条件（置绿 `#00FF00`） | 备注 |
|---|---:|---:|---:|---|---|---|---|
| Header | - | `0x879` | `2169` (`0x879`) | `Pad` / `Top` | `byte [0x5164A1]` 切换文本 | 恒青色 `#00FFFF` 粗体黑字 | 标题 |
| Header | - | `0x878` | `2168` (`0x878`) | `PSR` / `Bot` | `byte [0x5164A1]` 切换文本 | 恒青色 `#00FFFF` 粗体黑字 | 标题 |
| Header | - | `0x87A` | `2170` (`0x87A`) | `ReInsp` | 固定文本 | 恒青色 `#00FFFF` 粗体黑字 | 标题 |
| Banner | - | `0x1E` / `0xB17` | `2839` (`0xB17`) | `Converted` | `byte [0x516610 + 0x08]` | 原程序恒蓝 `#0000FF` 白字 | ID 不匹配缺陷，见 §1.1 |
| Col 0 (Pad) | 0 | `0x87B` | `2171` (`0x87B`) | `StripPos` | `RVA 0x2A5400([obj+0xF0])` = `u32[+0x528]` | `== 8` | 注意与 `2172` 交叉 |
| Col 0 (Pad) | 1 | `0x87C` | `2172` (`0x87C`) | `Block Pitch` | `RVA 0x015DA0([obj+0x38])` = `u32[+0x5C]` | `== 6` | 注意与 `2171` 交叉 |
| Col 0 (Pad) | 2 | `0x87E` | `2174` (`0x87E`) | `Unit Pos` | `RVA 0x25E8C0([[obj+0x40]+0x08]) + RVA 0x33A060([obj+0x40])` (`[+0x4A8]+[+0x444]`) | `sum != 0` | 两者任一非空 |
| Col 0 (Pad) | 3 | `0x880` | `2176` (`0x880`) | `Lead XY` | `RVA 0x15BD40([obj+0x60])` = `u32[+0x64C]` | `!= 0` | - |
| Col 0 (Pad) | 4 | `0x882` | `2178` (`0x882`) | `Surface` | `u32[[obj+0x70]+0x4AC] + u32[[obj+0x70]+0x4A8] + u32[[obj+0x80]+0x418]` | `sum != 0` | `EdgeLine+SPM+Fence` 任一 |
| Col 0 (Pad) | 5 | `0x883` | `2179` (`0x883`) | `Edge Line` | `RVA 0x25E8B0([obj+0x70])` = `u32[+0x4AC]` | `!= 0` | - |
| Col 0 (Pad) | 6 | `0x884` | `2180` (`0x884`) | `SPM` | `RVA 0x25E8C0([obj+0x70])` = `u32[+0x4A8]` | `!= 0` | - |
| Col 0 (Pad) | 7 | `0x885` | `2181` (`0x885`) | `Fence` | `u32[[obj+0x80]+0x418]` | `!= 0` | - |
| Col 0 (Pad) | 8 | `0x886` | `2182` (`0x886`) | `T.target` | `RVA 0x25E8C0([obj+0xB0])` = `u32[+0x4A8]` | `!= 0` | - |
| Col 0 (Pad) | 9 | `0x887` | `2183` (`0x887`) | `SR align` | `RVA 0x02EA60([obj+0xB8])` = `u32[+0x38]` | `!= 0` | - |
| Col 0 (Pad) | 10 | `0x888` | `2184` (`0x888`) | `Via hole` | `RVA 0x3433E0([obj+0x90])` = `u32[+0x2934]` | `!= 0` | - |
| Col 0 (Pad) | 11 | `0x915` | `2325` (`0x915`) | `Pattern` | `RVA 0x21AE30([obj+0x30])` = `u32[+0x68]` | `!= 0` | - |
| Col 0 (Pad) | 12 | `0x88A` | `2186` (`0x88A`) | `Dam trace` | `RVA 0x094640([obj+0xA0])` = `u32[+0xC0]` | `!= 0` | - |
| Col 0 (Pad) | 13 | `0x88B` | `2187` (`0x88B`) | `Laser via` | `RVA 0x3433E0([obj+0xA8])` = `u32[+0x2934]` | `!= 0` | - |
| Col 0 (Pad) | 14 | `0x88C` | `2188` (`0x88C`) | `Area Ratio` | `RVA 0x02EA60([obj+0xC8])` = `u32[+0x38]` | `!= 0` | - |
| Col 0 (Pad) | 15 | `0x88D` | `2189` (`0x88D`) | `Slit` | `RVA 0x24FF70([obj+0xD0])` = `u32[+0x34]` | `!= 0` | - |
| Col 0 (Pad) | 16 | `0x88E` | `2190` (`0x88E`) | `SR align II` | `RVA 0x25E8C0([obj+0xD8])` = `u32[+0x4A8]` | `!= 0` | - |
| Col 0 (Pad) | 17 | `0x88F` | `2191` (`0x88F`) | `IP Setting` | `arg4 = [form + 0x14A0]` | 非零时置 `1`（不清零） | 仅在 `ClearAll` 后归 0 |
| Col 0 (Pad) | 18 | `0x890` | `2192` (`0x890`) | `Set Orign` | `arg7 = RVA 0x23E0F0(g_OriginMgr, 0)` | `== 0` | 原文拼写 `"Orign"` |
| Col 0 (Pad) | 19 | `0xB34` | `2868` (`0xB34`) | `Punch` | `RVA 0x232C40([obj+0x50])` = `u32[+0x438]` | `!= 0` | 仅 Pad 列有此项 |
| Col 1 (PSR) | 0 | `0x87B` | `2194` (`0x892`) | `StripPos` | 同 Col 0，数据源为 PSR `pInspObj` | `== 8` | 重映射自 `0x87B` |
| Col 1 (PSR) | 1 | `0x87C` | `2195` (`0x893`) | `Block Pitch` | 同 Col 0 | `== 6` | 重映射自 `0x87C` |
| Col 1 (PSR) | 2 | `0x87E` | `2196` (`0x894`) | `Unit Pos` | 同 Col 0 | `sum != 0` | 重映射自 `0x87E` |
| Col 1 (PSR) | 3 | `0x880` | `2197` (`0x895`) | `Lead XY` | 同 Col 0 | `!= 0` | 重映射自 `0x880` |
| Col 1 (PSR) | 4 | `0x882` | `2198` (`0x896`) | `Surface` | 同 Col 0 | `sum != 0` | 重映射自 `0x882` |
| Col 1 (PSR) | 5 | `0x883` | `2199` (`0x897`) | `Edge Line` | 同 Col 0 | `!= 0` | 重映射自 `0x883` |
| Col 1 (PSR) | 6 | `0x884` | `2200` (`0x898`) | `SPM` | 同 Col 0 | `!= 0` | 重映射自 `0x884` |
| Col 1 (PSR) | 7 | `0x885` | `2201` (`0x899`) | `Fence` | 同 Col 0 | `!= 0` | 重映射自 `0x885` |
| Col 1 (PSR) | 8 | `0x886` | `2202` (`0x89A`) | `T.target` | 同 Col 0 | `!= 0` | 重映射自 `0x886` |
| Col 1 (PSR) | 9 | `0x887` | `2203` (`0x89B`) | `SR align` | 同 Col 0 | `!= 0` | 重映射自 `0x887` |
| Col 1 (PSR) | 10 | `0x888` | `2204` (`0x89C`) | `Via hole` | 同 Col 0 | `!= 0` | 重映射自 `0x888` |
| Col 1 (PSR) | 11 | `0x915` | `2326` (`0x916`) | `Pattern` | 同 Col 0 | `!= 0` | 重映射自 `0x915` |
| Col 1 (PSR) | 12 | `0x88A` | `2205` (`0x89D`) | `Dam trace` | 同 Col 0 | `!= 0` | 重映射自 `0x88A` |
| Col 1 (PSR) | 13 | `0x88B` | `2206` (`0x89E`) | `Laser via` | 同 Col 0 | `!= 0` | 重映射自 `0x88B` |
| Col 1 (PSR) | 14 | `0x88C` | `2207` (`0x89F`) | `Area Ratio` | 同 Col 0 | `!= 0` | 重映射自 `0x88C` |
| Col 1 (PSR) | 15 | `0x88D` | `2208` (`0x8A0`) | `Slit` | 同 Col 0 | `!= 0` | 重映射自 `0x88D` |
| Col 1 (PSR) | 16 | `0x88E` | `2209` (`0x8A1`) | `SR align II` | 同 Col 0 | `!= 0` | 重映射自 `0x88E` |
| Col 1 (PSR) | 17 | `0x88F` | `2210` (`0x8A2`) | `IP Setting` | `arg5 = [form + 0x14A1]` | 非零时置 `1` | 强制 `col=1` |
| Col 1 (PSR) | 18 | `0x890` | `2211` (`0x8A3`) | `Set Orign` | `arg7 = RVA 0x23E0F0(g_OriginMgr, 1)` | `== 0` | 强制 `col=1` |
| Col 2 (ReInsp) | 0 | `0x87B` | `2173` (`0x87D`) | `StripPos` | 同 Col 0，数据源为 ReInsp `pInspObj` | `== 8` | 重映射自 `0x87B` |
| Col 2 (ReInsp) | 1 | `0x87C` | `2175` (`0x87F`) | `Block Pitch` | 同 Col 0 | `== 6` | 重映射自 `0x87C` |
| Col 2 (ReInsp) | 2 | `0x87E` | `2177` (`0x881`) | `Unit Pos` | 同 Col 0 | `sum != 0` | 重映射自 `0x87E` |
| Col 2 (ReInsp) | 3 | `0x882` | `2193` (`0x891`) | `Surface` | 同 Col 0 | `sum != 0` | 重映射自 `0x882` |
| Col 2 (ReInsp) | 4 | `0x883` | `2212` (`0x8A4`) | `Edge Line` | 同 Col 0 | `!= 0` | 重映射自 `0x883` |
| Col 2 (ReInsp) | 5 | `0x885` | `2214` (`0x8A6`) | `Fence` | 同 Col 0 | `!= 0` | 重映射自 `0x885` |
| Col 2 (ReInsp) | 6 | `0x886` | `2215` (`0x8A7`) | `T.target` | 同 Col 0 | `!= 0` | 重映射自 `0x886` |
| Col 2 (ReInsp) | 7 | `0x88F` | `2223` (`0x8AF`) | `IP Setting` | `arg6 = [form + 0x14A2]` | 非零时置 `1` | 强制 `col=2` |
| Col 2 (ReInsp) | 8 | `0x890` | `2224` (`0x8B0`) | `Set Orign` | `arg7 = RVA 0x23E0F0(g_OriginMgr, 2)` | `== 0` | 强制 `col=2` |

> **ReInsp 映射中被丢弃的逻辑 ID**（跳转表仍含映射值，但不在 `col2[0..8]` 数组内）：`0x880→0x889`, `0x884→0x8A5`, `0x887→0x8A8`, `0x888→0x8A9`, `0x88A→0x8AA`, `0x88B→0x8AB`, `0x88C→0x8AC`, `0x88D→0x8AD`, `0x88E→0x8AE`, `0x915→0x917`, `0xB34→0xB35`。洁净室实现应在写入前检查 `if (slot < 0) return;`。

---

### 11.2 `update_teach_enable_flags (RVA 0x2F0620)` 完整启用/禁用规则

#### 11.2.1 `CTeachForm` 关键成员控件映射（经 `RVA 0x2E1500` 数据绑定核实）
- `[this + 0x248]` = **`1020`** (`0x3FC`) 模式下拉框 `ComboBox`
- `[this + 0x2F0]` = **`1018`** (`0x3FA`) `&Ok`
- `[this + 0x398]` = **`1037`** (`0x40D`) `E&xit`
- `[this + 0x440]` = **`1017`** (`0x3F9`) `&Del`
- `[this + 0x4E8]` = **`1019`** (`0x3FB`) `&Cancel`
- `[this + 0x590]` = **`1006`** (`0x3EE`) 主画布静态区域
- `[this + 0x1F8]` = 交互框选/拖拽控制器（`RVA 0x227240(bool allow_drag)`）

#### 11.2.2 按 `(mode, sel_state, submode)` 的使能规则
入口先读取：`img_idx (r15d)`, `mode (r14d)`, `sel_state (ebp)`, `submode (r13d)`；随后对对话框调用 `Enable(true)` 后分流：

| 示教模式 `r14d` | 条件 | `1020` (Mode) | `1018` (`&Ok`) | `1019` (`&Cancel`) | `1017` (`&Del`) | 画布拖拽 `0x227240` | 其他控件 |
|---|---|---|---|---|---|---|---|
| `1` (`Lead width/space`) / `17` (`PSR Edge`) | `sel == -1`（未选） | `0` | `0` | `1` | `0` | `0` | 跳转表 `RVA 0x2F4C1C` |
| `1` / `17` | `sel == 0` | `1` | `0` | `0` | `0` | `1` | - |
| `1` / `17` | `sel == 1`（选中对象） | `1` | `0` | `0` | `1` | `1` | 唯一启用 `&Del` 分支 |
| `1` / `17` | `sel == 2 / 3 / 4` | `1` | `0` | `0` | `0` | `1` | - |
| `5` (`Image edit`) | 任意（`submode > 3` 时重置 `[this+0x684]=0`） | `1` | `0` | `0` | `0` | `0` | - |
| `6` (`Dam trace`) | 任意 | `1` | 不变 | 不变 | 不变 | `0` | - |
| `15` (`2DMatrix Barcode`) | `cnt > 0 && ptr != NULL && [ptr+0x2C] == 0` | 不变 | 不变 | 不变 | 不变 | 不变 | `1039` (`Sub-pixel mask I`) = **`1`**；否则 **`0`**（注：若 `cnt > 0` 且 `qword [rax+0x100] <= 0` 触发 `RVA 0x3A7248` + `int3` 断言陷阱） |
| `4` (`Pattern`) / `8` (`Laser via`) / 其余（含 `2 Surface`） | 按 `sel_state ∈ {0, 1, 2, 3, ...}` 分 14 个重复块 | 由 `sel_state` 控制 | 通常 `0`（除非进入编辑态） | 由 `sel_state` 控制 | 通常 `0`（选定单框前不可删） | 随编辑态 `0/1` | 批量切换 31 个 Surface 子项控件（`1022, 1038..1057, 1639..1641, 2328, 2347..2348, 2629..2636, 2832`） |

**关于 `Block 11 (RVA 0x2F1B33)` 的特例**：启用 28 个 Surface 子项，唯独**禁用 `1639` (`Morpholog`)、`2832` (`Morpholog Area`) 与 `1641` (`Bump SPM`)**。

**关于实机疑问解答**：
1. **`&Del (1017)` / `&Ok (1018)` / `&Cancel (1019)` 在 `Surface` 点击 `Sel all (1763)` 后仍灰显的原因**：`RVA 0x2F0620` 仅在 `sel_state` 处于单框编辑/拾取态时启用 `&Del (1017)`、`&Ok (1018)`、`&Cancel (1019)`；`Sel all (1763)` 只将多个框标记为已选并刷新绘制，不改变 `sel_state` 至编辑态（实测点击具体对象框后按钮才激活）。
2. **`1058` (`Tie-Bar` / 动态改名为 `Dimension`)**：`DLG 111` 模板内初始 **`DISABLED=False, VIS=True`**，且**完全不在 `RVA 0x2F0620` 的使能列表中**；仅在 `RVA 0x2FDA30`（`0x2FE30A/0x2FE324` 设 `"Tie-Bar"` @ `0x454550`；`0x3053FF/0x305419` 设 `"Dimension"` @ `0x454330`）控制显隐与标题。在 `Surface` 模式下若其表现为灰显/隐藏，源自 `0x2FDA30` 的显隐或外部状态钩子（`unknown/边界`：未在 `0x2F0620` 内发现对 `0x422` 的禁用调用）。
3. **尾部模式分发（`RVA 0x2F37B4`）**：若全局多通道标志 `byte [RVA 0x5167AD] != 0` 走跳转表 `RVA 0x2F4C34`（模式 `6/7` 直达返回 `0x2F4B9E`；模式 `17` 遍历 `0x14C0` 张分图并清空 `[rax+0x25E8]` 下的选择字节 `+0x66A` 与 `+0x70BD`）；否则走跳转表 `RVA 0x2F4C84`（`RVA 0x2F42E0`）。

> 注：`0x2F0620` 的 14 个重复块中各 `sel_state` 对应的 31 项逐格真值表因反汇编体量巨大（3,048 行），完整逻辑概括为：除 `Block 11` 禁用 `1639/1641/2832` 外，其余块为"全开 31 项"与"全关 31 项"二选一，由 `mode` (`4`/`8`/其他) 与 `sel_state` (`0`/`1`/`2`/其他) 决定。

---

### 11.3 示教模式 `0..19` 删除（`RVA 0x2E30D0`）与提交（`RVA 0x2E9E00`）分发表

两函数开头均先计算目标分图索引 `img_idx`：若 `byte [0x51649B] == 0 && byte [0x5167AD] != 0`，则通过 `RVA 0x2DEB00` 并钳制到 `[0, dword[0x5164FC]-1]` 切换当前分图；否则使用 `[this + 0x14C4] / [this + 0x14A4]`（删除）或 `[this + 0x1B4]`（提交）后调用 `RVA 0x2DEB10`。

#### 11.3.1 `Delete (RVA 0x2E30D0)` 与 `Commit (RVA 0x2E9E00)` 20 模式总表

| Mode | 名称 | Delete 目标 (`RVA 0x2E393C`) | 删除动作（逆序遍历选框） | Commit 目标 (`RVA 0x2EA170`) | 提交动作 |
|---:|---|---|---|---|---|
| 0 | `Unit position` | `0x2E318C` | 若 `[+0x1418]!=0`：`[+0x14E0]` 调 `0x25EDE0`；否则 `[+0x1E8+8*col]` 调 `0x33A1B0` | `0x2E9EBE` | 若 `[+0x1418]!=0`：`[+0x14E0]->0x269C40(0)`；否则 `[+0x1E8+8*col]->0x33BF50()` |
| 1 | `Lead width/space` | `0x2E3251` | `[+0x1530]->0x15B810(idx)` | `0x2E9EEC` | `[+0x1530]->0x15DAE0([+0x69C])` |
| 2 | `Surface` | `0x2E32B0` | `sub==0`：`[+0x1570+8*col]->0x25EEA0`；`sub∈[3..13]∪[15..24]`：`[+0x1580+8*col]->0x2AC930`；其余：`[+0x1570+8*col]->0x25EDE0` | `0x2E9F03` | 见 §3.2 27 子项跳转表 |
| 3 | `Via hole` | `0x2E33F1` | `[+0x1520]->0x3449D0(idx)` | `0x2E9FF1` | `[+0x1520]->0x346CB0()` |
| 4 | `Pattern` | `0x2E3450` | `[+0x1470]->0x21AD80(idx)` | `0x2EA002` | `[+0x1470]->0x21C4A0()` |
| 5 | `Image edit` | `0x2E3926` | **no-op（直接返回）** | `0x2EA140` | **no-op（仅调刷新 `0x2D89E0`）** |
| 6 | `Dam trace` | `0x2E3926` | **no-op** | `0x2EA140` | **no-op** |
| 7 | `CAM data` | `0x2E3926` | **no-op**（CAM 对话框自管） | `0x2EA140` | **no-op** |
| 8 | `Laser via hole` | `0x2E34B0` | 若 `sel==11`：`[+0x1528]->0x345800`；否则 `0x3449D0` | `0x2EA013` | `[+0x1528]->0x346CB0()` |
| 9 | `Trigger target` | `0x2E3571` | `[+0x1430]->0x25EDE0(idx)` | `0x2EA024` | `[+0x1430]->0x269C40([+0x69C])` |
| 10 | `SR alignment` | `0x2E35D0` | `[+0x1500]->0x02EB30(idx)` | `0x2EA03B` | `[+0x1500]->0x02EC90()` |
| 11 | `Area ratio` | `0x2E3630` | `[+0x14F0]->0x02EB30(idx)` | `0x2EA04C` | `[+0x14F0]->0x02EC90()` |
| 12 | `Slit` | `0x2E3690` | `[+0x14F8]->0x24FF80(idx)` | `0x2EA05D` | `[+0x14F8]->0x2501C0()` |
| 13 | `SR alignment II` | `0x2E36F0` | `[+0x14E8]->0x25EDE0(idx)` | `0x2EA06E` | `[+0x14E8]->0x269C40(0)` |
| 14 | `Zero Paint` | `0x2E3750` | `[+0x1518]->0x2AC930(idx)`（数量 `u32[+0x418]`） | `0x2EA081` | `[+0x1518]->0x2B1210(0)` |
| 15 | `2DMatrix Barcode` | `0x2E37B0` | `[+0x1560]->0x0140D0(idx)`（注意固定用 `[+0x1B4]`） | `0x2EA094` | `[+0x1560]->0x015820()` |
| 16 | `Slot` | `0x2E3818` | `[+0x1508]->0x02EB30(idx)` | `0x2EA0A5` | `[+0x1508]->0x02EC90()` |
| 17 | `PSR Edge` | `0x2E3870` | `[+0x1538]->0x15B810(idx)` | `0x2EA0B6` | `[+0x1538]->0x15DAE0([+0x69C])` |
| 18 | `Column Mapping` | `0x2E3926` | **no-op** | `0x2EA0CA` | 若 `[0x5167AD]==0`：`[+0x1590]->0x047580([+0x1B4])`；否则遍历 `0..dword[0x5164FC]-1` 调 `[[+0x14D0]+8*i]+0xF8 -> 0x047570()` |
| 19 | `Punch` | `0x2E38CD` | `[+0x1D8+8*[+0x69C]]->0x2351D0(idx)` | `0x2EA12C` | `[+0x1D8+8*[+0x69C]]->0x235E70()` |

Commit 全部结束后统一尾调 `RVA 0x2D89E0(this, col, mode, sel, submode)` 刷新状态与画布。

#### 11.3.2 `Mode 2 (Surface)` Commit 27 子项跳转表（`RVA 0x2EA1E0 / 0x2EA1C0`）

| `sub` 值 (`r12d`) | Case | 跳转目标 | 调用动作 |
|---:|---:|---|---|
| `0` | 0 | `0x2E9F22` | `[+0x1570+8*col]->0x269C00()`（Edge line） |
| `1` | 1 | `0x2E9F34` | `[+0x1570+8*col]->0x269CB0(0)`（SPM I） |
| `2` | 2 | `0x2E9F48` | `[+0x1570+8*col]->0x269CB0(1)`（SPM II） |
| `3..13`, `17..24` | 3 | `0x2E9FA4` | `[+0x1580+8*col]->0x2B1210(sub - 3)`（Fence 1..12 / Ext）；且若 `dword[0x5164F4]==2 && sub==13 && [+0x158]==0`，额外追加调用 `0x2B1210(sub - 2)` |
| `14` | 4 | `0x2E9F5F` | `[+0x1570+8*col]->0x269CB0(0x64)`（Morpholog） |
| `15`, `16` | 7 | `0x2EA140` | **no-op** |
| `25` | 5 | `0x2E9F76` | `[+0x1570+8*col]->0x269CB0(0x65)`（Morpholog Area） |
| `26` | 6 | `0x2E9F8D` | `[+0x1570+8*col]->0x269CB0(0xC8)`（Bump SPM） |

---

### 11.4 `CTeachForm::OnPaint (RVA 0x318770)` 自绘流程与遮挡成因

`DLG 111` 模板属性：`style = 0x90C000C0`（**`ClipChildren = false`**, `ClipSiblings = false`）。因此父窗口每次 `PAINT (0x00F)` 自绘时，**不会自动裁剪掉子控件矩形**，若外部宿主把覆盖静态文本放在底层（`Z-order = BOTTOM`），则父窗口重绘会直接覆盖子文本。

`OnPaint (RVA 0x318770)` 精确 6 步绘制管线：
1. **`RVA 0x2E1D30`**：从 `[this+0x14B8]` 取多视口列表（共 `[this+0x14C0]` 块），逐块调用 `RVA 0x0B1270` 将图像块拉伸绘制到画布 `[this+0x590]` (`ctrl 1006`)；随后切到红色画笔 `0x00FF0000` (`RGB(0,0,255)`? 注：原生 `0x00FF0000` 为纯蓝，`RVA 0x2E1E61`!) 调用 `RVA 0x2D8460` 绘制分块边界/选框。
2. **`RVA 0x2E25A0`**：校验 `[this+0x118]` 可见且 `[this+0x1F8]->0x227260(0) != 0` 后，取点集 `[this+0x208]` 与模式 `0..4`，按 `[this+0x14C4]` 坐标打包调用 `RVA 0x2E2560` 或 `RVA 0x2E2480` 绘制示教框/十字线。
3. **`RVA 0x3158C0`**：若 `[this+0x14C0] > 0` 绘制分图分割线/标签叠加。
4. **`RVA 0x2DED30`**：创建青色（`0x0000FFFF` 黄色！注意 `BGR=0x00FFFF` = `RGB(255,255,0)`，线宽 `3`）画笔，对 `i = 1 .. [this+0x14C0]-1` 计算分割偏移 `y = [this+0x14A4] * i` 并调 `RVA 0x2D8460` 绘制条带分界线。
5. **条件调用 `RVA 0x2E9CC0`**（仅当 `[this+0x6F0] != 0` 且 `[this+0x130]/[this+0x138]` 非空）：创建绿色/红色（`0x000000FF` 纯红，线宽 `5`）画笔，遍历 `[this+0x140]` 项匹配 `[this+0x1B4]` 后绘制高亮标记。
6. **`RVA 0x2E28B0`**：读取鼠标当前图像坐标 `(x, y)`、像素灰度 `gv`（`RVA 0x0B13E0`）与当前缩放倍率，格式化为 **`"X = %04d, Y= %04d, GV = %03d %03dX"`**（`RVA 0x453B88`），通过虚拟表 `+[0xC8]`（`TextOut`）直接绘在画布区域。

> **右侧白底卡片遮挡说明**：由于 `DLG 111` 未设置 `ClipChildren`，且虚拟控件宿主若将静态标签 `Teached objects :` 放在父窗口绘制层之下，或未在 `OnPaint` 完成后重绘虚拟静态文本，会导致白底区域覆盖文本。在洁净室重实现或宿主适配层中，应确保所有标签位于绘制层之上或显式启用裁剪子窗口标志。

---

### 11.5 `CTeachForm` 消息映射精选（154 条全量核验 + 实机断点对照）

原始消息映射共 **154** 条（`1` 条 `PAINT (0x00F)` + `153` 条 `COMMAND (0x111)`）。按功能归类列出核心与模式独有入口（带 `★` 表示已在隔离环境调试断点实测命中）：

| 类别 | 控件 / 命令 ID | 通知码 | Handler RVA | 说明 |
|---|---:|---:|---|---|
| 绘制 | `PAINT (0x00F)` | `0` | `0x318770` | 主画布与叠加自绘（§4） |
| 通用操作 | `1020` | `1 (SELCHANGE)` / `7 (KILLFOCUS)` | `0x314DC0` / `0x2D9A70` | 示教模式下拉切换 ★ |
| 通用操作 | `1018` (`&Ok`) / `1019` (`&Cancel`) / `1017` (`&Del`) | `0` | `0x313970` / `0x2E0440` / `0x2F7600` | 提交/取消/删除 |
| 通用操作 | `1021` (`Del all`) / `1037` (`E&xit`) / `1055` (`Save`) | `0` | `0x305F40` / `0x2F04D0` / `0x2DE000` | 全删/退出/保存 ★ |
| 通用操作 | `1763` (`Sel all`) / `1722` (`Swap Image`) / `1007` (`EBGV`) | `0` | `0x306F80` / `0x2EBBF0` / `0x2EB4F0` | 全选/切换分图/背景灰度计算（实测约 11.6 s 同步耗时）★ |
| 通用操作 | `1028/1029/1030` | `0x300 (EN_CHANGE)` | `0x2D7E00` / `0x2E1FA0` / `0x2E21F0` | 顶部 3 项参数输入框变更 |
| 通用操作 | `1034/1035` / `1051` (`Tip cutting`) | `0` | `0x2D7F40` / `0x2D7F70` / `0x2D9350` | 辅助微调 / 打开 Tip Cutting Grouping 弹窗（`2614..2621`）★ |
| 通用操作 | `1721` (`T. table`) / `1764` (`&Recover`, 隐藏) / `1756` / `1686` / `1058` | `0` | `0x2DDC00` ★ / `0x2DDF20` / `0x306CB0` / `0x2DEA10` / `0x2DEE80` | 示教表 / 恢复（隐藏） / 选项开关 / `Tie-Bar` (`Dimension`) *(注：经 `dialogs.json` 与 #34 实测校正 `1721`=`T. table`)* |
| `Surface` 子项单选 | `1038/1039/1040/1041/1042` | `0` | `0x3135D0` / `0x313710` / `0x313840` / `0x315B40` / `0x315CB0` | Edge / SPM I / SPM II / PSR mask / PSR ptn mask |
| `Surface` Fence/扩展 | `1043/1044/1046/1047/1048/1049/1053/1056/1057` | `0` | `0x305950`..`0x3074B0` | Fence mask 1..12（10 项含缺号） |
| `Surface` 形态学/Bump | `1639/2832/1641/2347/2348` | `0` | `0x307D70` / `0x309F00` / `0x309CB0` / `0x307EA0` / `0x307FD0` | Morpholog / Morpholog Area / Bump SPM / ExtPM1..2 |
| `Surface` 数字掩码 | `2629..2636` (`5..12`) | `0` | `0x309330`..`0x309B80`（步长 `0x130`） | 扩展掩码槽 5..12 |
| `Image edit` / `Line` | `1159..1162` (`Line/Fence/Center/Path`) | `0` | `0x2FD970/A0/D0` / `0x2FDA00` | 编辑工具单选 |
| `CAM data`（模式 7 独有） | `1185/1184/1195/1231` | `0` | `0x2E7A40` / `0x2E87E0` / `0x2E92A0` / `0x2E9390` | Open CAM pattern / Make correction / Open CAM data ★ |
| `CAM data` 缩放弹窗 | `1219/1220/1221/1224..1227/1345..1347` | `0` | `0x2E88D0`..`0x2E8BD0` / `0x2DD1B0..0x2DD660` | 缩放校准方案与 `Zoom dlg-1..4` ★ |
| 扩展命令（菜单/快捷键） | `57610..57615`, `57638/39/45/54`, `32934` | `0` | `0x315020`..`0x3154E0` | 文件/撤销/缩放类标准命令（`57614` 已实测命中）★ |
| 其余辅助控件 | `1001..1005/1008/1022/1023/1036/1045/1052/1148..1151/1188/1196..1202/1228/1257..1258/1336..1339/1350..1359/1387..1388/1493/1546/1640/1673..1674/1685/1690/1699/1713..1724/1966/2125..2126/2170/2328/2610..2611/2657/2796..2797/2821..2822/2850..2861/3987` | `0` / `0x300` | `0x2D7*`..`0x2E2*`, `0x2EC*`, `0x317*` | 详见原始 `teach_msgmap.txt`（共 154 项无遗漏） |

---

### 11.6 仍标记 `unknown/边界` 项
1. `RVA 0x2F0620` 中 14 个重复块里 `sel_state` 各分支对应的具体 UI 业务枚举名未逐一反编译上游赋值点（已验证控制集范围与 `Block 11` 特例）。
2. `1058` (`Tie-Bar` / `Dimension`) 在 `Surface` 模式下实测灰显的具体触发条件未在 `0x2F0620` 内找到，需追踪 `0x2FDA30` 或外部权限标志。
3. `RVA 0x23E0F0`（`Set Orign` 判定函数）返回值语义仅记录调用处 `== 0` 置绿，未深入展开其内部对象字段。
4. `RVA 0x2E1D30` / `0x2E2560` / `0x2E2480` 中 `0x00FF0000` 画笔颜色在当前 `0x00BBGGRR` 字节序为纯蓝（非纯红），此处如实记录汇编常量，未做臆测修正。

### 11.7 动态断点实测增量与三大净室渲染陷阱（实测记录）

> **来源依据**：#34（隔离桌面 `gdb` 133 断点实测：`gdb_nodx12_report.json`、`gdb_rem_report.json`、`gdb_rem_bp.log`、`teach_msgmap.txt`）、#37（修复后 `verify_dx12_onctlcolor.log`），以及只读核查当前运行时垫片（`VirtualUiShim` 与 `RuntimeHook`）。  
> **脱敏声明**：所有进程名、路径、模型名、库名均已替换为中性通用代号（`AOIStudio`、`ST01`、`MODEL-A01`、`UIFramework`、`IsolatedTestDesktop`、`OverlayHost`），不含任何企业/品牌/厂商/客户/本地真实路径。

---

## 一、环境与测试安全边界（实测基线）
- 测试环境：隔离虚拟桌面 `IsolatedTestDesktop`，宿主桌面窗口数 `0`，原始配方目录变更差异 `0`（所有 `Ok`/`Save`/`Del`/`Del all` 均在临时克隆沙盒执行）。
- 运行日志增量段：`[CRASH]=0`、`[CXX-EXC]=0`、`null_guards_hit=0`。
- 实测模式起点：`MODEL-A01` 双通道（`pass 0` + `pass 1`）载入后进入 `Teach (DLG 111)`（`Surface`、`Unit position`、`CAM data`）及 `Teach status (DLG 272)`。

---

## 二、`Teach (DLG 111)` 断点实测动作表（全量已验证）

> 统一调用约定：消息分发来自 UI 框架命令派发器（`UIFramework` 消息映射），`this` 指向当前 `TeachForm` 实例。

#### 11.7.2.1 模式下拉与 `Surface` 掩膜单选（25/25 命中）

| ctrl_id | 标签（`Surface` 实测） | 消息码 | RVA | 动作与状态 | 备注 |
|---:|---|---|---:|---|---|
| `1020` | `ComboBox` (20 modes) | `0x111` / `CBN_SELCHANGE(1)` | `0x314dc0` | `PASS` | 实测 `2 (Surface) -> 0 (Unit position) -> 7 (CAM data) -> 2 (Surface)` 全切换成功 |
| `1038` | `Edge line` | `BN_CLICKED(0)` | `0x3135d0` | `PASS` | 精确命中 |
| `1039` | `SPM I` | `BN_CLICKED(0)` | `0x313710` | `PASS` | 精确命中 |
| `1040` | `SPM II` | `BN_CLICKED(0)` | `0x313840` | `PASS` | 精确命中 |
| `1041` | `PSR mask` | `BN_CLICKED(0)` | `0x315b40` | `PASS` | 精确命中 |
| `1042` | `PSR ptn mask` | `BN_CLICKED(0)` | `0x315cb0` | `PASS` | 精确命中 |
| `1043` | `LPR` | `BN_CLICKED(0)` | `0x305950` | `PASS` | 精确命中 |
| `1044` | `PSR mask II` | `BN_CLICKED(0)` | `0x305a80` | `PASS` | 精确命中 |
| `1046` | `E1` | `BN_CLICKED(0)` | `0x305bb0` | `PASS` | 精确命中 |
| `1047` | `E2` | `BN_CLICKED(0)` | `0x305ce0` | `PASS` | 精确命中 |
| `1048` | `E3` | `BN_CLICKED(0)` | `0x305e10` | `PASS` | 精确命中 |
| `1049` | `E4` | `BN_CLICKED(0)` | `0x305fa0` | `PASS` | 精确命中 |
| `1053` | `PSR ptn mask II` | `BN_CLICKED(0)` | `0x3060d0` | `PASS` | 精确命中 |
| `1639` | `Morpholog` | `BN_CLICKED(0)` | `0x307d70` | `PASS` | 精确命中 |
| `2347` | `ExtPM1` | `BN_CLICKED(0)` | `0x307ea0` | `PASS` | 精确命中 |
| `2348` | `ExtPM2` | `BN_CLICKED(0)` | `0x307fd0` | `PASS` | 精确命中 |
| `2629` | `E5` | `BN_CLICKED(0)` | `0x309330` | `PASS` | 模板隐藏，运行时 `Surface` 显示并命中 |
| `2630` | `E6` | `BN_CLICKED(0)` | `0x309460` | `PASS` | 同上 |
| `2631` | `E7` | `BN_CLICKED(0)` | `0x309590` | `PASS` | 同上 |
| `2632` | `E8` | `BN_CLICKED(0)` | `0x3096c0` | `PASS` | 同上 |
| `2633` | `E9` | `BN_CLICKED(0)` | `0x3097f0` | `PASS` | 同上 |
| `2634` | `E10` | `BN_CLICKED(0)` | `0x309920` | `PASS` | 同上 |
| `2635` | `E11` | `BN_CLICKED(0)` | `0x309a50` | `PASS` | 同上 |
| `2636` | `E12` | `BN_CLICKED(0)` | `0x309b80` | `PASS` | 同上 |
| `2832` | `Morpholog Area` | `BN_CLICKED(0)` | `0x309f00` | `PASS` | 精确命中 |
| `1641` | `Bump SPM` | `BN_CLICKED(0)` | `0x309cb0` | `PASS` | 精确命中 |

#### 11.7.2.2 `Surface` 动作按钮、复选框与编辑状态机

| ctrl_id | 标签 | RVA | 弹窗 / 二次调用 | 实测状态 | 净室行为要点 |
|---:|---|---:|---|---|---|
| `1050` | `Box teach` | *(无映射)* | — | `PASS` | 仅状态勾选，无 `BN_CLICKED` 处理器 |
| `1051` | `Tip cutting` | `0x2d9350` | 弹出 **`Tip Cutting Grouping`**（`Group 1`..`Group 8`, IDs `2614..2621`） | `PASS` | 关闭方式 `WM_CLOSE` |
| `1228` | `Simple draw` | `0x2dd150` | — | `PASS` | 切换简化绘制 |
| `1387` | `Draw reject` | `0x2dd940` | — | `PASS` | 切换缺陷框叠加 |
| `1690` | `Min width` | `0x2ddbd0` | — | `PASS` | 切换最小线宽过滤 |
| `1966` | `Use CAM image` | `0x2ddff0` | — | `PASS` | 切换 CAM 底图 |
| `1054` | `Mask mode` | *(GroupBox)* | — | `PASS` | 组框无业务点击逻辑 |
| `1686` | `SR Edge Cutter` | `0x2dea10` | — | `PASS` | 切换防焊裁边 |
| `1722` | `Swap Image` | `0x2ebbf0` | — | `PASS` | 切换当前显示通道（单栏模式交换 `+552` 备用通道） |
| `1058` | `Tie-Bar` | *(映射 `0x2dee80`)* | — | `DISABLED` | 默认 `Surface` 当前状态下禁用 |
| `1640` | `Tip1` | `0x2def10` | — | `PASS`（重测） | 仅调 `UpdateData(TRUE)`；紧跟 `Swap Image (1722)` 首次连续触发曾超时 1 次（`err=1460`），单独触发正常命中。净室实现须保证 `Swap Image` 异步/非阻塞完成刷新 |
| `2328` | `Tip2` | `0x2def20` | — | `PASS` | 仅调 `UpdateData(TRUE)` |
| `2610` | `Prevent dual mask` | `0x2def30` | — | `PASS` | 仅调 `UpdateData(TRUE)` |
| `2611` | `Display All` | `0x2eca50` | — | `PASS` | 切换全部掩膜层叠显 |
| `1763` | `Sel all` | `0x306f80` | — | `PASS` | 全选当前层对象（但无选中可编辑对象框时 `1017/1018/1019` 仍保持禁用） |
| `1017` | `&Del` | *(映射 `0x2f7600`)* | — | `DISABLED` | 即使点击 `Sel all` 后，无选中编辑框时保持禁用 |
| `1018` | `&Ok` | *(映射 `0x313970`)* | — | `DISABLED` | 同上 |
| `1019` | `&Cancel` | *(映射 `0x2e0440`)* | — | `DISABLED` | 同上 |
| `1021` | `Del &all` | `0x305f40` | 弹出 **`Confirm`** | `PASS` | 测试点 `IDNO (7)` 取消 |
| `1007` | `EBGV` | `0x2eb4f0` | — | `PASS`（**慢：`11.6s`**） | 同步执行全图计算（内部调 `0x0090b0`），**主线程阻塞 `11.6s`** 后恢复响应、无崩溃。净室重构应异步化并显示进度/禁用重入 |
| `1720` | `Merge SR Cutter` | `0x317460` | 二次调 `0x315020`（`id_57614`, `caller=0x140317534`） | `PASS` | 合并防焊裁边后切回绘图模式（`57614 Popup draw mode`） |
| `1719` | `Auto Position` | `0x2deaa0` | — | `PASS` | 自动定位 |
| `1718` | `Paint EdgeLine` | `0x2eb660` | — | `PASS` | 绘制边缘线 |
| `2170` | `Paint mask` | `0x2de160` | — | `PASS` | 打开掩膜绘制模式 |
| `1721` | `T. table` | `0x2ddc00` | — | `PASS` | 打开 `Teach table (DLG 270)` |
| `1055` | `Save` | `0x2de000` | 弹出 **`Confirm`**：`"Save data files ?"`（`Yes=6 / No=7`） | `PASS` | 测试点 `IDNO (7)` 取消 |
| `1037` | `E&xit` | `0x2f04d0` | 弹出 **`Confirm`**：`"Exit teach mode ?"`（`Yes=6 / No=7`） | `PASS` | 测试点 `IDNO (7)` 取消 |

#### 11.7.2.3 `CAM data`（`mode = 7`，17/17 全部命中）

| ctrl_id | 标签 | RVA | 弹窗 / 二次调用 | 实测状态 |
|---:|---|---:|---|---|
| `1193` | `CAM data` | *(GroupBox)* | — | `OK`（组框） |
| `1223` | `CAM operation mode` | *(GroupBox)* | — | `OK`（组框） |
| `1219` | `1. Global scaling` | `0x2e88d0` | 二次调 `0x2dd1b0`（`ZoomDlg`, `caller=0x1402e8906`） | `PASS` |
| `1227` | `2. Set ROI` | `0x2e8bd0` | 二次调 `0x2dd1b0`（`ZoomDlg`, `caller=0x1402e8c06`） | `PASS` |
| `1220` | `3. Local scaling` | `0x2e8920` | 二次调 `0x2dd1b0`（`caller=0x1402e8963`）→ 弹出 **`Zoom dlg-1`..`Zoom dlg-4`** | `PASS` |
| `1345` | `ZoomDlg` | `0x2dd1b0` | 弹出 **`Zoom dlg-1`..`Zoom dlg-4`**（4 个独立子窗，支持 `WM_CLOSE`） | `PASS` |
| `1185` | `Load ptn data` | `0x2e7a40` | 文件打开框 **`Open CAM pattern data`**（按钮：`Open(1)`/`Cancel(2)`/`Help(1038)`） | `PASS` |
| `1184` | `Load hole data` | `0x2e87e0` | 文件打开框 **`Open CAM pattern data`**（与 `1185` 共用标题） | `PASS` |
| `1008` | `Create ptn data` | `0x2dc0e0` | — | `PASS` |
| `1196` | `Create hole data` | `0x2dc850` | — | `PASS` |
| `1221` | `Horizontal flip` | `0x2e8980` | — | `PASS` |
| `1224` | `Vertical flip` | `0x2e8a10` | — | `PASS` |
| `1225` | `Transpose` | `0x2e8aa0` | — | `PASS` |
| `1226` | `Rotate CCW` | `0x2e8b30` | — | `PASS` |
| `1195` | `Save Cor. data` | `0x2e92a0` | 文件框 **`Make correction data`**（`FileName` / `FileType`） | `PASS` |
| `1231` | `Match image` | `0x2e9390` | 弹出 **`Open CAM data` (`DLG 132`)**：`Correction data :`、`PSR image :`、`1003`/`1004` (`??..`)、`OK(1)`、`Cancel(2)`、`Swap Image(1022)` | `PASS` |
| `1338` | `Filter hole` | `0x2dd1a0` | — | `PASS` |
| `1346` | `Set` | `0x2dd4e0` | — | `PASS` |
| `1347` | `Create bmp` | `0x2dd660` | — | `PASS` |

#### 11.7.2.4 `Unit position`（`mode = 0`）与 `Teach status (DLG 272)`
- **`Unit position (mode=0)`**：`Combo 1020 -> CUR=0` 切换成功；无独有动作按钮，共用 `Del/Sel all/Ok/Cancel/Save/Del all/T. table/Exit/EBGV/Min width/Draw reject/Simple draw/Swap Image`。样本配方在该模式显示 `Teached objects : 0 | 256`（另见参考截图其他配方显示 `6 | 256`）。
- **`Teach status (DLG 272)`**：
  - `Close (1962)` 命中 `RVA 0x318ca0`，关闭后窗口不可见（`VIS_AFTER=False`）。
  - 包含 **`52` 个 `Static` + `1` 个 `Button`（`Close`）= `53` 个控件**。
  - 修复虚拟化跳过后，断点命中 `CTeachStatus::OnCtlColor (RVA 0x31A010)` 共 **`78`** 条日志记录（`nCtlColor=6` 为静态文本控制类），返回全部 **3 种自定义画刷槽位**（`+0x218`、`+0x228`、`+0x238`，对应 3 个语义着色态；精确 RGB 色值与 48 项映射待 `cleanroom_addendum_teach_status.md` 固化）。

#### 11.7.2.5 其余来自 `teach_msgmap.txt` 的静态消息处理器（未逐一点测）
- **画布重绘**：`WM_PAINT (0x00F)` → `0x318770`。
- **编辑框变更 (`EN_CHANGE = 0x300`)**：`1028 -> 0x2d7e00` · `1029 -> 0x2e1fa0` · `1030 -> 0x2e21f0` · `1036 -> 0x2da740` · `1188 -> 0x2db1b0` · `1197 -> 0x2dc0d0` · `1198 -> 0x2dcea0` · `1199 -> 0x2dceb0` · `1200 -> 0x2dd170` · `1201 -> 0x2dd670` · `1202 -> 0x2dd680` · `1350 -> 0x2dd8d0` · `1356 -> 0x2dd920` · `1357 -> 0x2dd930` · `1358 -> 0x2dd970` · `1359 -> 0x2dd980` · `1045 -> 0x2ddad0` · `1052 -> 0x2ddb40` · `1546 -> 0x2ddb60` · `1339 -> 0x2ddbb0` · `1699 -> 0x2ddbf0` · `2657 -> 0x2defd0` · `2858 -> 0x2e2420` · `2856 -> 0x2e2450`。
- **下拉其他通知 (`CBN_DROPDOWN = 7`)**：`1020 -> 0x2d9a70`。
- **其余按钮/开关**：`1034/1035 (Top/Bottom, 隐藏) -> 0x2d7f40/0x2d7f70` · `57607 (Print) -> 0x2d8450` · `1022 (Bright mask) -> 0x2dd160` *(注：消息表内同时存在早期项 `0x2da730`，后者覆盖前者)* · `1150/1151 (隐藏 Paint pad/Undo) -> 0x2dac40/0x2dacc0` · `1148 (Dark pattern) -> 0x2dad50` · `1159..1162 (Line/Fence/Center/Path) -> 0x2fd970/0x2fd9a0/0x2fd9d0/0x2fda00` · `1001 (Chg Ptn) -> 0x2dcec0` · `1257 (Same GV) -> 0x2dd180` · `1336 -> 0x2dd190` · `1388 (By size) -> 0x2dd990` · `1352 (Size check) -> 0x2dda40` · `1002..1005 (BVH/DVH/BLVH/DLVH) -> 0x2ddae0/0x2ddb00/0x2ddb10/0x2ddb30` · `1493 (Fix line) -> 0x2ddb50` · `1023 (Strip level) -> 0x2ddb70` · `1685 (Reserve skeleton) -> 0x2ddbc0` · `1258 (Erode from) -> 0x2ddbe0` · `1713 (Change pxls) -> 0x2eb620` · `1755 (Exp EdgeLine) -> 0x2ddc10` · `1756 (Modify) -> 0x306cb0` · `1764 (隐藏 Recover) -> 0x2ddf20` · `2125 (By Island) -> 0x2de120` · `1724 (隐藏 Load Cam) -> 0x2ec310` · `1723 (隐藏 Auto Surface) -> 0x3175a0` · `1674 (Fence type) -> 0x2def40` · `1673 (Cross type) -> 0x2def80` · `2796/2797/2821/2822 (小微调按钮) -> 0x2eca70/0x2df720/0x2df7b0/0x2df850` · `2126 (USE AutoTirgger) -> 0x2df980` · `2850..2855 (Diameter A..D type) -> 0x2dfb80/0x2dfbf0/0x2dfc60/0x2dfcd0/0x2dfd40/0x2dfdb0` · `2861 (Median) -> 0x2dfe30` · `3987 -> 0x2e0190`。
- **右键上下文命令（`57610..57654` / `32934`）**：见 `cmd_handler_matrix.md` 第三部分。

---

## 三、净室实现必读的三大渲染与生命周期陷阱

1. **陷阱一：`WS_CLIPCHILDREN = 0` + 自绘白底遮蔽底层叠加层（`Teached objects :` 空白根因）**
   - `DLG 111` 窗口样式为 `0x94c000c4`（未设置 `WS_CLIPCHILDREN`）。
   - 若将虚拟化静态控件叠加层（`OverlayHost`）置于 `Z-order BOTTOM`，`CTeachForm::OnPaint (0x318770)` 直接在对话框客户区绘制右上 `#FFFFFF` 白底面板时会盖住叠加层上的 **`Teached objects :`** 标签（`id=-1`, `rect=[1024,62,1140,78]` 像素区间）。
   - **修复/净室要求**：对 `Teach window`（模板 `195` 控件）与自绘型对话框禁用底层静态控件剥离，保留全部原生静态标签（或在净室单画布自绘 UI 中统一按层次顺序绘制背景→图像→矢量→文本，绝不混用未裁剪 Z-order）。

2. **陷阱二：依赖原生静态句柄的 `WM_CTLCOLORSTATIC` 着色（`Teach status` 变平灰根因）**
   - `DLG 272` 含 `52` 个状态 `Static` 子窗，基线程序靠 `CTeachStatus::OnCtlColor (0x31A010)` 返回 3 种自定义画刷上色。
   - 若虚拟化层无条件剥离无 `SS_NOTIFY` 的 `Static` 控件，父窗将不再收到 `WM_CTLCOLORSTATIC`，导致全部 48 项状态格退化为平灰 `#F0F0F0`。
   - **修复/净室要求**：垫片层按模板标题 `Teach window`（`cdit=195`） / `Teach status`（`cdit=53`）跳过虚拟化（`VirtualUiShim` `parse_and_strip` 已在开启现代 UI 叠加层的隔离桌面验证：`OVERLAYS=0`，`DLG 111` 保留 `24` 个 `Static` 且 `Surface` 下 `Teached objects : 5 | 256`、`Unit position` 下 `0 | 256` 与左上 `X/Y/GV` 坐标条均完整恢复；`DLG 272` 保留 `52` 个原生 `Static`、`OnCtlColor 0x31A010` 命中 `20+` 次并返回全部 3 种画刷句柄；同时其余 `68` 个普通对话框仍正常走叠加层虚拟化）。净室实现则直接按状态模型表渲染语义背景色块，避免依赖系统消息回调。
   - *诚实备注*：无头隔离虚拟桌面下截图接口对 `DLG 272` 返回全黑帧，彩色视觉效果需在真实交互桌面人工确认。

3. **陷阱三：多通道下 `Option+0x28` 循环缓冲缺陷（`Teach` 中/右栏 `#F0F0F0` 灰底根因）**
   - 选项 `Circulate buffer on teach`（`DLG 195` 控件 `1547` / `0x60B` → `全局 `g_Option+0x28`（独立于配方 `.opt 312 B`））构造默认置 `1`（`0x24D68C`），唯一写入函数 `0x24CB50 -> 0x24CD89` 在每次准备阶段 `0x34D340` 重写回 `1`。
   - 多通道模式下该标志会释放 `main+280[idx+1]` 并进入 `0x2E0E30`（硬编码 `pane[1]=NULL`, `pane[2]` 未初始化且 `pane_count=3`）。
   - **修复/净室要求**：在 `0x24CB50` 返回后于内存中清零 `Option+0x28`（不修改磁盘 `.inspoption`/`.opt` 与 `OptionDlg+0x2B0`），即可恢复走完整缓冲 `0x2E0450`；净室架构应始终为所有有效通道独立维护像素缓冲与生命周期。

4. **附带交互细节**
   - 叠加层开启时，在无头隔离环境下对 `Select image (DLG 192)` 连续快速发送单选点击再立刻确认可能丢失文件弹窗；改用显式选中状态 + 通知消息（或单次确认）稳定弹出。
   - 挂载保护清单（`RuntimeHook`）：保留严格动态库白名单与 Crash Guards 1–7（`0x2A40A0`、`UpdateData`、4 处绘图句柄自动配对释放、`0x0B1270`、`+0xB1420`、`+0xB1430`、`RawImgBuf` `0x488` 字节清零）及 `0x24CB50` 旁路。

---

## 十二、配方与配置二进制结构全量 Schema（含 5 个新发现扩展名）

> **文档性质**：基于目标主程序只读静态反汇编（`llvm-objdump` + 序列化函数 `vtable+0x80`/`0x78` 及流读写封装追踪）与脱敏样本配方（`MODEL-A01`、`MODEL-C03`）交叉核验生成。所有厂商名、品牌、路径与料号均已脱敏。未能由反汇编或界面数据交换确认的字段，一律如实标注 `reserved/unknown` 并附样本实测值，绝不臆测语义。

---

### 12.0 通用二进制帧规范：`VERSION CODE <N>`（128 B 块）

所有主要配方文件均嵌入由辅助函数 `RVA 0x002090(stream, ver)` 写入的 **固定 128 字节 ASCII 版本块**：
- 前缀为 `"VERSION CODE <N>"`（如 `"VERSION CODE 0"`、`"VERSION CODE 1"`..`"VERSION CODE 9"`），其余字节全填 `0x00`。
- 无全文件统一头魔数（例外：`.avd` 掩码容器以 16 B ASCII 头部起始；`.tol_PSR` 首部 `0x000..0x07F` 直接为 `"VERSION CODE 1"`）。
- 所有整数均为 **小端 `i32` / `u32`**，浮点为 **IEEE-754 `f32`**（如 `0x40000000 = 2.0f`）。
- 存在同名伴生 ASCII 导出文件（供人工排查，不作唯一真相源）：`.ctt1`、`.ctt_PSR1`、`.ctt_ReInsp1`、`.prm_PSR1`、`.tol_exp`。

---

### 12.1 全配方文件总览表（含 5 个新发现扩展名）

| 文件扩展名 | 实测字节数 | 序列化 RVA（写 / 读） | `VERSION CODE` 标记偏移 | 完整度 |
|---|---:|---|---|---|
| `.opt` | `312 B` | `0x20C9D0` / `0x20CEF0` | `0x084` (`v0`) | **100% 字节对齐**（`132 + 128 + 52 = 312 B`） |
| `.sin` | `308 B` | `0x2A4940`→`0x015DD0` / `0x2A4A10`→`0x015F00` | `0x050` (`v1`) | **100% 字节对齐**（`80 + 128 + 96 + 4 = 308 B`） |
| `.vsd` | `256 B` | `0x23E760` / `0x23E990` | `0x06C` (`v1`) | **100% 字节对齐**（`108 + 128 + 20 = 256 B`） |
| `.Unitorg` | `32 B` | `0x339030` / `0x339140` | 无 | **100% 字节对齐** |
| `.igd` | `96 B` | `0x0B9730` / `0x0B9A30` | 无 | **100% 字节对齐** |
| `.histo` | `12 B` | `0x0ACE60` / `0x0ACF50` | 无 | **100% 字节对齐** |
| `.ctt` | `164 B` | `0x04B310` / `0x04BE60` | 无 | **100% 字节对齐**（伴生 `.ctt1`） |
| `.ctt_PSR` | `144 B` | `0x04CFC0` / `0x04D600` | 无 | **100% 字节对齐**（伴生 `.ctt_PSR1`） |
| `.ctt_ReInsp` | `96 B` | `0x04E850` / `0x04ED80` | 无 | **100% 字节对齐**（伴生 `.ctt_ReInsp1`） |
| `.ThreadSetting` | `80 B` | `0x31EB90` / `0x31EE70` | 无 | **100% 字节对齐** |
| `.aic` | `218 B` | `0x0AFCA0` / `0x0AFE50` | 无 | **结构对齐**（`8 + 2×(5×21) = 218 B`） |
| `.pos` | `570 B` | `0x1E5680` / `0x1E60A0` | `0x098` (`v0`), `0x196` (`v1`) | 顶层双分支 + 2 版本块 |
| `.tol` / `.tol_bot` | `2,873 B` | `0x0238D0` / `0x024300` | 13 处（`0x1E9..0xA81`） | 主对象 `753 B` + 9 子对象（余下为嵌套子表） |
| `.tol_PSR` | `2,676 B` | `0x02CA50` / `0x02CD50` | 10 处（`0x000..0x9BC`） | 顶层 `97 B` + 嵌套子块（`0x000..0xA73`） |
| `.Open_Tol` | `672 B` | `0x087100` / `0x0880B0` | 无 | 主体 `528 B` + 子对象 `96 B` + 尾 `48 B` |
| `.par` / `.par_bot` | `1,641 B` | `0x01A740` / `0x01AE50` | 8 处（`0x15C..0x5D9`） | 主体 `734 B` + 8 子对象（含 `.ctt` 联动） |
| `.prm_PSR` | `740 B` | `0x201AD0` / `0x201FA0` | 2 处（`0x1B0`, `0x258`） | 主体 `160 B` + 4 子对象（含 `.ctt_PSR` 联动） |
| `.bump` | `1,020 B` | `0x060F90` / `0x060870` | 5 处（`0x0F4..0x378`） | 主体 `736 B` + 2 子对象 `280 B` + `4 B` |
| `.ipd` | `192 B` | `0x156F90` / `0x157060` | 无 | **100% 字节对齐**（`12 × 16 B`） |
| `.set`（机台配置） | `88 B` / `92 B` | 外部配置文件（见 §5） | 无 | `22 × u32`（特例版 `23 × u32`） |
| `.barcode`（新发现） | `54 B` / `100 B` | `0x0147D0` / `0x015850` | 无 | `8 + 46 × N`（`N=1→54 B`, `N=2→100 B`） |
| `.gps`（新发现） | `16 B` | `0x0A9C50` / `0x0A9D60` | 无 | **100% 字节对齐**（`4 × i32`） |
| `.mdt`（新发现） | `5 B` | `0x2098A0` / `0x209950` | 无 | **100% 字节对齐**（`i32 + u8`） |
| `.prm_PSR_ptn`（新发现） | `52 B` | `0x203830` / `0x203A20` | 无 | **100% 字节对齐**（`13 × i32`） |
| `.stg_lot`（新发现） | `8 B` | `0x24DE10` / `0x24DF10` | 无 | **100% 字节对齐**（`2 × i32`） |

> 注：`.rcp` / `.img` 扩展名在目标程序字符串表中未检出引用；离线整条带图像分片采用 **`%1d-%1d.jpg`**、**`_pad.jpg`**、**`_PSR.jpg`**、**`_Open.jpg`** 命名规则（`RVA 0x425B80`、`0x45FEA8..0x45FEC8`），与 `.set` 中分图数量字段联动。

---

### 12.2 精确对齐的小型二进制结构（字段级表）

#### 12.2.1 `.opt`（配方级选项，`312 B`，`RVA 0x20C9D0`）

> **关键区分**：配方 `.opt`（`312 B`）与全局机台设置 **`DLG 195`（`.inspoption`，由 `RVA 0x24CB50` 写入全局结构 `0x516770`）** 属于两个独立对象。`DLG 195` 控件 `1547`（`"Circulate buffer on teach"`）映射的是 `[dlg195+0x2B0]` → 运行时 `g_Option + 0x28`，**切勿与 `.opt` 偏移 `0x074`（`[optDlg+0x198]`）混淆**。

| 偏移 | 类型 | 大小 | 样本值 (`MODEL-A01`) | 含义 / 单位 | 关联对象偏移 / 控件 |
|---|---|---:|---|---|---|
| `0x000` | `i32` | 4 | `0` | `reserved/unknown` | `[opt + 0x104]` |
| `0x004` | `i32` | 4 | `1` | `reserved/unknown` | `[opt + 0x108]` |
| `0x008` | `i32` | 4 | `0` | `reserved/unknown` | `[opt + 0x10C]` |
| `0x00C` | `i32` | 4 | `1` | `reserved/unknown` | `[opt + 0x110]` |
| `0x010` | `i32` | 4 | `1` | `reserved/unknown` | `[opt + 0x114]` |
| `0x014` | `i32` | 4 | `1` | `reserved/unknown` | `[opt + 0x118]` |
| `0x018` | `i32` | 4 | `0` | `reserved/unknown` | `[opt + 0x11C]` |
| `0x01C` | `i32` | 4 | `0` | `reserved/unknown` | `[opt + 0x130]` |
| `0x020` | `i32` | 4 | `10000` | `reserved/unknown`（疑似上限/像素或 µm 阈值） | `[opt + 0x138]` |
| `0x024` | `i32` | 4 | `10000` | `reserved/unknown`（疑似下限/匹配阈值） | `[opt + 0x134]` |
| `0x028` | `i32` | 4 | `1246424088` | 临时栈值 `[rsp+0x70]`（未清零残值/时间戳特征） | 栈变量写入 |
| `0x02C` | `i32` | 4 | `1246424088` | 临时栈值 `[rsp+0x70]`（同上） | 栈变量写入 |
| `0x030` | `i32` | 4 | `0` | `reserved/unknown` | `[opt + 0x124]` |
| `0x034` | `i32` | 4 | `1246424088` | 临时栈值 `[rsp+0x70]`（同上） | 栈变量写入 |
| `0x038` | `i32` | 4 | `0` | `reserved/unknown` | `[opt + 0x12C]` |
| `0x03C` | `i32` | 4 | `33524160` | 临时栈值 `[rsp+0x80]`（栈垃圾/保留槽） | 栈变量写入 |
| `0x040` | `i32` | 4 | `33524160` | 临时栈值 `[rsp+0x80]`（同上） | 栈变量写入 |
| `0x044` | `i32` | 4 | `0` | `reserved/unknown` | `[opt + 0x13C]` |
| `0x048` | `i32` | 4 | `1` | `reserved/unknown` | `[opt + 0x140]` |
| `0x04C` | `i32` | 4 | `300` | `reserved/unknown` | `[opt + 0x144]` |
| `0x050` | `i32` | 4 | `1000` | `reserved/unknown` | `[opt + 0x148]` |
| `0x054` | `i32` | 4 | `0` | `reserved/unknown` | `[opt + 0x154]` |
| `0x058` | `i32` | 4 | `0` | `reserved/unknown` | `[opt + 0x158]` |
| `0x05C` | `i32` | 4 | `16` | `reserved/unknown` | `[opt + 0x15C]` |
| `0x060` | `i32` | 4 | `1` | `reserved/unknown` | `[opt + 0x160]` |
| `0x064..0x06F` | `i32[3]` | 12 | `0, 0, 0` | `reserved/unknown` | `[opt + 0x164..0x16C]` |
| `0x070` | `i32` | 4 | `1` | `reserved/unknown` | `[opt + 0x128]` |
| `0x074..0x083` | `i32[4]` | 16 | `1, 0, 0, 0` | `reserved/unknown`（注意 `0x074` **不是** `DLG 195` `1547`） | `[opt + 0x198..0x1A4]` |
| `0x084..0x103` | `char[128]` | 128 | `"VERSION CODE 0\0..."` | 128 B 版本块 | `RVA 0x002090(0)` |
| `0x104` | `i32` | 4 | `0` | `reserved/unknown`（默认 `0`） | `[opt + 0x0F0]` |
| `0x108` | `i32` | 4 | `-1` | `reserved/unknown`（默认 `-1`） | `[opt + 0x0EC]` |
| `0x10C` | `i32` | 4 | `0` | `reserved/unknown` | `[opt + 0x250]` |
| `0x110` | `i32` | 4 | `-1` | `reserved/unknown`（默认 `-1`） | `[opt + 0x0E8]` |
| `0x114` | `i32` | 4 | `0` | `reserved/unknown` | `[opt + 0x254]` |
| `0x118` | `i32` | 4 | `1` | `reserved/unknown` | `[opt + 0x258]` |
| `0x11C` | `i32` | 4 | `14` | `reserved/unknown` | `[opt + 0x25C]` |
| `0x120..0x133` | `i32[5]` | 20 | `0,0,0,0,0` | `reserved/unknown` | `[opt + 0x260..0x270]` |
| `0x134` | `i32` | 4 | `0` | `ComboBox` 当前选中索引（`CB_GETCURSEL 0x147` @ `0x20CA11`） | `[opt + 0x17C]` / `[+0x2B8]` |

#### 12.2.2 `DLG 195`（全局设置 / `.inspoption`）关键 DDX 映射（`RVA 0x24CB50`）

| `DLG 195` 控件 ID | 标签 | 对话框偏移 | 运行时 `g_Option (0x516770)` / 目标偏移 | 默认值 | 说明 |
|---:|---|---|---|---|---|
| `1158` (`0x486`) | `Resolution` | `[dlg+0x254]` | `[dst+0x22A0]` | - | 像素分辨率（µm/px） |
| `1085` (`0x43D`) | `Num of snap shot` | `[dlg+0x258]` | `[dst+0x22A8]` | - | 抓拍张数 |
| `1046` (`0x416`) | `JPEG teach image ----` | `[dlg+0x25C]` | `u8[dst+0x22AC]` | - | 示教图保存为 JPEG |
| `1159` (`0x487`) / `1086` (`0x43E`) | `Cell width / height` | `[dlg+0x260/0x264]` | `[dst+0x60]` (`>= 10` 钳制) | `>= 10` | 拒绝块单元格宽高（px） |
| `1022` (`0x3FE`) | `Enable`（Reject block） | `[dlg+0x268]` | `u8[dst+0x5D]` | - | 启用拒绝块显示 |
| `1256` (`0x4E8`) | `PSR inspcetion` | `[dlg+0x26C]` | `u8[dst+0x52]` | - | 原文拼写 `inspcetion` |
| `1124` (`0x464`) | `Coordinate in strip map` | `[dlg+0x270]` | `u8[g_Option+0x55]` | - | 条带图坐标开关 |
| `1122` (`0x462`) | `Use block code` | `[dlg+0x274]` | `u8[g_Option+0x58]` | - | 使用块代码 |
| `1023` (`0x3FF`) | `Enable VS` | `[dlg+0x278]` | `u8[g_Option+0x64]` | **强制置 `1`** | `0x24CCA3` 写入常量 `1` |
| `1092`/`1090` (`0x444/0x442`) | `VS` 相关数值 | `[dlg+0x27C/0x280]` | `[g_Option+0x50/0x4C]` | - | `unknown` |
| `1337`/`1344`/`1093` | 数值项 | `[dlg+0x284..0x28C]` | `[dst+0x4C]`, `[g_Option+0x44 (>=200)]`, `[g_Option+0x3C]` | - | `0x24CD0C` 强制下限 `200` |
| `1385`/`1257`/`1390` | 开关/参数 | `[dlg+0x290..0x298]` | `[g_Option+0x32]`, `[dst+0x54]`, `[dst+0x53]` | - | `unknown` |
| `1403`/`1405`/`1406`/`1408` | `Image VRS` 等 | `[dlg+0x29C..0x2A8]` | `[dst+0x40]`, `[g_Option+0x34/0x38/0x31]` | - | `unknown` |
| **`1547` (`0x60B`)** | **`Circulate buffer on teach`** | **`[dlg+0x2B0]`** | **`u8[g_Option+0x28]`** | **`1`**（`0x24D68C`） | 多分图循环缓冲开关；开启后示教切图易覆盖相邻缓冲区 |
| **`1024` (`0x400`)** | **`Reverse image sequence`** | **`[dlg+0x2B4]`** | `u8[dst+0x3D]` | - | 受 `[0x5164C8]`/`[0x5164F4]` 门控 |
| **`1025` (`0x401`)** | **`Auto TCP reconnection`** | **`[dlg+0x2B8]`** | 仅 DDX | - | 自动重连 |
| `1638` (`0x666`) | `unknown` | `[dlg+0x2BC]` | `[dst+0x38]` | - | - |

#### 12.2.3 `.sin`（条带信息，`308 B`，`RVA 0x015DD0`）

| 偏移 | 类型 | 大小 | 样本值 (`MODEL-A01`) | 含义 / 单位 | 对象偏移 |
|---|---|---:|---|---|---|
| `0x000` | `i32` | 4 | `0` | `reserved/unknown` | `[obj + 0x1C]` |
| `0x004` | `i32` | 4 | `1` | `reserved/unknown` | `[obj + 0x18]` |
| `0x008` | `i32` | 4 | `42400` | 条带总长/步距（疑似 µm 或 px） | `[obj + 0x20]` |
| `0x00C` | `i32` | 4 | `6` | 定位点/组数 | `[obj + 0x14]` |
| `0x010` | `i32` | 4 | `31` | 计数/列数 | `[obj + 0x10]` |
| `0x014` | `i32[2]` | 8 | `(2034, 1367)` | 二维基准坐标 `(x, y)` | `[obj + 0x24]` |
| `0x01C` | `i32` | 4 | `6` | 有效条带框数（对应 `DLG 272` `u32[+0x5C] == 6`！） | `[obj + 0x5C]` |
| `0x020` | `i32[12]` | 48 | `5050, 7322, 982, 7217, ...` | 6 组 `(x, y)` 基准坐标数组 | `[obj + 0x2C]` |
| `0x050` | `char[128]` | 128 | `"VERSION CODE 1"` | 128 B 版本块 | `RVA 0x002090(1)` |
| `0x0D0` | `i32[12]` | 48 | `31, 31, 0, ...` | 扩展数组 A（`reserved/unknown`） | `[obj + 0x64]` |
| `0x100` | `i32[12]` | 48 | `3, 3, 0, ...` | 扩展数组 B（`reserved/unknown`） | `[obj + 0x94]` |
| `0x130` | `i32` | 4 | `2` | 尾部版本/模式标志（`RVA 0x015ED8` 尾调写入） | `[obj + 0x60]` |

#### 12.2.4 `.vsd`（视觉分块/有效区域，`256 B`，`RVA 0x23E760`）

| 偏移 | 类型 | 大小 | 样本值 (`MODEL-A01`) | 含义 / 对象偏移 |
|---|---|---:|---|---|
| `0x000` | `i32` | 4 | `2` | 分组 A 模式 `[+0x14]` |
| `0x004` | `i32[2]` | 8 | `(443, 6783)` | 矩形起点 `(x0, y0)` `[+0x18]` |
| `0x00C` | `i32[2]` | 8 | `(16137, 50088)` | 矩形终点 `(x1, y1)` `[+0x20]` |
| `0x014` | `i32[2]` | 8 | `(90, 0)` | 偏移/容差 A `[+0x58]` |
| `0x01C` | `i32[2]` | 8 | `(90, 0)` | 偏移/容差 B `[+0x60]` |
| `0x024` | `i32` | 4 | `2` | 分组 B 模式 `[+0x10]` |
| `0x028` | `i32[2]` | 8 | `(444, 6783)` | 矩形起点 `(x0, y0)` `[+0x28]` |
| `0x030` | `i32[2]` | 8 | `(16138, 50087)` | 矩形终点 `(x1, y1)` `[+0x30]` |
| `0x038` | `i32[2]` | 8 | `(86, 0)` | 偏移/容差 C `[+0x68]` |
| `0x040` | `i32[2]` | 8 | `(86, 0)` | 偏移/容差 D `[+0x70]` |
| `0x048` | `i32` | 4 | `0` | 分组 C 模式 `[+0x0C]` |
| `0x04C` | `i32[2]` | 8 | `(0, 0)` | 全幅起点 `[+0x38]` |
| `0x054` | `i32[2]` | 8 | `(16383, 59999)` | 全幅终点 `[+0x40]` |
| `0x05C..0x06B` | `i32[4]` | 16 | `(0,0), (0,0)` | 扩展容差 `[+0x78]`, `[+0x80]` |
| `0x06C` | `char[128]` | 128 | `"VERSION CODE 1"` | 128 B 版本块 |
| `0x0EC` | `i32` | 4 | `2` | 重复写入模式 `[+0x10]` |
| `0x0F0..0x0FF` | `i32[4]` | 16 | `(0,0), (0,0)` | 扩展坐标 `[+0x48]`, `[+0x50]` |

#### 12.2.5 其余完整对齐小文件

- **`.Unitorg`（`32 B`，`RVA 0x339030`）**：`4 × i32[2]`，依次 `[+0xB8]`, `[+0xC0]`, `[+0xA8]`, `[+0xB0]`（样本全 `0`）。
- **`.igd`（`96 B`，`RVA 0x0B9730`）**：`24 × i32`，对应 `[+0xF8 .. +0x154]`；样本 `[0]=1054, [2]=16053`，其余 `0`（语义 `reserved/unknown`）。
- **`.histo`（`12 B`，`RVA 0x0ACE60`）**：`3 × i32`：`0x000` `[+0x1F0]` 样本 `78`（低阈值/参考灰度）、`0x004` `[+0x218]` 样本 `128`（中值/中心灰度）、`0x008` `[+0x21C]` 样本 `0`（保留/模式）。
- **`.aic`（`218 B`，`RVA 0x0AFCA0`）**：`0x000..0x007` = `i32[2]`（`[+0xF0], [+0xEC]`）；其后循环体每组 `4 + 16 + 1 = 21 B`，共 2 组 × 5 = `210 B`（`8 + 210 = 218 B`），样本见 `0x00C = 92`, `0x021 = 98`（`reserved/unknown`）。
- **`.ctt`（`164 B`，`RVA 0x04B310`）**：`41 × i32/f32`：
  - `0x000..0x06B`：`27 × i32`（`[+0x1478..0x143C]`，`reserved/unknown`，样本全 `0`）
  - `0x06C..0x07B`：`4 × i32` = `Normal/LPR/PSR/Slot TriggerDist`（`[+0x13F4, +0x13F0, +0x13F8, +0x13FC]`，样本 **`8, 8, 5, 0`**，经伴生 `.ctt1` 核实！）
  - `0x07C..0x08B`：`4 × f32` = `Inner Stretching`（`[+0x1404, +0x1400, +0x1408, +0x140C]`，样本 **`2.0, 2.0, 2.0, 0.0`**）
  - `0x08C..0x09B`：`4 × f32` = `Outer Stretching`（`[+0x1414, +0x1410, +0x1418, +0x141C]`，样本 **`2.0, 2.0, 2.0, 0.0`**）
  - `0x09C..0x0A3`：`2 × i32`（`[+0x148C, +0x1490]`，`reserved/unknown`）
- **`.ctt_PSR`（`144 B`，`RVA 0x04CFC0`）**：`36 × i32/f32`：`0x000..0x05B` 为 `23 × i32` 保留/关联字段；`0x05C..0x06B` = 4 组 `TriggerDist`（样本 **`8, 0, 0, 0`**）；`0x06C..0x07B` = `Inner Stretching`（样本 **`2.0, 0, 0, 0`**）；`0x07C..0x08B` = `Outer Stretching`（样本 **`2.0, 0, 0, 0`**）；`0x08C` 为尾部 `i32`（样本 `0`）。
- **`.ctt_ReInsp`（`96 B`，`RVA 0x04E850`）**：`24 × i32/f32`：`0x000..0x00F` = 4 组 `TriggerDist`（样本 **`12, 0, 0, 0`**）；`0x010..0x01F` = `Inner Stretching`（样本 **`2.0, 0, 0, 0`**）；`0x020..0x02F` = `Outer Stretching`（样本 **`2.0, 0, 0, 0`**）；`0x030..0x05F` = `12 × i32`（样本全 `0`，`reserved/unknown`）。
- **`.ThreadSetting`（`80 B`，`RVA 0x31EB90`）**：`20 × i32`，依次 `[+0xE8..0x104, +0x12C, +0x108..0x128, +0x134, +0x130]`（样本全 `0`，线程数/绑核开关保留）。

---

### 12.3 新发现 5 个辅助配方扩展名

| 扩展名 | 大小公式 | 序列化 RVA | 字段明细 / 样本值 |
|---|---|---|---|
| `.barcode` | `8 + 46 × N`（`N=1→54 B`, `N=2→100 B`） | `0x0147D0` | `0x000: i32 count (N)`；每条 `46 B` 含 `10×i32 + 2×u8`?（实际循环内 `11×4 + 2×1 = 46 B`：含 2 个标志字节 + 坐标/尺寸；样本 `MODEL-A01 N=2`、`MODEL-C03 N=1`），尾 `4 B` 疑似校验/附加参数（`MODEL-A01` 首 16 B = `02 00 00 00 8f 1b 00 40 01 00 00 00 1e 00 00 00`） |
| `.gps` | `16 B` | `0x0A9C50` | `4 × i32`（`[+0xE8..+0xF4]`，样本全 `0`，`reserved/unknown`） |
| `.mdt` | `5 B` | `0x2098A0` | `0x000: i32 [+0x20]`（样本 `0`），`0x004: u8 [+0x08]`（样本 `1`） |
| `.prm_PSR_ptn` | `52 B` | `0x203830` | `13 × i32`（`[+0x104..+0x134]`，样本全 `0`，`reserved/unknown`） |
| `.stg_lot` | `8 B` | `0x24DE10` | `0x000: i32 [+0x258]`（样本 `300`），`0x004: i32 [+0x250]`（样本 `10`） |

---

### 12.4 大型复合配方文件分块映射（主对象 + 子对象 + 版本块）

以下 7 个文件由**主对象 + 多个嵌套子对象**按固定顺序串联写入，每进入一个带版本子对象前插入 128 B `"VERSION CODE <N>"` 块；未逐字段反编译出 DDX 业务名的偏移统一标为 `reserved/unknown`。

| 文件 | 总字节 | 顶层序列化器与字节组成 | 已核验 `VERSION CODE` 块偏移 | 关键子对象 RVA 与样本特征 |
|---|---:|---|---|---|
| `.pos` | `570 B` | `0x1E5680`（含 2 处 128 B 版本块，双分支条件写入） | `0x098 (v0)`, `0x196 (v1)` | `0x000..0x097` 为 `152 B` 基准阵列（样本可见 `0x4A4AEC78` 等 32 位值，`0x080..0x08F` 连续 4 个）；`0x118..0x195` 为 `126 B`；`0x216..0x239` 为 `36 B` |
| `.tol` / `.tol_bot` | `2,873 B` | `tol_main (0x0238D0, 753 B)` + 9 个子对象静态合计 `988 B` + 嵌套二级子块 `1,132 B` | `0x1E9(v1)`, `0x261(v1)`, `0x2ED(v2)`, `0x371(v3)`, `0x3F9(v4)`, `0x4AD(v1)`, `0x6FD(v5)`, `0x795(v6)`, `0x819(v2)`, `0x8ED(v7)`, `0x975(v8)`, `0x9FD(v8)`, `0xA81(v9)` | 子对象：`0x1D3A20(68 B→0x18EA80)`, `0x1C7470(100 B)`, `0x066150(24 B→0x054B80)`, `0x065040(28 B)`, `0x0A0830(24 B→0x189A20)`, `0x1C7780(452 B)`, `0x1C8010(44 B)`, `0x09DEF0(40 B)`, `0x1C8170(208 B)`。伴生 `.tol_exp` 明文导出 `PSR Pattern maskII Enable / Scratch Level / Size / Bright Pit / Pit / Discolor / Open Level / AbsGV / AMM / RelativeSpec` |
| `.tol_PSR` | `2,676 B` | 顶层 `0x02CA50` (`97 B`, 24×4+1 B) + 由 `0x074770` 等父级串联 10 个子块 | `0x000(v1)`, `0x0B0(v2)`, `0x280(v1)`, `0x364(v1)`, `0x524(v2)`, `0x724(v3)`, `0x7A8(v3)`, `0x8A0(v4)`, `0x934(v5)`, `0x9BC(v5)` | 样本 `0x080..0x0AF` 交错 `-1`；`0x130..0x17F` 呈现容差三元组规律（如 `-1, 0, -999, 70, 5`；`-1, 0, -999, 60, 50`），共 `221` 个非零 `u32` |
| `.Open_Tol` | `672 B` | `opentol_main (0x087100, 528 B = 132×4)` + `0x07F570 (96 B = 24×4)` + 嵌套 `0x1A0630 (48 B)` = **`672 B`** | 无 | 同步联动 `.ctt_ReInsp (0x04E850)`；样本首 4 字段 `1, -1, 0, 60`（启用/掩码/阈值） |
| `.par` / `.par_bot` | `1,641 B` | `par_main (0x01A740, 734 B)` + 8 子对象 `336 B` + 嵌套二级块 `571 B` | `0x15C(v1)`, `0x1F8(v1)`, `0x27D(v2)`, `0x305(v3)`, `0x389(v4)`, `0x431(v1)`, `0x551(v5)`, `0x5D9(v6)` | 子对象：`0x090510(16 B)`, `0x1C5800(16 B)`, `0x1C3170(12 B)`, `0x08EE90(28 B)`, `0x05A130(40 B)`, `0x09F4A0(16 B)`, `0x1C3280(188 B)`, `0x09D760(20 B)`；同步联动 `.ctt (0x04B310)` |
| `.prm_PSR` | `740 B` | `prmpsr_main (0x201AD0, 160 B = 40×4)` + `0x1EAE10` / `0x1E8520` / `0x1E85A0` / `0x1E8620`（走 `vtable+0x78` 读） | `0x1B0(v1)`, `0x258(v2)` | 同步联动 `.ctt_PSR (0x04D600)`；伴生 `.prm_PSR1` 含 `TriggerDist / Inner Stretching / OuterStretching` |
| `.bump` | `1,020 B` | `bump_main (0x060F90, 736 B)` + `0x05D200 (112 B)` + `0x05ADC0 (168 B)` + `4 B` 尾部 | `0x0F4(v0)`, `0x180(v1)`, `0x244(v2)`, `0x2DC(v1)`, `0x378(v3)` | 样本首 4 字段 `12, 85, 65, 5`（高度/灰度上下限与数量参数） |

> 注：`.tol`、`par`、`.bump` 的每个 `VERSION CODE` 子块边界已由样本扫描精确定位，但单个子块内上百个 `i32/f32` 字段与各参数弹窗（如 `DLG 179` 等）DDX 的一一映射需与 `@gdd-auditor` 的 `control179_ddx_tables.md` 联用，本文未强行猜测未验证字段语义。

---

### 12.5 机台配置 `.set` 文件实测对比（`88 B` = `22×u32`，特例版 `92 B` = `23×u32`）

在只读样本目录中共发现 6 份 `.set` 配置（原文件名已脱敏），全部以小端 `u32` 数组存储；其中 **`u32[12] + 1`** 经隔离实机核验等于运行时分图总数变量 `dword[RVA 0x5164FC]`（例如 `u32[12]=3 → 4` 张分图）：

| 配置文件（脱敏名） | 字节数 | `u32[0..21]` 全量实测数组 | `u32[12]+1` 分图数 |
|---|---:|---|---:|
| `CFG-STD-A.set` | `88 B` | `[0, 1, 1, 1, 1, 10, 4, 0, 6, 1, 1, 0, 2, 2, 2, 5, 0, 0, 1, 0, 0, 0]` | `3` |
| `CFG-STD-B.set` | `88 B` | `[0, 1, 1, 1, 1, 10, 0, 1, 6, 1, 1, 0, 2, 2, 2, 5, 0, 0, 0, 0, 0, 0]` | `3` |
| `CFG-STD-ALL.set` | `92 B` | `[0, 1, 1, 1, 1, 10, 0, 1, 6, 1, 1, 0, 3, 3, 3, 5, 0, 0, 0, 0, 0, 0]`（另含尾部第 23 个 `u32`） | `4` |
| `CFG-EXT-A.set` | `88 B` | `[0, 1, 1, 1, 1, 10, 0, 0, 8, 1, 2, 0, 3, 3, 3, 6, 1, 0, 1, 1, 0, 0]` | `4` |
| `CFG-HIRES-22.set` | `88 B` | `[0, 1, 1, 1, 1, 10, 4, 1, 6, 0, 2, 1, 9, 9, 9, 15, 1, 0, 1, 0, 1, 0]` | `10` |
| `CFG-HIRES-20.set` | `88 B` | `[0, 1, 1, 1, 0, 10, 4, 0, 6, 1, 2, 1, 9, 9, 9, 15, 1, 0, 1, 0, 1, 0]` | `10` |

> `.set` 在主程序 `.rdata` 中的精确加载函数未通过直接字符串交叉引用命中（可能来自启动命令行拼接或外部加密/配置文件名构造），除 `u32[12]` 外其余 21 槽暂标 `reserved/unknown`。

---

### 12.6 仍标记 `unknown/边界` 项
1. `.tol`、`par`、`.tol_PSR`、`.bump`、`.pos` 内全部子对象 `vtable+0x80` 逐字节与各编辑对话框控件 ID 的完整一一绑定表尚未展开（已列出全部子序列化器 RVA、调用顺序与 `VERSION CODE` 块偏移）。
2. `.opt` 偏移 `0x028/0x02C/0x034/0x03C/0x040` 由未清零栈变量写入，样本中出现随机残留值，洁净室实现应显式写 `0`。
3. `.set` 除 `u32[12]` 外其余槽位含义未从主程序反汇编中确认；`CFG-STD-ALL.set` 第 23 个 `u32` 值未在本次摘录中展开。
4. `.rcp` 与 `.img` 扩展名在目标可执行文件中无直接字符串引用，分片命名已确认使用 `%1d-%1d.jpg` / `_pad.jpg` / `_PSR.jpg` / `_Open.jpg`。

---

## 十三、核心检测管线深化（`0x0F4B10` / `0x160FA0`）、TCP/RS-232 通信与工具协议

> **文档性质**：基于已保存伪代码文件（`0x0F4B10` 5,026 行、`0x160FA0` 1,066 行）与目标主程序只读静态反汇编（`llvm-objdump`）整理。所有企业名、库名、客户名及本地路径均已脱敏。深层未展开函数一律如实标注 `未展开边界`。

---

### 13.1 核心检测主控 `RVA 0x0F4B10` 深度拆解（5,026 行，48 个唯一被调函数）

#### 13.1.1 函数签名与主控输入
`char inspect_strip_full(ctx, img_buf, arg3, arg4, f_arr, flag_use_local_strip, arg7, arg8, arg9, arg10, strip_list, arg12, arg13, flag_check_strip_box)`
- 关键全局参数对象：`g_Param = [RVA 0x516768]`（像素分辨率 `f32[+8864]`、条带平移上限 `i32[+1420]` µm、旋转上限 `i32[+1424]` 度等）、`g_Opt = [RVA 0x516770]`（`u8[+102]` 保存调试图/ROI 标志、`u8[+108]` 报错记录开关）。
- 缺陷记录器：`ctx->defect_rec = ctx[2400034]`（字节偏移 `0x124F890`）。

#### 13.1.2 执行阶段顺序、关键公式与阈值逻辑

```text
Stage 1  清空当前条带结果与计时器
  - 调用 0x0A8970(defect_rec, strip_idx, u32[ctx+4800076], 0)
  - 调用 0x0A8BE0(defect_rec, 0, 0, 0, strip_idx)

Stage 2  条带定位（Strip Position）
  - 若 u8[g_Param+1430] != 0 且 flag_check_strip_box != 0:
      调用 0x2A9350(strip_obj, ..., g_Param+1468/+1436/+1488/+1492/+1460/+1464/+1440/+1429/+1444/+1472)
      若失败且 u8[g_Opt+108] != 0:
          记录文本 "Lack of Strip position box" 并写入缺陷码 global[0x500920] (0x0024F9AD)
      汇总 4 组锚点 0x2A5540 / 0x2A55C0 / 0x2A5590 / 0x2A62C0 → 0x0A89B0(defect_rec, ...)
  - 计算平移/旋转越界保护:
      dx_um = abs(dx_px * res_um_per_px) * 0.001
      dy_um = abs(dy_px * res_um_per_px) * 0.001
      若 dx_um > i32[g_Param+1420] 或 dy_um > i32[g_Param+1420]:
          记录 "Strip translation limit error", valid = false
      sin_limit = sin(i32[g_Param+1424] * 0.0055555557f * 3.141592f)   // deg -> rad (1/180 * pi)
      若 abs(sin_theta) > sin_limit:
          记录 "Strip rotation limit error", valid = false
  - 写入阶段耗时 "StripPosition"（计时器 0x31F1B0 / 0x31F180）

Stage 3  三层嵌套 Unit 遍历 (block b, row r, col c)
  - 前置清空/预处理: 0x2B1F40(ctx[16]); 日志 "pre- VS, RejectData"
  - Unit 位置校验: 日志 "Position"；若近邻屏蔽触发，记录 "Not inspected, Option-Near unit inspection"
  - 触发栅栏掩码 (Fence mask trigger): 12 次计时段，记录 "Fence mask trigger"

Stage 4  扩展复检 ReExt1 .. ReExt12（12 轮同构流水线）
  for N in 1..12:
      if (!is_reinsp || target_layer == g_Param[base_N + 0]) && u8[g_Param[base_N + 120]] != 0:
          1. Pit 检测  -> 0x0CC240(ctx, ..., "Scr", "Pit", "ReExtN",
                                   color_code=global[0x500C34/0x500C38],
                                   abs_gv=u8[g_Param+off_absgv], ...)
          2. Dsc 变色  -> if (i32[g_Param+off_dsc] != -1)
                             0x0CCE70(ctx, ..., "Scr", "Dsc", "ReExtN",
                                      color_code=global[0x500C3C], ...)
          3. Open 开路 -> if (!is_reinsp)
                             0x2B97D0(ctx[16], strip_idx, b, r, c, 4, ..., "ReExtNOpEn",
                                      global[0x500C30], ...)
          4. 日志 "FM_ReExtN insp"

  注（原程序缺陷）：在 ReExt11 与 ReExt12 的 Pit 分支中（对应伪代码 L4517、L4722），
  传入的缺陷类别标签字符串误写为 "ReExt10"（复制粘贴错误）；Dsc 与 Open 分支仍正确传 ReExt11/ReExt12。

Stage 5  收尾
  - 若需顶面 Open 复检：记录 "Top Open Insp"
  - 分隔日志 "--------------"
  - 异常汇总："Image %d, lack of STRIP POSITION boxes" / "Image %d, lack of UNIT POSITION boxes"
```

#### 13.1.3 全局缺陷代码/颜色表常量（`0x5008B0..0x500C3C`）
从只读 `.data` 段读取的初始整型默认值（运行时可能由配置覆盖）：
- `0x5008B0` = `0x0024F370`（`LeadWidth` 标注/辅助 ID，详见 §2）
- `0x50091C` = `0x0024F920`（`Lead out(W)`）
- `0x500920` = `0x0024F9AD`（`Lack of Strip position box`）
- `0x50094C` = `0x0024FC60`（Lead 连续超限缺陷）
- `0x500950` = `0x0024FD6F`（Lead 宽度超限缺陷）
- `0x500954` = `0x004B3664`（Lead 判定辅助/默认缺陷）
- `0x500C30` = `0x004B46E8`（`ReExtN Open`）
- `0x500C34` = `0x00257AFC` / `0x500C38` = `0x00257D16`（`ReExtN Pit` 主/辅）
- `0x500C3C` = `0x004B46C8`（`ReExtN Dsc`）

#### 13.1.4 深层未展开边界（`未展开边界`）
- `RVA 0x0CC240`（`Pit` 凹坑/划伤检测核心）：参数 45 个，内部执行掩码差值、连通域滤波与面积判定。
- `RVA 0x0CCE70`（`Dsc` 变色检测核心）：参数 42 个，与 `Pit` 同构但按变色阈值判定。
- `RVA 0x2B97D0`（`Open` 开路检测核心）：参数 22 个，在非复检模式下按 `ReExtNOpen` 检测。
- `RVA 0x2A9350`（条带定位搜索算法）：内部细节尚未完整反编译展开。

---

### 13.2 引线宽度检测 `RVA 0x160FA0` 深度拆解（1,066 行，20 个唯一被调函数）

#### 13.2.1 数据布局与主循环
- `pLeadTbl = qword [ctx + 9704]`（偏移 `0x25E8`）；每条引线子项步长 **`136` 字节**（`0x88`）。
- 像素分辨率：`res = f32 [g_Param + 8864]`；基准目标宽度 `spec_w = i32 [g_Param + 1644]`（`-1` 表示跳过绝对宽判定）。
- 外层循环遍历 `0 .. 0x15BD40(ctx, ...) - 1` 组引线框，内层循环 `0 .. i32[pLeadTbl + off + 16] - 1` 条引线。

#### 13.2.2 逐引线检测伪代码
```text
for each lead_group g in 0 .. count-1:
    for each lead_item i in 0 .. g.num_leads-1:
        // 1. 计算 ROI 偏移与变换 (0x00CF00, 0x00D400, 0x27AF80)
        // 2. 尝试提取引线边缘 (0x15D790):
        if (!extract_lead_edge(...)):
            // 失败 -> 报 "Lead out(W)"，记录码 0x50091C (0x0024F920)
            record_defect(0, 0, code_50091C);
            draw_text(center_x, center_y, "Lead out(W)");
            fail_count++;
            continue;

        // 3. 方向采样与剖面提取 (0x0066C0 dir=0/1, 0x009D80 histo 0..256, 0x15CB50 宽测)
        // 4. 沿引线长度扫描像素宽度数组 w[0..N-1] (含 4 路展开循环):
        max_w_px = 0; cur_run = 0; max_run = 0;
        for k in 0 .. N-1:
            wv = scale * w[k];
            if (wv > max_w_px) max_w_px = wv;
            if (wv < min_width_factor * ref_w):
                cur_run++;
                if (cur_run > max_run) max_run = cur_run;
            else:
                cur_run = 0;

        max_w_um = max_w_px * f32[g_Param + 8864];
        // 5. 三路判定：
        bool fail_abs = (spec_w != -1 && max_w_um < spec_w);
        bool fail_run = (max_run > max_run_limit);
        bool fail_pct = ((1.0 - tol_pct * 0.01) * f32[pLeadTbl + 136*(idx+13) + off] > cur_avg_w);
        if (fail_abs || fail_run || fail_pct):
            if (fail_abs):   code = global[0x500950];   // 宽度低于 spec_w
            elif (fail_run): code = global[0x50094C];   // 连续欠宽超限
            else:            code = global[0x500954];   // 百分比欠宽
            record_defect(cx, cy, code);
            if (u8[g_Opt+105]) draw_box(x0, y0, x1, y1, color=16711680);
            draw_bbox_expanded(x0-15, y0-15, x1+15, y1+15, label);
            draw_text(cx+ox, cy+oy, "Width");
            if (u8[g_Opt+102] && fail_count < max_save):
                save_crop("B%02dR%02dC%02d-F%02dM%02dLeadWidth", b+1, r+1, c+1, grp, lead_idx);
            fail_count++;
        else:
            avg_sum += cur_avg_w; ok_count++;

// 6. 汇总输出
f32[ctx + 1640] = (mean == 0.0) ? 1.0f : (mean / f32[ctx + 1644]);   // 相对比例
f32[ctx + 9720] = (mean == 0.0) ? 0.0f : (mean - f32[ctx + 1644]);   // 绝对偏差
return (fail_count <= 0);
```

- `未展开边界`：`0x15D790`（引线边界定位）、`0x15CB50`（亚像素宽度测量）、`0x0066C0`（剖面二值采样）。

---

### 13.3 TCP 通信协议（`DLG 116` / `DLG 134` / `RVA 0x38B320` / `RVA 0x3570E0`）

#### 13.3.1 对话框配置与重连
- **`DLG 116` (`TCP connect data`)**：`Handler IP`（`1173..1175` 等）、`Handler Port`（`1001`）、`PCs for this cam` / `Cam ID` / `PC ID`、`Buddy IP` / `Buddy Port`（`1002`）、`Auto close`（`1022`）、`Use 4 cameras`（`2123`）、`Save & close`（`1`）。
- **`DLG 134` (`TCP log dialog`)**：`Enabled`（`1022`）、`Received messages`（`1035`）、`Check network`（`1042`）、`Clear`（`1036`）。
- **重连逻辑 (`RVA 0x378C10`)**：IP 为 `"0.0.0.0"` 时跳过；失败日志 `"Client socket reconnection failed."` / `"TCP reconnect"`。
- **日志落盘 (`RVA 0x0495D0`)**：按日追加写入 `"%s\\TCPHistory-%04dy%02dm%02dd.txt"`，头行 `"---- Below lines logged at %04d/%02d/%02d %02d:%02d:%02d"`，每条前缀 `"%04dy%02dm%02dd(%02dh%02dm%02d) - "`。
- **抓拍发送日志**：
  - `RVA 0x3804D0`：`"[Send] Pad Snap Image [Cmd:%d][%d][%d]"`（同函数含 Psr/Open 分支）
  - `RVA 0x386210`：`"[Send] One Snap Image(Pad|Psr|Open) [Cmd:%d][%d|2][%d]"`

#### 13.3.2 入站命令表（Handler → Vision，跳转表 `RVA 0x38B320 / 0x38C698`）

| 命令号 | 日志标识 | 说明 / 动作 |
|---:|---|---|
| `0` | `-->>START0` | 启动检测循环 |
| `1` | `-->>STOP1` | 停止检测 |
| `2..5` | 复合分支 `0x38C66C` | `unknown/边界`（未含 `-->>` 文本） |
| `6` | `-->>GRAB6` | 抓拍（含 `[Recv] CM_GRAB [Cam:%d][Psr:%d]`） |
| `7` | `-->>TOTAL IMAGE NUM7` | 设置总分图数 |
| `8` | `-->>BOAT GO8` | 送料/载具放行 |
| `12` | `-->>ENABLE VS` | 启用 VS 数据记录（`0x38BB01`） |
| `13` | `-->>DISABLE VS` | 关闭 VS |
| `14` | `-->>VALIDATE STRIP DATA` | 校验条带数据（失败报 `!! VS data overflow`） |
| `15` | `-->>SAVE VS DATA` | 保存 VS 数据（另有 `_STRING` / `by BARCODE` 扩展文本） |
| `16` | `-->>CLEAR VS DATA` | 清空 VS 缓存 |
| `17` | `-->>CREATE ALL VS DATA` | 全量创建 VS 数据 |
| `20` / `21` | `-->>STRIP LENGTH` | 设置条带长度（`20` 入口未带独立文本） |
| `34` | `-->>ZOOM TO DEFECT` | 缩放到指定缺陷 |
| `37` | `-->>SetOpenScan` | 设置 Open 扫描模式 |
| `52` | `-->>END AUTO FOCUSING` | 自动对焦完成 |
| `53` | `-->>SPACE REINSP MODE` | 空格/复检模式切换 |
| `54` | `-->>SetInspectionImage` | 设置当前检测图 |
| `55` | `-->>%d ???` | 调试/未知扩展命令 |
| `56` | `-->>START ILLUM CALIBRATION` | 开始光照校准 |
| `58` | `-->>END ILLUM CALIBRATION` | 结束光照校准 |
| `59` | `-->>VALIDATE STRDATA by StripID` | 按 StripID 校验（失配报 `No matching strip ID`） |
| `61` | `-->>ZIGID` | 设置治具 ID（失配报 `No matching strip ZIG ID`） |
| `62` | `-->>SLAVE GRAB62` | 从机协同抓拍 |
| `64` | `0x38B4E7` | `unknown/边界`（无日志标签） |
| `102` | `-->>PSR INSP FIRST` | 优先执行 PSR 检测 |
| `110` | `-->>SET CALIBRATION STAGE` | 切换校准阶段（Stage 1..5） |
| `120` | `-->>VALIDATE STRIP DATA BY PIECE` | 按单颗 Piece 校验 |
| `1000` (`0x3E8`) | `FileOpen / FileNew / Param Request` 分支 | 远程打开/新建配方与参数请求（对应应答 `501/502/504/505`） |

#### 13.3.3 出站应答表（Vision → Handler，跳转表 `RVA 0x3570E0 / 0x357734`）

| 命令号 | 日志标识 | 含义 |
|---:|---|---|
| `0` | `<<--START 0` | 已启动 |
| `1` | `<<--STOP 1` | 已停止 |
| `2` | `<<--SNAP IMAGE 2` | 请求抓拍 |
| `3` | `<<--OFFSET 3` | 回传对位偏移 |
| `4` | `<<--RESULT 4` | 回传检测结果 |
| `5` | `<<--VISION READY 5` | 视觉就绪 |
| `6` | `<<--GRAB 6` | 抓拍应答 |
| `7` | `<<--TOTAL IMAGE NUM 7` | 总分图数 |
| `8` | `<<--BOAT GO 8` | 载具放行 |
| `9` | `<<--SEND RST DONE 9` | 结果发送完成 |
| `10` | `<<--SUB STRIP INFO 10` | 子条带信息 |
| `11` | `<<--STRIP INFO 11` | 整条带信息 |
| `26` | `<<--SEND BARCODE RESULT` | 回传二维码结果 |
| `31` | `<<--1 CYCLE 31` | 单周期完成 |
| `32` | `<<--Illumination error 32` | 光照异常报警 |
| `36` | `<<--Validate strip data done 36` | 条带校验完成 |
| `50` | `<<--Start autofocus 50` | 开始自动对焦 |
| `51` | `<<--Focus Value 51` | 对焦评价值 |
| `57` | `<<--Illumination GV 57` | 回传实测平均灰度 |
| `63` | `<<--SLAVE BOAT GO 63` | 从机放行 |
| `101` | `<<--VSData overflow 101` | VS 缓存溢出 |
| `200` | `<<--GoodStripStat 200` | 良品统计 |
| `201` | `<<--STOP SAVE ERROR` | 存图失败停机 |
| `202` | `<<--SEND SORT BIN` | 回传分选 Bin |
| `1020` (`0x3FC`) / `1021` (`0x3FD`) | `<<--SET BARCODE` / `<<--???` | 二维码设置及保留分支 |

> 注：标准框架命令 `ID_TCP_RECEIVE (61446)` 未在 `.rdata` 静态消息映射数组中以 `(61446, 61446)` 对出现，实际分发通过底层 socket 回调直接进入 `RVA 0x38B320` / `0x38C790`（`unknown/边界`：未追踪最外层网络事件泵）。

---

### 13.4 其余外设协议与辅助工具

#### 13.4.1 RS-232 光源控制器（`DLG 262`, `RVA 0x242CE0` / `0x243170`）
- 持久化 4 个独立文件：
  1. `\RS232.ini`：二进制 **`4 字节 i32`**（`[this + 0x110]`），对应 `Command delay` (`edit 2172`)。
  2. `\RS232.txt`：纯文本 `Commands on startup`（`edit 1696`）。
  3. `\RS232PAD.txt`：纯文本 `Pad imaging` 抓拍光源指令（`edit 1697`）。
  4. `\RS232PSR.txt`：纯文本 `PSR imaging` 抓拍光源指令（`edit 1698`）。
- 端口参数：默认 `COM1`，异常提示 `"Cannot Write to Port"` / `"Cannot Configure Communication Port"` / `"Com Port Error"`。

#### 13.4.2 光照校准设置（`DLG 296`）
- 包含 **Pad / PSR** 两组各 **5 个阶段（Stage 1..5）** 目标值输入框（`2274..2278` 等）与 **`Bright Pxl`** 复选框（`1022..1026`, `1028..1032`）。
- 配合 TCP 入站 `56`（开始）、`110`（切换 Stage 1..5）、`58`（结束）及出站 `57`（回报平均 GV）、`32`（超限报警）形成闭环。

#### 13.4.3 检测数据转换器（`DLG 143`, `RVA 0x0C4CF0`）
- 核心按钮：`Load S image (1007)`、`Load D image (1008)`、`Convert insp data (1042)`、`Save as CAM teach image (1001)`。
- 执行链：`0x0C4CF0` 顺序调用 `0x0C33C0`（图像准备）、`0x0C2400`、`0x0C19A0`、`0x0C1C50`（日志 `"Converting inspection image"` / `"Converting inspection data"`），并关联 9 组 `TabPad` 静态预览区（`1656..1664`）。
- 腐蚀/膨胀参数钳制（`RVA 0x2E1FA0 / 0x2E21F0`）：超界弹出 `"Range Over Erosion Param %d - %d"`。

#### 13.4.4 图像预处理弹窗（`DLG 360`）
- 控件与消息处理：`edit 2823/2824`（`0x0BA500/0x0BA510` 平移量 dx/dy）、`Shift (2825)` → `0x0BADA0`、`Mirror (2826)` → `0x0BABC0`（逐行对半交换像素，`width * 0.5`）、`Flip (1002)`、`Median (1006)`、`edit 2827`（`0x0BA9A0` 旋转角）、`Rotation (1007)`。

#### 13.4.5 归档压缩、目录结构与 SPC（`RVA 0x368A90 / 0x369050 / 0x372080 / 0x35F890`）
- **外部归档工具调用**：通过 `<ARCHIVE_TOOL>.exe`（命令行参数 `A -m1 "<dst>.zip" "<src>"` 压缩、`X "<src>"` 解压；支持 `.rar / .zip / .alz / .cab`）。
- **SPC 弹窗 (`DLG 216`)**：单列表控件 `List1 (1226)`，入口 `RVA 0x35F890`（日志 `"Show SPC dialog"`）。
- **运行时标准目录布局（`RVA 0x372080`，根路径 `<APP_ROOT>\` 已脱敏）**：
  - `Data`, `Image`, `Temp`, `VSData`, `VSData1`, `Log`, `Log\StripInfo`, `History`, `AvgGV`, `SlotDam`, `Converting`, `Lock`, `BarcodeTemp`, `help`, `ParameterLog`
  - 默认日志文件：`\default.log`、`\default.log_ImageVS`；辅助键 `'LotID'`；导出 CSV 命名后缀 `_pad.csv` / `_psr.csv` / `.csv`。

---

### 13.5 仍标记 `unknown/边界` 项
1. `0x0F4B10` 内部深层算子 `0x0CC240` (`Pit`)、`0x0CCE70` (`Dsc`)、`0x2B97D0` (`Open`)、`0x2A9350`（条带定位）仅记录接口契约与缺陷码，未展开内部卷积/连通域细节。
2. `0x160FA0` 内部 `0x15D790`（引线找边）、`0x15CB50`（亚像素测量）、`0x0066C0`（剖面二值采样）未展开。
3. TCP 入站命令 `2..5`、`64` 与出站 `1021` 的业务含义无日志标签，标为 `unknown`；`ID_TCP_RECEIVE (61446)` 最外层套接字事件泵未追踪。
4. `DLG 143` 的 4 个内部转换子函数（`0x0C33C0`, `0x0C2400`, `0x0C19A0`, `0x0C1C50`）与 `DLG 360` 的 `Flip (1002)` / `Median (1006)` / `Rotation (1007)` 按钮处理函数未逐指令展开。
5. `DLG 296` 的 5 阶段校准反馈步进公式与收敛判据未反汇编展开。

---

## 附录 A：术语表

| 术语 / 缩写 | 含义 |
|---|---|
| **AOI** | 自动光学检测（Automated Optical Inspection） |
| **GV** | 灰度值（Gray Value，8 位范围 `0–255`） |
| **Pad / PSR / ReInsp** | 焊盘检测面 / 防焊层检测面 / 开路与二次复检面 |
| **TG / TP / TR** | 通道视图角标前缀：Pad (`TG-n`) / PSR (`TP-n`) / ReInsp (`TR-n`) |
| **RLE** | 游程编码（Run-Length Encoding），用于 `.avd` `CODE 0x64` 水平扫描线掩膜 |
| **SPM** | 子像素掩膜（Sub-Pixel Mask） |
| **LPR** | 低压区/特定防护掩膜（Low-Pressure / Guard Region） |
| **MMW** | 最小最大宽度检测（MinMaxWidth） |
| **DLU** | 对话框逻辑单位（Dialog Logic Unit），用于 1:1 还原经典窗体控件坐标 |
| **Pitch** | 节距，指相邻 Block 或 Unit 之间的中心距（像素） |

## 附录 B：脱敏替换映射声明

为确保零企业及敏感信息泄露，文档与原型执行以下统一替换：
- 原软件名 / 产品族名 → `AOI Inspection Studio` / `AOI-Teach v4.0`
- 原版权方与第三方视觉/芯片/加密/系统厂商名 → 移除或替换为中性技术名词（如“64 位桌面系统”“基础二维图像处理原语”“线阵采集缓冲层”“通用 2D 条码设置”“TCP 通信套接字”）
- 原根目录名、本机用户名、共享机名、客户模型料号及非英文测试名 → `<APP_ROOT>/Workspace/`、`ST01–ST20`、`MODEL-A01 / B02 / C03 / D04`
- 原构建时间戳与内部版本号 → `2.0.0-Baseline`
- 原光学硬件系列号 → `Mode-A` / `Mode-B` / `Mode-C (2μm)`
- 原底层缓冲/硬件/SIMD 类名与库名 → `RawImgBuf` / `HalBuf` / `SimdImg` / `AOIPlatform` / `AOIStudio` / `IsolatedTestDesktop`
- 原 `.rdata` 韩文字符串中的 2 处品牌/客户文本 → `관리자 비밀번호`、`제품 사양을 확인 하세요!`
- 原归档工具名 / `.set` 配置文件名 / 运行时垫片模块名 → `<ARCHIVE_TOOL>.exe`、`CFG-STD-*.set` / `CFG-EXT-*.set` / `CFG-HIRES-*.set`、`RuntimeHook` / `VirtualUiShim` / `OverlayHost` / `UIFramework`
- 原概念路径扩展名别名 → `.rcp` / `.img` 为脱敏工作区概念别名；基线可执行文件字符串表中无此二后缀，实际图像切片命名遵循 `%1d-%1d.jpg` / `_pad.jpg` / `_PSR.jpg` / `_Open.jpg`

## 附录 C：全量 159 个对话框精确索引清单（已脱敏）

| ID | 功能域 | DLU 尺寸 | 控件(总/可见) | 标题 / 语义说明 |
|---:|---|---:|---:|---|
| `100` | 系统·权限·通用窗 | `235×168` | `7/7` | System Information（已脱敏） |
| `101` | 采集·CAM·转换·辅助 | `490×336` | `7/0` | （无标题；隐藏抓图容器） |
| `103` | 采集·CAM·转换·辅助 | `88×82` | `5/5` | Select direction |
| `105` | 框架与嵌入式面板 | `326×312` | `4/3` | （主图像坐标栏 Copy/Paste 容器） |
| `106` | 系统·权限·通用窗 | `280×136` | `6/6` | Message dialog |
| `107` | 系统·权限·通用窗 | `220×284` | `3/3` | Operation history |
| `108` | 系统·权限·通用窗 | `179×50` | `5/4` | Operation tool |
| `109` | 框架与嵌入式面板 | `243×223` | `5/5` | （REJECT VIEWER 侧栏面板） |
| `111` | 示教·几何·掩膜 | `640×513` | `195/179` | Teach window |
| `113` | 参数与公差 | `187×98` | `2/2` | TOLERANCE ABSTRACT DLG |
| `114` | 参数与公差 | `350×385` | `66/63` | （Control Tab 8: Option） |
| `116` | 通信接口 | `186×199` | `31/31` | TCP connect data |
| `125` | 系统·权限·通用窗 | `348×368` | `1/1` | Report dialog |
| `131` | 框架与嵌入式面板 | `287×229` | `0/0` | （空占位模板） |
| `132` | 采集·CAM·转换·辅助 | `309×103` | `9/9` | Open CAM data |
| `134` | 通信接口 | `215×259` | `6/6` | TCP log dialog |
| `143` | 采集·CAM·转换·辅助 | `640×512` | `154/100` | Inspection data converter |
| `146` | 示教·几何·掩膜 | `178×377` | `83/83` | Strip information |
| `147` | 示教·几何·掩膜 | `429×374` | `1/1` | Unit pitch teach |
| `148` | 参数与公差 | `143×175` | `26/26` | Laser Via Hole Param |
| `150` | 采集·CAM·转换·辅助 | `137×140` | `26/26` | Vision PC Selector |
| `151` | 参数与公差 | `138×72` | `6/5` | Select Param |
| `153` | 采集·CAM·转换·辅助 | `120×98` | `13/13` | Grab position setting |
| `154` | 示教·几何·掩膜 | `429×374` | `1/1` | Strip position teach |
| `155` | 采集·CAM·转换·辅助 | `114×117` | `12/12` | Count window |
| `157` | 采集·CAM·转换·辅助 | `160×83` | `5/5` | Select direction |
| `158` | 系统·权限·通用窗 | `141×25` | `1/1` | Announce |
| `160` | 系统·权限·通用窗 | `234×236` | `8/8` | Manual window |
| `162` | 参数与公差 | `350×417` | `170/167` | （参数子页变体：Tip/SPM/Trace） |
| `163` | 参数与公差 | `350×320` | `74/74` | （参数子页变体：Hole/Ring） |
| `164` | 参数与公差 | `399×432` | `187/184` | （Control Tab 6: PSRPrm） |
| `166` | 参数与公差 | `350×286` | `42/42` | （参数子页变体：Boat/Dark GV） |
| `167` | 参数与公差 | `368×435` | `214/211` | （参数子页变体：PadTol 旧版） |
| `168` | 参数与公差 | `350×320` | `67/67` | （参数子页变体：Pattern/Pit） |
| `169` | 参数与公差 | `400×435` | `254/254` | （Control Tab 5: PSRTol） |
| `172` | 系统·权限·通用窗 | `136×104` | `12/12` | Product information |
| `173` | 采集·CAM·转换·辅助 | `230×190` | `46/46` | Defect priority window |
| `174` | 系统·权限·通用窗 | `154×53` | `3/3` | Security check |
| `175` | 示教·几何·掩膜 | `429×374` | `1/1` | Set strip origin |
| `178` | 示教·几何·掩膜 | `187×237` | `39/39` | Image guide data dialog |
| `179` | 框架与嵌入式面板 | `415×479` | `3/2` | Control window |
| `180` | 示教·几何·掩膜 | `156×173` | `24/0` | Identical point setting dialog |
| `181` | 采集·CAM·转换·辅助 | `142×300` | `2/0` | Jog dlg |
| `192` | 示教·几何·掩膜 | `122×161` | `23/23` | Select image |
| `195` | 参数与公差 | `368×367` | `105/100` | （Control Tab 9: Setting） |
| `207` | 参数与公差 | `350×320` | `75/75` | （参数子页变体：Hole/Trigger） |
| `216` | 采集·CAM·转换·辅助 | `226×243` | `2/2` | SPC dlg |
| `217` | 参数与公差 | `403×320` | `201/200` | （参数子页变体：Tab pad/DS） |
| `218` | 参数与公差 | `350×320` | `109/106` | （参数子页变体：Via hole） |
| `219` | 参数与公差 | `350×320` | `228/198` | （参数子页变体：Pattern/Ext surface） |
| `220` | 参数与公差 | `411×349` | `159/159` | （参数子页变体：Fence Trigger #） |
| `221` | 采集·CAM·转换·辅助 | `361×161` | `3/3` | Load PSR image and CAM correction data |
| `222` | 参数与公差 | `235×257` | `101/101` | （参数子页变体：Tape inner tol） |
| `223` | 参数与公差 | `235×257` | `55/55` | （参数子页变体：Tape/Dam bar prm） |
| `224` | 参数与公差 | `235×196` | `36/36` | （参数子页变体：Lead XY tol） |
| `225` | 参数与公差 | `235×233` | `44/44` | （参数子页变体：Shrinkage/Width） |
| `227` | 示教·几何·掩膜 | `187×74` | `5/5` | Select image side |
| `228` | 参数与公差 | `553×436` | `175/175` | （Control Tab 1: Pos） |
| `230` | 系统·权限·通用窗 | `187×98` | `0/0` | Zoom dlg |
| `231` | 参数与公差 | `350×320` | `56/56` | （参数子页变体：Shrinkage/Space） |
| `232` | 参数与公差 | `350×367` | `150/147` | （Control Tab 4: Pad II / SPM II） |
| `233` | 参数与公差 | `350×320` | `39/39` | （参数子页变体：Lead XY/SPM） |
| `234` | 参数与公差 | `225×432` | `220/220` | （参数子页变体：Ground/OL 窄版） |
| `235` | 示教·几何·掩膜 | `122×174` | `28/28` | Copy image dialog |
| `236` | 框架与嵌入式面板 | `243×322` | `34/31` | （HISTOGRAM 侧栏面板） |
| `237` | 参数与公差 | `350×320` | `64/64` | （参数子页变体：Pattern search） |
| `238` | 参数与公差 | `350×320` | `146/146` | （参数子页变体：Ground/OL 宽版） |
| `239` | 参数与公差 | `350×320` | `127/127` | （参数子页变体：PI hole tol） |
| `240` | 参数与公差 | `350×320` | `64/64` | （参数子页变体：PI hole/SR/Blank prm） |
| `242` | 参数与公差 | `140×108` | `18/18` | Tab and pad relation dlg |
| `243` | 采集·CAM·转换·辅助 | `219×76` | `5/5` | Parameter sync. window |
| `244` | 参数与公差 | `150×147` | `31/31` | Pattern tolerance |
| `245` | 参数与公差 | `145×346` | `81/59` | PSR Alignment prm |
| `248` | 参数与公差 | `685×316` | `400/400` | Pad extra tol dlg |
| `251` | 参数与公差 | `491×155` | `63/63` | Pad extra param dlg |
| `252` | 参数与公差 | `689×388` | `478/478` | PSR extra tol dlg |
| `253` | 参数与公差 | `513×158` | `75/75` | PSR ext prm dlg |
| `254` | 采集·CAM·转换·辅助 | `165×174` | `19/19` | Dialog （在线手动抓拍/检测/分选调试） |
| `255` | 系统·权限·通用窗 | `224×343` | `2/2` | System infomation window |
| `256` | 框架与嵌入式面板 | `54×39` | `1/1` | （Control Tab 0: Cover Page） |
| `262` | 通信接口 | `243×322` | `15/15` | RS-232 Comm window |
| `267` | 参数与公差 | `149×374` | `58/58` | SR alignment parameter |
| `270` | 示教·几何·掩膜 | `369×304` | `71/69` | Teach table |
| `272` | 示教·几何·掩膜 | `184×298` | `53/53` | Teach status |
| `275` | 框架与嵌入式面板 | `360×362` | `4/3` | Inspection area viewer |
| `278` | 采集·CAM·转换·辅助 | `174×49` | `14/14` | Temporary setting window |
| `279` | 示教·几何·掩膜 | `122×147` | `19/19` | Select image |
| `280` | 参数与公差 | `211×209` | `50/50` | PSR Alignment tol |
| `282` | 参数与公差 | `101×129` | `16/16` | Alignment |
| `283` | 参数与公差 | `100×120` | `21/21` | Via hole |
| `284` | 参数与公差 | `111×101` | `20/20` | Via Hole Tol |
| `285` | 示教·几何·掩膜 | `142×56` | `5/5` | Teach assist |
| `286` | 参数与公差 | `395×435` | `294/276` | （Control Tab 2: PadTol） |
| `287` | 参数与公差 | `568×433` | `181/178` | （Control Tab 3: PadPrm） |
| `288` | 示教·几何·掩膜 | `180×432` | `77/77` | Connect Trigger Traget |
| `290` | 示教·几何·掩膜 | `176×423` | `67/67` | Connect Trigger Target (PSR) |
| `292` | 采集·CAM·转换·辅助 | `128×321` | `63/63` | Thread setting window |
| `293` | 采集·CAM·转换·辅助 | `237×250` | `13/13` | Dialog （Real/CAM 焊盘修正） |
| `294` | 参数与公差 | `356×286` | `98/95` | Dialog （Morpholog 公差） |
| `295` | 系统·权限·通用窗 | `154×53` | `3/3` | Security check |
| `296` | 采集·CAM·转换·辅助 | `390×453` | `39/39` | Illumination Calibration Setting |
| `298` | 参数与公差 | `192×98` | `16/16` | Dialog （TipII Cutting 参数） |
| `299` | 参数与公差 | `187×92` | `18/18` | Ext PM Tol |
| `300` | 参数与公差 | `187×82` | `12/12` | Ext PM Prm |
| `301` | 参数锁(Lock) | `184×464` | `140/140` | Lock Pad Tol |
| `302` | 参数锁(Lock) | `267×392` | `177/177` | Lock Pad Tol |
| `303` | 参数锁(Lock) | `473×304` | `283/283` | Lock Pad Ext |
| `304` | 参数锁(Lock) | `158×99` | `22/22` | Lock VIAHOLE |
| `305` | 参数锁(Lock) | `231×190` | `76/76` | Lock PSR Alignment Tol |
| `306` | 参数锁(Lock) | `142×133` | `23/23` | Lock Alignment |
| `307` | 参数锁(Lock) | `147×115` | `23/23` | Lock Ext PM |
| `308` | 参数锁(Lock) | `234×418` | `125/121` | Lock Top Pad Param |
| `309` | 参数与公差 | `230×451` | `142/142` | Dialog （Shrinkage 扩展公差） |
| `310` | 参数锁(Lock) | `225×102` | `22/22` | Lock Tip Cutting Ext |
| `311` | 参数与公差 | `183×84` | `13/13` | Dialog （PSR mask PM1/PM2 触发） |
| `312` | 参数锁(Lock) | `183×282` | `66/66` | Lock PSR Alignment Prm |
| `313` | 参数锁(Lock) | `180×134` | `36/36` | Lock Laser Viahole Prm |
| `314` | 参数锁(Lock) | `585×123` | `73/73` | Lock Ext Pad Prm |
| `315` | 参数锁(Lock) | `149×123` | `32/32` | Lock VAIHOLE |
| `316` | 参数锁(Lock) | `457×208` | `101/101` | Lock PadII Ext |
| `317` | 参数锁(Lock) | `454×344` | `207/203` | Lock SPM II |
| `318` | 参数锁(Lock) | `280×389` | `220/220` | Lock CSP PSR |
| `319` | 参数与公差 | `268×383` | `164/164` | Dialog （Min thickness/Via hole/Gold tab） |
| `320` | 参数锁(Lock) | `371×356` | `348/348` | Lock PSR Ext Tol |
| `321` | 参数与公差 | `225×87` | `41/41` | PSR Pattern Tor |
| `322` | 参数锁(Lock) | `663×415` | `256/252` | Lock PSR Prm |
| `323` | 参数与公差 | `552×131` | `73/73` | Ext Surface Prm |
| `324` | 参数与公差 | `197×372` | `113/113` | Bot Pad Tol （Bot Pad 公差页） |
| `325` | 参数锁(Lock) | `273×401` | `156/156` | Lock Bot Pad Tol1 |
| `326` | 参数锁(Lock) | `463×420` | `239/239` | Lock Bot Pad |
| `327` | 系统·权限·通用窗 | `128×45` | `2/2` | LOGIN |
| `328` | 示教·几何·掩膜 | `568×488` | `36/36` | Surface auto selector |
| `329` | 示教·几何·掩膜 | `151×145` | `17/17` | Select Mask |
| `331` | 示教·几何·掩膜 | `78×141` | `8/8` | Tip Cutting Grouping |
| `334` | 示教·几何·掩膜 | `166×75` | `11/11` | Mask Modifier |
| `338` | 示教·几何·掩膜 | `187×162` | `4/4` | Simple Mask Editor |
| `340` | 示教·几何·掩膜 | `500×282` | `4/4` | Mask Eraser |
| `360` | 采集·CAM·转换·辅助 | `128×152` | `10/10` | Image Processing Dlg |
| `361` | 系统·权限·通用窗 | `122×66` | `2/2` | Warning Dialog |
| `364` | 参数与公差 | `355×167` | `49/49` | Dialog （Bump SPM 公差） |
| `365` | 参数与公差 | `365×270` | `69/66` | Dialog （Bump SPM 参数） |
| `368` | 参数与公差 | `184×345` | `76/76` | PSR SPM Tol |
| `369` | 参数与公差 | `188×297` | `51/48` | PSR SPM Param |
| `370` | 参数与公差 | `183×175` | `29/29` | Ext Pattern Tol |
| `371` | 参数与公差 | `164×126` | `20/20` | Ext Pattern Tol |
| `372` | 示教·几何·掩膜 | `429×374` | `1/1` | Unit Origin teach |
| `373` | 参数与公差 | `187×89` | `12/12` | Ext PSR PM Prm |
| `374` | 参数与公差 | `188×132` | `22/22` | Ext PSR PM Tol |
| `375` | 参数锁(Lock) | `473×325` | `283/283` | Lock Pad Ext1 |
| `376` | 参数锁(Lock) | `367×345` | `343/343` | Lock PSR Ext Tol1 |
| `377` | 参数与公差 | `363×466` | `316/316` | （Control Tab 7: ReInspExt） |
| `378` | 参数锁(Lock) | `469×239` | `217/217` | Lock ReInsp Ext Tol |
| `379` | 参数锁(Lock) | `458×240` | `217/217` | Lock ReInsp Ext Tol1 |
| `380` | 参数与公差 | `531×168` | `62/62` | ReInsp extra param dlg |
| `381` | 参数锁(Lock) | `572×135` | `73/73` | Lock Ext ReInsp Prm |
| `382` | 参数与公差 | `171×262` | `43/43` | Dialog （Trigger dist/Stretching 编辑） |
| `384` | 示教·几何·掩膜 | `326×334` | `66/62` | All Mask |
| `385` | 系统·权限·通用窗 | `140×57` | `5/5` | TeachForm Lock |
| `386` | 示教·几何·掩膜 | `97×136` | `6/6` | ID Rail Teach |

## 附录 D：原生韩文（`ko-KR`）界面与运行时字符串对照表（已脱敏）

> **数据来源与诚实声明**：本附录全部韩文条目直接提取自基线二进制 `.rdata` 运行时表（共 **`419`** 条净条目；原始 `421` 条，剔除 2 条路径/噪声，脱敏替换 2 条品牌/客户文本）。基线全部 `.rc` 菜单、工具栏、字符串表、`DLGINIT` 与 `159` 个对话框模板原生均为英文 ASCII，因此本附录**未对英文 `.rc` 控件编造任何人工韩文翻译**。

### D.1 核心中英韩对照词汇表（35 组）

| 原生韩文（`ko-KR`） | 英文参考含义 | 来源 |
|---|---|---|
| `새로만들기(&N)` | New | `native_cp949_rdata` |
| `열기(&O)` | Open | `native_cp949_rdata` |
| `저장하기(&S)` | Save | `native_cp949_rdata` |
| `다른이름으로 저장하기(&A)` | Save as | `native_cp949_rdata` |
| `윈도우위치 저장` | Set window positions | `native_cp949_rdata` |
| `TCP 통신 다시 연결` | TCP Reconnect | `native_cp949_rdata` |
| `VS 기준 설정` | VS Origin / Reference Setup | `native_cp949_rdata` |
| `동일점(IP) 설정` | Identical Point (IP) Setting | `native_cp949_rdata` |
| `검색거리` | Search Distance | `native_cp949_rdata` |
| `후퇴거리` | Retreat Distance | `native_cp949_rdata` |
| `경계밝기` | Boundary GV | `native_cp949_rdata` |
| `완충거리` | Buffer Distance | `native_cp949_rdata` |
| `쇼트밝기` | Short GV | `native_cp949_rdata` |
| `결손길이` | Open / Missing Length | `native_cp949_rdata` |
| `공간측정밝기` | Space Measure GV | `native_cp949_rdata` |
| `폭측정밝기` | Width Measure GV | `native_cp949_rdata` |
| `유효영역` | Valid Area | `native_cp949_rdata` |
| `패드축소율` | Pad Shrink % | `native_cp949_rdata` |
| `보정거리` | Correction Distance | `native_cp949_rdata` |
| `팁커팅기능` | Tip Cutting Function | `native_cp949_rdata` |
| `유효두께` | Valid Thickness | `native_cp949_rdata` |
| `측정거리` | Measure Distance | `native_cp949_rdata` |
| `측정밝기` | Measure GV | `native_cp949_rdata` |
| `에칭팩터 허용치` | Etching Factor Tolerance | `native_cp949_rdata` |
| `노이즈레벨` | Noise Level | `native_cp949_rdata` |
| `내부확장거리` | Inner Extension Distance | `native_cp949_rdata` |
| `외부확장거리` | Outer Extension Distance | `native_cp949_rdata` |
| `변색` | Discolor | `native_cp949_rdata` |
| `흑점` | Pit / Black Spot | `native_cp949_rdata` |
| `상처` | Scratch | `native_cp949_rdata` |
| `미도금` | No Plating | `native_cp949_rdata` |
| `패드미도금` | Pad No Plating | `native_cp949_rdata` |
| `좌/우 버튼 : 그리기` | Left/Right Click: Draw | `native_cp949_rdata` |
| `마우스 휠 클릭 : 그리기 모양` | Wheel Click: Draw Shape | `native_cp949_rdata` |
| `마우스 휠 이동 : 크기 (%d)` | Wheel Scroll: Size (%d) | `native_cp949_rdata` |

### D.2 菜单与上下文动词（8 条）

| 序号 | 原生韩文（`ko-KR`） | VA 偏移 | 脱敏标记 |
|---:|---|---|---|
| 1 | `TCP 통신 다시 연결` | `0x45db48` | 否 |
| 2 | `VS 기준 설정` | `0x45dbb8` | 否 |
| 3 | `동일점(IP) 설정` | `0x45dbc8` | 否 |
| 4 | `새로만들기(&N)` | `0x45dc58` | 否 |
| 5 | `열기(&O)` | `0x45dc68` | 否 |
| 6 | `저장하기(&S)` | `0x45dc78` | 否 |
| 7 | `다른이름으로 저장하기(&A)` | `0x45dc88` | 否 |
| 8 | `윈도우위치 저장` | `0x45dca8` | 否 |

### D.3 交互画布操作提示（3 条）

| 序号 | 原生韩文（`ko-KR`） | VA 偏移 | 脱敏标记 |
|---:|---|---|---|
| 1 | `좌/우 버튼 : 그리기` | `0x4342b0` | 否 |
| 2 | `마우스 휠 클릭 : 그리기 모양` | `0x4342c8` | 否 |
| 3 | `마우스 휠 이동 : 크기 (%d)` | `0x4342e8` | 否 |

### D.4 状态与告警提示（16 条）

| 序号 | 原生韩文（`ko-KR`） | VA 偏移 | 脱敏标记 |
|---:|---|---|---|
| 1 | `ROI가 올바르지 않습니다.` | `0x425c48` | 否 |
| 2 | `Cam Image 생성 완료!` | `0x425c68` | 否 |
| 3 | `컨버팅된 Cam Image를 찾을 수 없습니다.` | `0x425d48` | 否 |
| 4 | `홀 데이터가 없습니다.` | `0x425dc8` | 否 |
| 5 | `제품 사양을 확인 하세요!` | `0x4536d0` | 是 |
| 6 | `PAD VS 설정이 맞지 않습니다.` | `0x45f9a0` | 否 |
| 7 | `PSR VS 설정이 맞지 않습니다.` | `0x45f9c0` | 否 |
| 8 | `압축파일이 아닙니다.` | `0x45fbe0` | 否 |
| 9 | `파일이 존재 합니다. 계속 하시겠습니까?` | `0x45ffa0` | 否 |
| 10 | `'_' 문자를 포함할 수 없습니다!` | `0x460410` | 否 |
| 11 | `Pad VS기준점이상!!` | `0x460590` | 否 |
| 12 | `PSR VS기준점이상!!` | `0x4605c8` | 否 |
| 13 | `Psr VS기준점이상!!` | `0x460600` | 否 |
| 14 | `이상` | `0x460694` | 否 |
| 15 | `Teach Image가 존재합니다.  ↵ 기존 이미지가 삭제 됩니다. ↵ 동의 하십니까?` | `0x4611a4` | 否 |
| 16 | `소터 넘버가 초과되어 VS 이미지를 생성할수 없습니다.! (Sort : %d, Buffer : %d)` | `0x464360` | 否 |

### D.5 缺陷类别短标签（9 条）

| 序号 | 原生韩文（`ko-KR`） | VA 偏移 | 脱敏标记 |
|---:|---|---|---|
| 1 | `사용` | `0x442b60` | 否 |
| 2 | `변색` | `0x442b68` | 否 |
| 3 | `흑점` | `0x442b70` | 否 |
| 4 | `상처` | `0x442b78` | 否 |
| 5 | `Critical 변색` | `0x442b80` | 否 |
| 6 | `Critical 흑점` | `0x442b90` | 否 |
| 7 | `Critical 상처` | `0x442ba0` | 否 |
| 8 | `형상II` | `0x442bb0` | 否 |
| 9 | `에칭펙터` | `0x442bb8` | 否 |

### D.6 杂项界面标签（2 条）

| 序号 | 原生韩文（`ko-KR`） | VA 偏移 | 脱敏标记 |
|---:|---|---|---|
| 1 | `바탕글` | `0x4488ec` | 否 |
| 2 | `관리자 비밀번호` | `0x449b90` | 是 |

### D.7 检测参数标签全集（共 `146` 条）

| 序号 | 原生韩文（`ko-KR`） | VA 偏移 |
|---:|---|---|
| 1 | `쇼트밝기` | `0x4059d8` |
| 2 | `결손길이` | `0x4059e8` |
| 3 | `공간측정밝기` | `0x4059f8` |
| 4 | `폭측정밝기` | `0x405a08` |
| 5 | `유효영역` | `0x405a18` |
| 6 | `패드축소율` | `0x405a28` |
| 7 | `검색거리` | `0x405a38` |
| 8 | `경계밝기` | `0x405a48` |
| 9 | `완충거리` | `0x405a58` |
| 10 | `팁커팅기능` | `0x405a68` |
| 11 | `유효두께` | `0x405a78` |
| 12 | `보정거리` | `0x405a88` |
| 13 | `티치시측정거리` | `0x405a98` |
| 14 | `후퇴거리` | `0x405aa8` |
| 15 | `측정거리` | `0x405ab8` |
| 16 | `측정밝기` | `0x405ac8` |
| 17 | `에칭팩터 허용치` | `0x405ad8` |
| 18 | `형상검사확장거리 II` | `0x405ae8` |
| 19 | `형상검사확장거리 I` | `0x405b00` |
| 20 | `형상검사밝기` | `0x405b18` |
| 21 | `검사확장거리` | `0x405b28` |
| 22 | `외부확장거리` | `0x405b38` |
| 23 | `내부확장거리` | `0x405b48` |
| 24 | `위치보정거리` | `0x405b58` |
| 25 | `노이즈레벨` | `0x405b68` |
| 26 | `수평평균` | `0x4079e0` |
| 27 | `수직평균` | `0x4079f0` |
| 28 | `SPM 수평 평균` | `0x407a00` |
| 29 | `SPM 수직 평균` | `0x407a10` |
| 30 | `스크래치마크 크기` | `0x407a20` |
| 31 | `폭비` | `0x407a38` |
| 32 | `간격` | `0x407a40` |
| 33 | `간격비` | `0x407a48` |
| 34 | `평균비` | `0x407a50` |
| 35 | `길이2` | `0x407a58` |
| 36 | `정도2` | `0x407a60` |
| 37 | `길이1` | `0x407a68` |
| 38 | `정도1` | `0x407a70` |
| 39 | `형상 II` | `0x407a78` |
| 40 | `형상 I` | `0x407a80` |
| 41 | `볼크기` | `0x407a88` |
| 42 | `오염` | `0x407a90` |
| 43 | `상처크기` | `0x407a98` |
| 44 | `상처밝기` | `0x407aa8` |
| 45 | `볼편심` | `0x407ab4` |
| 46 | `변색크기` | `0x407ac0` |
| 47 | `변색밝기` | `0x407ad0` |
| 48 | `흑점크기` | `0x407ae0` |
| 49 | `흑점밝기` | `0x407af0` |
| 50 | `미도금` | `0x407afc` |
| 51 | `검사각 빈도` | `0x411920` |
| 52 | `스케일링` | `0x411930` |
| 53 | `지름 오프셋` | `0x411940` |
| 54 | `범프 최대 GV` | `0x411950` |
| 55 | `SR 최대 GV` | `0x411960` |
| 56 | `모폴로지 Tipcutting 적용` | `0x411970` |
| 57 | `지름 측정` | `0x411990` |
| 58 | `축소` | `0x41199c` |
| 59 | `확장` | `0x4119a4` |
| 60 | `모폴로지 Seed 탐색거리` | `0x4119b0` |
| 61 | `모폴로지 Major Seed 레벨` | `0x4119c8` |
| 62 | `모폴로지 Seed 레벨` | `0x4119e8` |
| 63 | `형상검사거리` | `0x411a00` |
| 64 | `위치보정` | `0x411a10` |
| 65 | `노이즈제거` | `0x411a38` |
| 66 | `모폴로지 Minor Seed 레벨` | `0x411a48` |
| 67 | `검사` | `0x412410` |
| 68 | `유닛편심` | `0x412418` |
| 69 | `범프편심` | `0x412428` |
| 70 | `최대지름` | `0x412438` |
| 71 | `최소지름` | `0x412448` |
| 72 | `형상` | `0x412454` |
| 73 | `펜스마스크 이용` | `0x412800` |
| 74 | `에칭공차` | `0x412810` |
| 75 | `외곽제거` | `0x412820` |
| 76 | `외곽옵셋` | `0x412830` |
| 77 | `밝기옵셋` | `0x412840` |
| 78 | `거리보정크기옵셋` | `0x412850` |
| 79 | `홀크기비율` | `0x412868` |
| 80 | `마스킹옵셋` | `0x412878` |
| 81 | `작은 영역 제거` | `0x413370` |
| 82 | `모폴로지 Seed GV` | `0x413380` |
| 83 | `평균Space범위` | `0x414070` |
| 84 | `평균Space사용` | `0x414080` |
| 85 | `형상검사거리 II` | `0x414090` |
| 86 | `형상검사거리 I` | `0x4140a0` |
| 87 | `최소접근거리` | `0x416180` |
| 88 | `먼지밝기` | `0x416190` |
| 89 | `배경밝기측정크기` | `0x4161a0` |
| 90 | `측정후퇴거리` | `0x4161b8` |
| 91 | `어둔패턴 측정밝기` | `0x4161c8` |
| 92 | `밝은패턴 측정밝기` | `0x4161e0` |
| 93 | `내부박스크기` | `0x4161f8` |
| 94 | `랜드두께` | `0x416208` |
| 95 | `홀반지름` | `0x416218` |
| 96 | `패드경계밝기` | `0x416228` |
| 97 | `검사영역 옵셋` | `0x416238` |
| 98 | `밝은홀` | `0x417ab4` |
| 99 | `검은홀` | `0x417abc` |
| 100 | `최소반경` | `0x417ac8` |
| 101 | `내외밝기비` | `0x417ad8` |
| 102 | `흑점개수` | `0x417ae8` |
| 103 | `밝기차이` | `0x417af8` |
| 104 | `얼룩비율` | `0x417b08` |
| 105 | `얼룩정도` | `0x417b18` |
| 106 | `큰상처크기` | `0x417b28` |
| 107 | `큰상처밝기` | `0x417b38` |
| 108 | `흑점거리` | `0x417b48` |
| 109 | `홀크기` | `0x41c300` |
| 110 | `어두운홀` | `0x41ca70` |
| 111 | `패드미도금` | `0x42b5b0` |
| 112 | `먼지 밝기` | `0x42bd40` |
| 113 | `간격길이2` | `0x432020` |
| 114 | `간격비2` | `0x432030` |
| 115 | `폭길이2` | `0x432038` |
| 116 | `폭비2` | `0x432040` |
| 117 | `간격길이1` | `0x432048` |
| 118 | `간격비1` | `0x432058` |
| 119 | `폭길이1` | `0x432060` |
| 120 | `폭비1` | `0x432068` |
| 121 | `연결밝기` | `0x439d98` |
| 122 | `간격측정밝기` | `0x439da8` |
| 123 | `측정옵셋` | `0x439db8` |
| 124 | `검사영역크기` | `0x439dc8` |
| 125 | `패드축소` | `0x439dd8` |
| 126 | `절대값검사` | `0x439de8` |
| 127 | `방향제한` | `0x439df8` |
| 128 | `손상도` | `0x43aa00` |
| 129 | `결손비` | `0x43aa08` |
| 130 | `상대쇼트비` | `0x43aa10` |
| 131 | `쇼트비` | `0x43aa1c` |
| 132 | `작은상처거리` | `0x43aa28` |
| 133 | `작은상처크기` | `0x43aa38` |
| 134 | `최대제한밝기` | `0x43b298` |
| 135 | `포지션 스케일사용` | `0x43b2a8` |
| 136 | `어두운 노이즈밝기` | `0x43b2c0` |
| 137 | `유닛밝기` | `0x43b2d8` |
| 138 | `형상보정거리` | `0x43b2e8` |
| 139 | `스트립밝기` | `0x43b2f8` |
| 140 | `최소제한밝기` | `0x43b308` |
| 141 | `보트수직위치편차` | `0x43b318` |
| 142 | `형상얼라인` | `0x43b330` |
| 143 | `밝은 노이즈밝기` | `0x43b340` |
| 144 | `보트수평위치편차` | `0x43b350` |
| 145 | `보트밝기` | `0x43b368` |
| 146 | `팁커팅II 기능` | `0x457a90` |

### D.8 系统选项标签全集（共 `62` 条）

| 序号 | 原生韩文（`ko-KR`） | VA 偏移 |
|---:|---|---|
| 1 | `검사항목체크(LEAD&&LPR)` | `0x441318` |
| 2 | `Lot 혼입 검사` | `0x441330` |
| 3 | `매트릭스 타입 변환` | `0x441340` |
| 4 | `2D 바코드 탐색밝기` | `0x441358` |
| 5 | `2D 바코드 보정거리` | `0x441370` |
| 6 | `불량이미지 메모리저장` | `0x441388` |
| 7 | `2D Matrix BarCode 사용` | `0x4413a0` |
| 8 | `이미지창의 불량표시 배율` | `0x4413b8` |
| 9 | `가로세로 비` | `0x4413d8` |
| 10 | `이미지창에 불량항목 표시` | `0x4413e8` |
| 11 | `이미지 프래임 개수` | `0x441408` |
| 12 | `최대불량개수` | `0x441420` |
| 13 | `최대불량유닛개수` | `0x441430` |
| 14 | `포지션에러 알림(거리)` | `0x441448` |
| 15 | `알림윈도우 표시` | `0x441460` |
| 16 | `불량위치의 이미지 저장` | `0x441470` |
| 17 | `모든검사영역 표시` | `0x441488` |
| 18 | `이미지 갱신` | `0x4414a0` |
| 19 | `불량마스크 그리기` | `0x4414b0` |
| 20 | `불량표시` | `0x4414c8` |
| 21 | `불량내역 저장` | `0x4414d8` |
| 22 | `마스크 위치보정시 먼지 무시` | `0x4414e8` |
| 23 | `검사시간 표시` | `0x441508` |
| 24 | `매트릭스 타입 아님` | `0x441518` |
| 25 | `주변유닛만 검사` | `0x441530` |
| 26 | `불량명표시` | `0x441540` |
| 27 | `불량내역표시` | `0x441550` |
| 28 | `스트립 이동제한거리` | `0x44cc38` |
| 29 | `스트립 회전제한각도` | `0x44cc50` |
| 30 | `영역내 대표불량만 표시` | `0x44cc68` |
| 31 | `자동 TCP연결` | `0x44cc80` |
| 32 | `이미지 스캔 반대로 하기` | `0x44cc90` |
| 33 | `티치시 이미지버퍼 재사용` | `0x44cca8` |
| 34 | `조그윈도우 폭` | `0x44ccc8` |
| 35 | `PSR도 검사하기` | `0x44ccd8` |
| 36 | `PSR 검사전용` | `0x44cce8` |
| 37 | `Bot도 검사하기` | `0x44ccf8` |
| 38 | `Bot 검사전용` | `0x44cd08` |
| 39 | `Pad 검사시 오픈재검` | `0x44cd18` |
| 40 | `PSR이미지 먼저 검사` | `0x44cd30` |
| 41 | `조명상태 체크` | `0x44cd48` |
| 42 | `불량위치 핸들러로 전송` | `0x44cd58` |
| 43 | `VRS용 이미지 크기` | `0x44cd70` |
| 44 | `영역폭` | `0x44cd84` |
| 45 | `영역높이` | `0x44cd90` |
| 46 | `영역코드로 위치표시` | `0x44cda0` |
| 47 | `자동형 VRS모드` | `0x44cdb8` |
| 48 | `VS기능` | `0x44cdc8` |
| 49 | `유닛내 최대불량개수` | `0x44cdd0` |
| 50 | `영역의 높이` | `0x44cde8` |
| 51 | `영역의 폭` | `0x44cdf8` |
| 52 | `합치기` | `0x44ce04` |
| 53 | `영역내불량 합쳐서 보여주기` | `0x44ce10` |
| 54 | `마스크 내 불량크기 합침기능` | `0x44ce30` |
| 55 | `하위 티치이미지 폴더 사용` | `0x44ce70` |
| 56 | `품질` | `0x44ce8c` |
| 57 | `압축이미지 사용` | `0x44ce98` |
| 58 | `TCP 지연` | `0x44cea8` |
| 59 | `해상도` | `0x44ceb4` |
| 60 | `무효프래임 개수` | `0x44cec0` |
| 61 | `스냅이미지 프래임 개수` | `0x44ced0` |
| 62 | `폴더를 선택하세요` | `0x44cf18` |

### D.9 检测日志与报表格式全集（共 `173` 条）

| 序号 | 原生韩文（`ko-KR`） | VA 偏移 |
|---:|---|---|
| 1 | `검색거리:N:%d` | `0x405190` |
| 2 | `후퇴거리:N:%d` | `0x4051a8` |
| 3 | `경계밝기:N:%d` | `0x4051b8` |
| 4 | `완충거리:N:%d` | `0x4051c8` |
| 5 | `검색거리:Y:%d` | `0x4051d8` |
| 6 | `후퇴거리:Y:%d` | `0x4051f0` |
| 7 | `경계밝기:Y:%d` | `0x405200` |
| 8 | `완충거리:Y:%d` | `0x405210` |
| 9 | `유효두께:%d` | `0x405230` |
| 10 | `측정거리:%d` | `0x405240` |
| 11 | `측정밝기:%d` | `0x405250` |
| 12 | `쇼트밝기:%d` | `0x405328` |
| 13 | `측정거리:%d` | `0x405338` |
| 14 | `결손길이:%d` | `0x405348` |
| 15 | `공간측정밝기:%d` | `0x405358` |
| 16 | `폭측정밝기:%d` | `0x405370` |
| 17 | `유효영역:%d` | `0x405380` |
| 18 | `패드축소율:%d` | `0x405390` |
| 19 | `보정거리: %d` | `0x4053b0` |
| 20 | `티치시측정거리: %d` | `0x4053c0` |
| 21 | `후퇴거리: %d` | `0x4053d8` |
| 22 | `측정거리: %d` | `0x4053e8` |
| 23 | `측정밝기: %d` | `0x4053f8` |
| 24 | `검사확장거리:%d` | `0x405418` |
| 25 | `에칭팩터 허용치 by Fence:%d` | `0x405448` |
| 26 | `에칭팩터 허용치:%d` | `0x405468` |
| 27 | `형상검사확장거리II:%d` | `0x405480` |
| 28 | `형상검사확장거리I:%d` | `0x405498` |
| 29 | `형상검사밝기:%d` | `0x4054b0` |
| 30 | `검사확장거리:%.1f` | `0x4054c8` |
| 31 | `외부확장거리:%.1f` | `0x4054e0` |
| 32 | `내부확장거리:%.1f` | `0x4054f8` |
| 33 | `노이즈레벨:%d` | `0x405510` |
| 34 | `외부확장거리:%d` | `0x405528` |
| 35 | `내부확장거리:%d` | `0x405540` |
| 36 | `보정거리:%d` | `0x405578` |
| 37 | `폭:N:%d` | `0x407050` |
| 38 | `폭비:N:%d` | `0x407060` |
| 39 | `간격:N:%d` | `0x407070` |
| 40 | `간격비:N:%d` | `0x407080` |
| 41 | `폭:Y:%d` | `0x407090` |
| 42 | `폭비:Y:%d` | `0x4070a0` |
| 43 | `간격:Y:%d` | `0x4070b0` |
| 44 | `간격비:Y:%d` | `0x4070c0` |
| 45 | `수평평균:N:%d` | `0x4070f0` |
| 46 | `수직평균:N:%d` | `0x407100` |
| 47 | `평균비:N:%d` | `0x407120` |
| 48 | `수평평균:Y:%d` | `0x407140` |
| 49 | `수직평균:Y:%d` | `0x407150` |
| 50 | `평균비:Y:%d` | `0x407170` |
| 51 | `스크래치마크 크기:N:%d` | `0x407230` |
| 52 | `스크래치마크 크기:Y:%d` | `0x407250` |
| 53 | `상처크기:N:%d` | `0x407288` |
| 54 | `상처크기:Y:%d` | `0x4072a0` |
| 55 | `형상2:N:%d` | `0x407330` |
| 56 | `형상2:Y:%d` | `0x407340` |
| 57 | `형상1:N:%d` | `0x407350` |
| 58 | `형상1:Y:%d` | `0x407360` |
| 59 | `오염:N:%d` | `0x407370` |
| 60 | `오염:Y:%d` | `0x407380` |
| 61 | `상처크기:N:%d` | `0x407390` |
| 62 | `상처밝기:N:%d` | `0x4073a0` |
| 63 | `상처크기:Y:%d` | `0x4073b0` |
| 64 | `상처밝기:Y:%d` | `0x4073c0` |
| 65 | `변색크기:N:%d` | `0x4073d0` |
| 66 | `변색밝기:N:%d` | `0x4073e0` |
| 67 | `변색크기:Y:%d` | `0x4073f0` |
| 68 | `변색밝기:Y:%d` | `0x407400` |
| 69 | `흑점크기:N:%d` | `0x407410` |
| 70 | `흑점밝기:N:%d` | `0x407420` |
| 71 | `흑점크기:Y:%d` | `0x407430` |
| 72 | `흑점밝기:Y:%d` | `0x407440` |
| 73 | `미도금:N:%d` | `0x407450` |
| 74 | `미도금:Y:%d` | `0x407460` |
| 75 | `모폴로지 Tipcutting적용:%d` | `0x411e28` |
| 76 | `검사각빈도:%d` | `0x411e80` |
| 77 | `지름측정:%d` | `0x411e90` |
| 78 | `스케일링:%d` | `0x411eb8` |
| 79 | `지름 오프셋:%d` | `0x411ec8` |
| 80 | `범프최대GV:%d` | `0x411ee0` |
| 81 | `SR최대GV:%d` | `0x411ef0` |
| 82 | `축소:%d` | `0x411f00` |
| 83 | `확장:%d` | `0x411f10` |
| 84 | `모폴로지 Seed탐색거리:%d` | `0x411f20` |
| 85 | `모폴로지 Seed레벨:%d` | `0x411f40` |
| 86 | `형상검사거리:%d` | `0x411f78` |
| 87 | `검사확장거리:%d` | `0x411f90` |
| 88 | `외부확장거리:%d` | `0x411fa8` |
| 89 | `위치보정:%d` | `0x411fc0` |
| 90 | `노이즈제거:%d` | `0x411fd0` |
| 91 | `유닛편심:N:%d` | `0x412568` |
| 92 | `범프편심:N:%d` | `0x412580` |
| 93 | `최대지름:N:%d` | `0x412590` |
| 94 | `최소지름:N:%d` | `0x4125a0` |
| 95 | `유닛편심:Y:%d` | `0x4125b0` |
| 96 | `범프편심:Y:%d` | `0x4125c8` |
| 97 | `최대지름:Y:%d` | `0x4125d8` |
| 98 | `최소지름:Y:%d` | `0x4125e8` |
| 99 | `형상:N:%d` | `0x412610` |
| 100 | `형상:Y:%d` | `0x412620` |
| 101 | `팬스마스크이용: %d` | `0x4128c8` |
| 102 | `외곽제거: %d` | `0x4128e0` |
| 103 | `에칭공차:%d` | `0x4128f0` |
| 104 | `외곽옵셋:%d` | `0x412900` |
| 105 | `밝기옵셋:%d` | `0x412910` |
| 106 | `거리보정크기옵셋:%d` | `0x412920` |
| 107 | `홀크기비율:%d` | `0x412938` |
| 108 | `마스킹옵셋:%d` | `0x412948` |
| 109 | `형상검사거리II:%d` | `0x413bf0` |
| 110 | `형상검사거리I:%d` | `0x413c08` |
| 111 | `간격:N:%d` | `0x413c38` |
| 112 | `보정거리:%d` | `0x4157c0` |
| 113 | `보정거리: %d` | `0x4157e0` |
| 114 | `측정밝기: %d` | `0x415818` |
| 115 | `먼지밝기:%d` | `0x415840` |
| 116 | `티치시측정거리:%d` | `0x415850` |
| 117 | `측정후퇴거리:%d` | `0x415868` |
| 118 | `어둔패턴 측정밝기:%d` | `0x415880` |
| 119 | `밝은패턴 측정밝기:%d` | `0x415898` |
| 120 | `내부박스크기:%d` | `0x4158c0` |
| 121 | `랜드두께:%d` | `0x4158d8` |
| 122 | `홀반지름:%d` | `0x4158e8` |
| 123 | `검사영역 옵셋:%d` | `0x415920` |
| 124 | `패드경계밝기:%d` | `0x415950` |
| 125 | `외부확장거리:%2.1f` | `0x415968` |
| 126 | `내부확장거리:%2.1f` | `0x415980` |
| 127 | `폭:N:%d` | `0x4170d0` |
| 128 | `폭:Y:%d` | `0x4170e0` |
| 129 | `밝은홀:N:%d` | `0x417100` |
| 130 | `밝은홀:Y:%d` | `0x417110` |
| 131 | `검은홀:N:%d` | `0x417120` |
| 132 | `검은홀:Y:%d` | `0x417130` |
| 133 | `최소반경:N:%d` | `0x417140` |
| 134 | `최소반경:Y:%d` | `0x417150` |
| 135 | `내외밝기비:N:%d` | `0x417160` |
| 136 | `내외밝기비:Y:%d` | `0x417178` |
| 137 | `흑점거리:N:%d` | `0x4171b0` |
| 138 | `흑점거리:Y:%d` | `0x4171c8` |
| 139 | `흑점개수:N:%d` | `0x4171f0` |
| 140 | `흑점개수:Y:%d` | `0x417210` |
| 141 | `밝기차이:N:%d` | `0x417220` |
| 142 | `밝기차이:Y:%d` | `0x417238` |
| 143 | `얼룩비율:N:%d` | `0x417270` |
| 144 | `얼룩정도:N:%d` | `0x417288` |
| 145 | `흑점거리:N:%d` | `0x417298` |
| 146 | `큰상처크기:N:%d` | `0x4172c8` |
| 147 | `큰상처밝기:N:%d` | `0x4172e0` |
| 148 | `얼룩비율:Y:%d` | `0x4172f8` |
| 149 | `얼룩정도:Y:%d` | `0x417310` |
| 150 | `흑점거리:Y:%d` | `0x417320` |
| 151 | `큰상처크기:Y:%d` | `0x417350` |
| 152 | `큰상처밝기:Y:%d` | `0x417368` |
| 153 | `홀크기: %d` | `0x41c400` |
| 154 | `랜드두께: %d` | `0x41c410` |
| 155 | `홀반지름: %d` | `0x41c420` |
| 156 | `각격길이2:N:%d` | `0x41e870` |
| 157 | `간격비2:N:%d` | `0x41e888` |
| 158 | `폭길이2:N:%d` | `0x41e898` |
| 159 | `폭비2:N:%d` | `0x41e8a8` |
| 160 | `간격길이1:N:%d` | `0x41e8b8` |
| 161 | `간격비1:N:%d` | `0x41e8d0` |
| 162 | `폭길이1:N:%d` | `0x41e8e0` |
| 163 | `폭비1:N:%d` | `0x41e8f0` |
| 164 | `각격길이2:Y:%d` | `0x41e948` |
| 165 | `간격비2:Y:%d` | `0x41e960` |
| 166 | `폭길이2:Y:%d` | `0x41e970` |
| 167 | `폭비2:Y:%d` | `0x41e980` |
| 168 | `간격길이1:Y:%d` | `0x41e990` |
| 169 | `간격비1:Y:%d` | `0x41e9a8` |
| 170 | `폭길이1:Y:%d` | `0x41e9b8` |
| 171 | `폭비1:Y:%d` | `0x41e9c8` |
| 172 | `패드미도금:N:%d` | `0x45a0c8` |
| 173 | `패드미도금:Y:%d` | `0x45a0e0` |

## 附录 E：`Control window (DLG 179)` 全 10 子页与 13 高频子对话框全量控件清单

> **数据来源**：`dialogs.json`（基线 `RT_DIALOG` 模板）+ `korean_ui_strings.json`（`DLGINIT` 下拉集合）；**脱敏核验**：零企业/厂商/品牌/客户/真实路径。  
> **重要说明**：本表为从资源模板与 DLU 坐标空间推断生成的结构化全量控件表（`ctrl_id | 类型 | DLU (x,y,w,h) | 可见 | 原标签 | 所属分组/语义提示 | 推断单位`）；精确二进制结构体偏移/DDX 成员名见 **第十二章**（`12.2`–`12.4`）。**原版拼写异常均保留并显式标注（如 `ReIsnp`、`Shringkage`、`infomation`、`Orign`、`Traget`、`Refence`）**。

#### 目录汇总

| 类别 | 对话框 ID | 标签 | DLU 尺寸 | 总控件 / 可见 |
|---|---:|---|---:|---:|
| Control 179 子页 | `256` | Control Tab 0: `Cov` (`Cover Page`) | `54×39` | `1/1` |
| Control 179 子页 | `228` | Control Tab 1: `Pos` | `553×436` | `175/175` |
| Control 179 子页 | `286` | Control Tab 2: `PadTol` | `395×435` | `294/276` |
| Control 179 子页 | `287` | Control Tab 3: `PadPrm` | `568×433` | `181/178` |
| Control 179 子页 | `232` | Control Tab 4: `Pad II` | `350×367` | `150/147` |
| Control 179 子页 | `169` | Control Tab 5: `PSRTol` | `400×435` | `254/254` |
| Control 179 子页 | `164` | Control Tab 6: `PSRPrm` | `399×432` | `187/184` |
| Control 179 子页 | `377` | Control Tab 7: `ReInspExt` | `363×466` | `316/316` |
| Control 179 子页 | `114` | Control Tab 8: `Option` | `350×385` | `66/63` |
| Control 179 子页 | `195` | Control Tab 9: `Setting` | `368×367` | `105/100` |
| 高频子对话框 | `146` | 高频子对话框：`Strip information` | `178×377` | `83/83` |
| 高频子对话框 | `178` | 高频子对话框：`Image guide data dialog` | `187×237` | `39/39` |
| 高频子对话框 | `143` | 高频子对话框：`Inspection data converter` | `640×512` | `154/100` |
| 高频子对话框 | `296` | 高频子对话框：`Illumination Calibration Setting` | `390×453` | `39/39` |
| 高频子对话框 | `334` | 高频子对话框：`Mask Modifier` | `166×75` | `11/11` |
| 高频子对话框 | `360` | 高频子对话框：`Image Processing Dlg` | `128×152` | `10/10` |
| 高频子对话框 | `270` | 高频子对话框：`Teach table` | `369×304` | `71/69` |
| 高频子对话框 | `116` | 高频子对话框：`TCP connect data` | `186×199` | `31/31` |
| 高频子对话框 | `134` | 高频子对话框：`TCP log dialog` | `215×259` | `6/6` |
| 高频子对话框 | `262` | 高频子对话框：`RS-232 Comm window` | `243×322` | `15/15` |
| 高频子对话框 | `243` | 高频子对话框：`Parameter sync. window` | `219×76` | `5/5` |
| 高频子对话框 | `173` | 高频子对话框：`Defect priority window` | `230×190` | `46/46` |
| 高频子对话框 | `216` | 高频子对话框：`SPC dlg` | `226×243` | `2/2` |

> **控件统计**：`Control 179` 全部 10 个子页合计 **`1729`** 个控件（另加容器 `DLG 179` 本身 `3` 个：`Tab1 1174`、`CONTROLS 1225 [隐藏]`、`Close 1042`）；13 个高频子对话框合计 **`512`** 个控件。

##### `DLGINIT` 关联下拉预置项（`114` / `143`）
- `DLG 114` `Combo 3990`: `NONE`, `PSRMASK`, `PSRMASKII`
- `DLG 114` `Combo 3991`: `NONE`, `PAD`, `PSR`
- `DLG 143` `Combo 2658 / 2662 / 2663`（原拼写含 `Glod tab` / `Rouing`）: `[ NULL ], Ground, Epoxy, Marking, Glod tab, Rouing, Ground1, Pattern, Ext1..Ext12`

##### `DLG 179` 容器自身控件
| ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签 | 说明 |
|---:|---|---|:---:|---|---|
| `1174` | `tab` | `(0,9,405,453)` | 是 | `Tab1` | 承载 10 个选项卡（索引 0..9） |
| `1225` | `static` | `(19,463,42,15)` | 否 | `CONTROLS` | 隐藏占位标签 |
| `1042` | `button` | `(176,464,50,14)` | 是 | `Close` | 关闭 `Control window`（注意：`1042` 仅在 `DLG 179` 中作为 Close，其余子页可能复用该 ID！） |

---

### E · 第一部分：`Control window (DLG 179)` 全部 10 个子页全量控件表

#### DLG `256` — Control Tab 0: `Cov` (`Cover Page`)

- **原始标题**：`(无标题)` | **尺寸**：`54×39 DLU` | **控件数**：总 `1` / 可见 `1` / 隐藏 `0` | 封面页；重构扩展为配方摘要与沙盒编辑

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `-1` | `static` | `(8,17,42,8)` | 是 | Cover Page | — | — |

#### DLG `228` — Control Tab 1: `Pos`

- **原始标题**：`(无标题)` | **尺寸**：`553×436 DLU` | **控件数**：总 `175` / 可见 `175` / 隐藏 `0` | `Shape position` / `Dark GV level` / `Boat Search lev` 定位与搜索参数

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `2168` | `static` | `(6,0,215,8)` | 是 | ----- PSR side --------------------------------------------------------------- | — | — |
| 2 | `-1` | `groupbox` | `(5,6,347,79)` | 是 | Strip position | — | — |
| 3 | `1074` | `edit` | `(130,13,25,12)` | 是 | — | Strip position / Diff | % |
| 4 | `1077` | `edit` | `(306,13,30,12)` | 是 | — | Strip position / Boat pos offset | pxl |
| 5 | `2123` | `checkbox` | `(102,14,23,10)` | 是 | Diff | Strip position | — |
| 6 | `1359` | `static` | `(10,15,68,8)` | 是 | Boat Search lev | Strip position | — |
| 7 | `2145` | `static` | `(161,15,11,8)` | 是 | % | Strip position | — |
| 8 | `1361` | `static` | `(177,15,126,8)` | 是 | Boat pos offset | Strip position | — |
| 9 | `-1` | `static` | `(337,15,10,8)` | 是 | pxl | Strip position | — |
| 10 | `1079` | `edit` | `(130,25,25,12)` | 是 | — | Strip position / Boat offset H | pxl |
| 11 | `1075` | `edit` | `(306,25,25,12)` | 是 | — | Strip position / Total min GV | GV |
| 12 | `1360` | `static` | `(10,27,117,8)` | 是 | Boat offset H | Strip position | — |
| 13 | `-1` | `static` | `(161,27,11,8)` | 是 | pxl | Strip position | — |
| 14 | `1362` | `static` | `(177,27,126,8)` | 是 | Total min GV | Strip position | — |
| 15 | `-1` | `static` | `(337,27,10,8)` | 是 | GV | Strip position | — |
| 16 | `1073` | `edit` | `(130,37,25,12)` | 是 | — | Strip position / n | GV |
| 17 | `1097` | `edit` | `(306,37,25,12)` | 是 | — | Strip position / Total max GV | GV |
| 18 | `-1` | `static` | `(337,38,10,8)` | 是 | GV | Strip position | — |
| 19 | `1363` | `static` | `(10,39,117,8)` | 是 | n | Strip position | — |
| 20 | `1137` | `static` | `(161,39,11,8)` | 是 | GV | Strip position | — |
| 21 | `1379` | `static` | `(177,40,126,8)` | 是 | Total max GV | Strip position | — |
| 22 | `1078` | `edit` | `(306,49,25,12)` | 是 | — | Strip position / dev | % |
| 23 | `1023` | `checkbox` | `(10,51,117,10)` | 是 | Shape position | Strip position | — |
| 24 | `1364` | `static` | `(177,51,126,8)` | 是 | dev | Strip position | — |
| 25 | `1138` | `static` | `(337,51,10,8)` | 是 | % | Strip position | — |
| 26 | `1090` | `edit` | `(306,61,25,12)` | 是 | — | Strip position / Trigger # | pxl |
| 27 | `1378` | `static` | `(177,62,126,8)` | 是 | Trigger # | Strip position | — |
| 28 | `-1` | `static` | `(337,62,10,8)` | 是 | pxl | Strip position | — |
| 29 | `1088` | `edit` | `(130,63,25,12)` | 是 | — | Strip position / I. Stretching | pxl |
| 30 | `1376` | `static` | `(10,65,117,8)` | 是 | I. Stretching | Strip position | — |
| 31 | `-1` | `static` | `(161,65,11,8)` | 是 | pxl | Strip position | — |
| 32 | `1089` | `edit` | `(306,73,25,12)` | 是 | — | Strip position / O. Stretching | pxl |
| 33 | `1377` | `static` | `(177,75,126,8)` | 是 | O. Stretching | Strip position | — |
| 34 | `-1` | `static` | `(337,75,10,8)` | 是 | pxl | Strip position | — |
| 35 | `-1` | `groupbox` | `(5,86,347,54)` | 是 | Unit position | — | — |
| 36 | `1024` | `edit` | `(130,92,25,12)` | 是 | — | Unit position / n | GV |
| 37 | `1065` | `edit` | `(306,92,25,12)` | 是 | — | Unit position / Dark GV level | % |
| 38 | `1135` | `static` | `(161,94,11,8)` | 是 | GV | Unit position | — |
| 39 | `1365` | `static` | `(10,95,117,8)` | 是 | n | Unit position | — |
| 40 | `1367` | `static` | `(177,95,126,8)` | 是 | Dark GV level | Unit position | — |
| 41 | `1140` | `static` | `(337,95,10,8)` | 是 | % | Unit position | — |
| 42 | `1025` | `edit` | `(130,104,25,12)` | 是 | — | Unit position / Diff | % |
| 43 | `1114` | `edit` | `(306,104,25,12)` | 是 | — | Unit position / Dust GV | GV |
| 44 | `2124` | `checkbox` | `(102,106,23,10)` | 是 | Diff | Unit position | — |
| 45 | `1136` | `static` | `(161,106,11,8)` | 是 | % | Unit position | — |
| 46 | `1366` | `static` | `(10,107,68,8)` | 是 | dev | Unit position | — |
| 47 | `1368` | `static` | `(177,107,126,8)` | 是 | Dust GV | Unit position | — |
| 48 | `1142` | `static` | `(337,107,10,8)` | 是 | GV | Unit position | — |
| 49 | `1091` | `edit` | `(306,116,14,12)` | 是 | — | Unit position / I. Stretching | pxl |
| 50 | `2018` | `static` | `(224,118,80,8)` | 是 | I. Stretching | Unit position | — |
| 51 | `-1` | `static` | `(320,118,9,8)` | 是 | pxl | Unit position | — |
| 52 | `1028` | `checkbox` | `(8,121,99,8)` | 是 | Shape pos | Unit position | — |
| 53 | `1093` | `edit` | `(175,121,14,12)` | 是 | — | Unit position / Trigger dist | pxl |
| 54 | `2017` | `static` | `(112,122,59,8)` | 是 | Trigger dist | Unit position | — |
| 55 | `-1` | `static` | `(189,123,9,8)` | 是 | pxl | Unit position | — |
| 56 | `1092` | `edit` | `(306,128,14,12)` | 是 | — | Unit position / O. Stretching | pxl |
| 57 | `2019` | `static` | `(224,130,79,8)` | 是 | O. Stretching | Unit position | — |
| 58 | `-1` | `static` | `(323,130,9,8)` | 是 | pxl | Unit position | — |
| 59 | `2169` | `static` | `(6,142,214,8)` | 是 | ----- Pad side --------------------------------------------------------------- | — | — |
| 60 | `-1` | `groupbox` | `(5,149,347,79)` | 是 | Strip position | — | — |
| 61 | `1076` | `edit` | `(130,156,25,12)` | 是 | — | Strip position / Boat Search lev | % |
| 62 | `1081` | `edit` | `(306,156,30,12)` | 是 | — | Strip position / Boat pos offset | pxl |
| 63 | `1369` | `static` | `(10,158,117,8)` | 是 | Boat Search lev | Strip position | — |
| 64 | `-1` | `static` | `(161,158,11,8)` | 是 | % | Strip position | — |
| 65 | `1370` | `static` | `(177,158,126,8)` | 是 | Boat pos offset | Strip position | — |
| 66 | `-1` | `static` | `(337,158,10,8)` | 是 | pxl | Strip position | — |
| 67 | `1080` | `edit` | `(130,168,25,12)` | 是 | — | Strip position / Boat offset H | pxl |
| 68 | `1082` | `edit` | `(306,168,25,12)` | 是 | — | Strip position / Total min GV | GV |
| 69 | `1371` | `static` | `(10,170,117,8)` | 是 | Boat offset H | Strip position | — |
| 70 | `-1` | `static` | `(161,170,11,8)` | 是 | pxl | Strip position | — |
| 71 | `1372` | `static` | `(177,170,126,8)` | 是 | Total min GV | Strip position | — |
| 72 | `-1` | `static` | `(337,170,10,8)` | 是 | GV | Strip position | — |
| 73 | `1083` | `edit` | `(130,180,25,12)` | 是 | — | Strip position / n | GV |
| 74 | `1098` | `edit` | `(306,180,25,12)` | 是 | — | Strip position / Total max GV | GV |
| 75 | `1381` | `static` | `(177,181,126,8)` | 是 | Total max GV | Strip position | — |
| 76 | `1122` | `static` | `(10,182,117,8)` | 是 | n | Strip position | — |
| 77 | `1143` | `static` | `(161,182,11,8)` | 是 | GV | Strip position | — |
| 78 | `-1` | `static` | `(337,184,10,8)` | 是 | GV | Strip position | — |
| 79 | `1084` | `edit` | `(306,192,25,12)` | 是 | — | Strip position / dev | % |
| 80 | `1022` | `checkbox` | `(10,193,117,10)` | 是 | Shape position | Strip position | — |
| 81 | `1123` | `static` | `(177,194,126,8)` | 是 | dev | Strip position | — |
| 82 | `1146` | `static` | `(337,194,10,8)` | 是 | % | Strip position | — |
| 83 | `1085` | `edit` | `(130,204,25,12)` | 是 | — | Strip position / I. Stretching | pxl |
| 84 | `1087` | `edit` | `(306,204,25,12)` | 是 | — | Strip position / Trigger # | pxl |
| 85 | `1373` | `static` | `(10,206,117,8)` | 是 | I. Stretching | Strip position | — |
| 86 | `-1` | `static` | `(161,206,11,8)` | 是 | pxl | Strip position | — |
| 87 | `1375` | `static` | `(177,206,126,8)` | 是 | Trigger # | Strip position | — |
| 88 | `-1` | `static` | `(337,206,10,8)` | 是 | pxl | Strip position | — |
| 89 | `1086` | `edit` | `(306,216,25,12)` | 是 | — | Strip position / O. Stretching | pxl |
| 90 | `1374` | `static` | `(177,218,126,8)` | 是 | O. Stretching | Strip position | — |
| 91 | `-1` | `static` | `(337,218,10,8)` | 是 | pxl | Strip position | — |
| 92 | `-1` | `groupbox` | `(5,229,347,54)` | 是 | Unit position | — | — |
| 93 | `1026` | `edit` | `(130,235,25,12)` | 是 | — | Unit position / n | GV |
| 94 | `1066` | `edit` | `(306,235,25,12)` | 是 | — | Unit position / Dark GV level | % |
| 95 | `1139` | `static` | `(161,237,11,8)` | 是 | GV | Unit position | — |
| 96 | `1119` | `static` | `(10,238,117,8)` | 是 | n | Unit position | — |
| 97 | `1145` | `static` | `(177,238,126,8)` | 是 | Dark GV level | Unit position | — |
| 98 | `1141` | `static` | `(337,238,10,8)` | 是 | % | Unit position | — |
| 99 | `1027` | `edit` | `(130,247,25,12)` | 是 | — | Unit position / dev | % |
| 100 | `1115` | `edit` | `(306,247,25,12)` | 是 | — | Unit position / Dust GV | GV |
| 101 | `1147` | `static` | `(161,249,11,8)` | 是 | % | Unit position | — |
| 102 | `1124` | `static` | `(10,250,117,8)` | 是 | dev | Unit position | — |
| 103 | `1149` | `static` | `(177,250,126,8)` | 是 | Dust GV | Unit position | — |
| 104 | `1150` | `static` | `(337,250,10,8)` | 是 | GV | Unit position | — |
| 105 | `1094` | `edit` | `(306,259,14,12)` | 是 | — | Unit position / I. Stretching | pxl |
| 106 | `-1` | `static` | `(320,261,9,8)` | 是 | pxl | Unit position | — |
| 107 | `1096` | `edit` | `(175,262,14,12)` | 是 | — | Unit position / Trigger dist | pxl |
| 108 | `2021` | `static` | `(226,262,76,8)` | 是 | I. Stretching | Unit position | — |
| 109 | `1029` | `checkbox` | `(8,263,100,8)` | 是 | Shape pos | Unit position | — |
| 110 | `2020` | `static` | `(112,264,59,8)` | 是 | Trigger dist | Unit position | — |
| 111 | `-1` | `static` | `(189,264,9,8)` | 是 | pxl | Unit position | — |
| 112 | `1095` | `edit` | `(306,271,14,12)` | 是 | — | Unit position / O. Stretching | pxl |
| 113 | `2022` | `static` | `(226,273,78,8)` | 是 | O. Stretching | Unit position | — |
| 114 | `-1` | `static` | `(323,273,9,8)` | 是 | pxl | Unit position | — |
| 115 | `2170` | `static` | `(6,284,224,8)` | 是 | ----- ReIsnp side --------------------------------------------------------------- | 原拼写:ReIsnp | — |
| 116 | `-1` | `groupbox` | `(6,291,347,79)` | 是 | Strip position | — | — |
| 117 | `1099` | `edit` | `(130,298,25,12)` | 是 | — | Strip position / Boat Search lev | % |
| 118 | `1102` | `edit` | `(306,298,30,12)` | 是 | — | Strip position / Boat pos offset | pxl |
| 119 | `1380` | `static` | `(10,300,117,8)` | 是 | Boat Search lev | Strip position | — |
| 120 | `-1` | `static` | `(162,300,11,8)` | 是 | % | Strip position | — |
| 121 | `1383` | `static` | `(178,300,126,8)` | 是 | Boat pos offset | Strip position | — |
| 122 | `-1` | `static` | `(338,300,10,8)` | 是 | pxl | Strip position | — |
| 123 | `1100` | `edit` | `(130,310,25,12)` | 是 | — | Strip position / Boat offset H | pxl |
| 124 | `1103` | `edit` | `(306,310,25,12)` | 是 | — | Strip position / Total min GV | GV |
| 125 | `1384` | `static` | `(10,312,117,8)` | 是 | Boat offset H | Strip position | — |
| 126 | `-1` | `static` | `(162,312,11,8)` | 是 | pxl | Strip position | — |
| 127 | `1382` | `static` | `(178,312,126,8)` | 是 | Total min GV | Strip position | — |
| 128 | `-1` | `static` | `(338,312,10,8)` | 是 | GV | Strip position | — |
| 129 | `1101` | `edit` | `(130,322,25,12)` | 是 | — | Strip position / n | GV |
| 130 | `1111` | `edit` | `(306,322,25,12)` | 是 | — | Strip position / Total max GV | GV |
| 131 | `1388` | `static` | `(178,323,126,8)` | 是 | Total max GV | Strip position | — |
| 132 | `1125` | `static` | `(10,324,117,8)` | 是 | n | Strip position | — |
| 133 | `1152` | `static` | `(162,324,11,8)` | 是 | GV | Strip position | — |
| 134 | `-1` | `static` | `(338,326,10,8)` | 是 | GV | Strip position | — |
| 135 | `1104` | `edit` | `(306,334,25,12)` | 是 | — | Strip position / dev | % |
| 136 | `1031` | `checkbox` | `(10,335,117,10)` | 是 | Shape position | Strip position | — |
| 137 | `1126` | `static` | `(178,336,126,8)` | 是 | dev | Strip position | — |
| 138 | `1153` | `static` | `(338,336,10,8)` | 是 | % | Strip position | — |
| 139 | `1106` | `edit` | `(130,346,25,12)` | 是 | — | Strip position / I. Stretching | pxl |
| 140 | `1105` | `edit` | `(306,346,25,12)` | 是 | — | Strip position / Trigger # | pxl |
| 141 | `1385` | `static` | `(10,348,117,8)` | 是 | I. Stretching | Strip position | — |
| 142 | `-1` | `static` | `(162,348,11,8)` | 是 | pxl | Strip position | — |
| 143 | `1387` | `static` | `(178,348,126,8)` | 是 | Trigger # | Strip position | — |
| 144 | `-1` | `static` | `(338,348,10,8)` | 是 | pxl | Strip position | — |
| 145 | `1107` | `edit` | `(306,358,25,12)` | 是 | — | Strip position / O. Stretching | pxl |
| 146 | `1386` | `static` | `(178,360,126,8)` | 是 | O. Stretching | Strip position | — |
| 147 | `-1` | `static` | `(338,360,10,8)` | 是 | pxl | Strip position | — |
| 148 | `-1` | `groupbox` | `(6,371,347,54)` | 是 | Unit position | — | — |
| 149 | `1030` | `edit` | `(494,374,25,12)` | 是 | — | PSR/Pad trans coincidence | pxl |
| 150 | `1120` | `static` | `(374,375,117,8)` | 是 | PSR/Pad trans coincidence | — | — |
| 151 | `2154` | `checkbox` | `(360,376,9,8)` | 是 | — | Dark GV level | — |
| 152 | `2153` | `static` | `(526,376,11,8)` | 是 | pxl | — | — |
| 153 | `1032` | `edit` | `(130,377,25,12)` | 是 | — | Unit position / n | GV |
| 154 | `1067` | `edit` | `(306,377,25,12)` | 是 | — | Unit position / Dark GV level | % |
| 155 | `1144` | `static` | `(162,379,11,8)` | 是 | GV | Unit position | — |
| 156 | `1121` | `static` | `(10,380,117,8)` | 是 | n | Unit position | — |
| 157 | `1148` | `static` | `(178,380,126,8)` | 是 | Dark GV level | Unit position | — |
| 158 | `1151` | `static` | `(338,380,10,8)` | 是 | % | Unit position | — |
| 159 | `1033` | `edit` | `(130,389,25,12)` | 是 | — | Unit position / dev | % |
| 160 | `1116` | `edit` | `(306,389,25,12)` | 是 | — | Unit position / Dust GV | GV |
| 161 | `1154` | `static` | `(162,391,11,8)` | 是 | % | Unit position | — |
| 162 | `1127` | `static` | `(10,392,117,8)` | 是 | dev | Unit position | — |
| 163 | `1155` | `static` | `(178,392,126,8)` | 是 | Dust GV | Unit position | — |
| 164 | `1156` | `static` | `(338,392,10,8)` | 是 | GV | Unit position | — |
| 165 | `1109` | `edit` | `(306,401,14,12)` | 是 | — | Unit position / I. Stretching | pxl |
| 166 | `-1` | `static` | `(320,403,9,8)` | 是 | pxl | Unit position | — |
| 167 | `1108` | `edit` | `(176,404,14,12)` | 是 | — | Unit position / Trigger dist | pxl |
| 168 | `2023` | `static` | `(226,404,76,8)` | 是 | I. Stretching | Unit position | — |
| 169 | `1034` | `checkbox` | `(8,406,100,8)` | 是 | Shape pos | Unit position | — |
| 170 | `2025` | `static` | `(112,406,59,8)` | 是 | Trigger dist | Unit position | — |
| 171 | `-1` | `static` | `(190,406,9,8)` | 是 | pxl | Unit position | — |
| 172 | `1110` | `edit` | `(306,413,14,12)` | 是 | — | Unit position / O. Stretching | pxl |
| 173 | `2024` | `static` | `(226,415,78,8)` | 是 | O. Stretching | Unit position | — |
| 174 | `-1` | `static` | `(324,415,9,8)` | 是 | pxl | Unit position | — |
| 175 | `2186` | `checkbox` | `(8,425,78,10)` | 是 | Use Scale Factor | — | — |

#### DLG `286` — Control Tab 2: `PadTol`

- **原始标题**：`(无标题)` | **尺寸**：`395×435 DLU` | **控件数**：总 `294` / 可见 `276` / 隐藏 `18` | 焊盘检测公差主表（`AbsGV`/`OL`/`Pattern`/`Fence mask`）

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `-1` | `static` | `(4,0,187,12)` | 是 | Fence mask - Ground | — | — |
| 2 | `-1` | `static` | `(198,0,187,12)` | 是 | Fence mask - Routing | — | — |
| 3 | `1359` | `checkbox` | `(7,3,10,8)` | 是 | — | — | — |
| 4 | `1362` | `checkbox` | `(202,3,10,8)` | 是 | — | Fence mask - Ground | — |
| 5 | `1242` | `edit` | `(53,16,26,12)` | 是 | — | BPL | % |
| 6 | `1122` | `edit` | `(149,16,26,12)` | 是 | — | BPS | pxl |
| 7 | `1133` | `edit` | `(340,16,25,12)` | 是 | — | — | — |
| 8 | `1880` | `static` | `(198,17,44,8)` | 是 | Routing GV | — | — |
| 9 | `1850` | `static` | `(5,18,44,8)` | 是 | BPL | — | — |
| 10 | `1851` | `static` | `(101,18,44,8)` | 是 | BPS | — | — |
| 11 | `-1` | `static` | `(179,18,11,8)` | 是 | pxl | — | — |
| 12 | `1397` | `static` | `(83,19,12,8)` | 是 | % | — | — |
| 13 | `-1` | `static` | `(198,27,187,12)` | 是 | Fence mask - Gold tab | — | — |
| 14 | `1148` | `edit` | `(53,28,26,12)` | 是 | — | BDL | % |
| 15 | `1157` | `edit` | `(149,28,26,12)` | 是 | — | BDS | pxl |
| 16 | `-1` | `static` | `(83,30,12,8)` | 是 | % | — | — |
| 17 | `-1` | `static` | `(179,30,9,8)` | 是 | pxl | — | — |
| 18 | `1358` | `checkbox` | `(202,30,10,8)` | 是 | — | BDS | — |
| 19 | `1909` | `static` | `(5,31,44,8)` | 是 | BDL | — | — |
| 20 | `1910` | `static` | `(101,31,44,8)` | 是 | BDS | — | — |
| 21 | `-1` | `static` | `(459,31,105,12)` | 否 | Pattern | 隐藏 | — |
| 22 | `1132` | `checkbox` | `(532,33,14,10)` | 否 | — | 隐藏 | — |
| 23 | `1246` | `edit` | `(246,39,25,12)` | 是 | — | BPL | % |
| 24 | `1243` | `edit` | `(53,40,26,12)` | 是 | — | PL | % |
| 25 | `1244` | `edit` | `(149,40,26,12)` | 是 | — | PS | pxl |
| 26 | `1247` | `edit` | `(340,40,25,12)` | 是 | — | BPS | pxl |
| 27 | `1398` | `static` | `(83,41,12,8)` | 是 | % | — | — |
| 28 | `1881` | `static` | `(198,41,44,8)` | 是 | BPL | — | — |
| 29 | `1852` | `static` | `(5,42,44,8)` | 是 | PL | — | — |
| 30 | `1853` | `static` | `(101,42,44,8)` | 是 | PS | — | — |
| 31 | `-1` | `static` | `(179,42,9,8)` | 是 | pxl | — | — |
| 32 | `1392` | `static` | `(275,42,11,8)` | 是 | % | — | — |
| 33 | `-1` | `static` | `(369,42,9,8)` | 是 | pxl | — | — |
| 34 | `1882` | `static` | `(292,43,44,8)` | 是 | BPS | — | — |
| 35 | `1250` | `edit` | `(543,43,21,12)` | 否 | — | 隐藏 | — |
| 36 | `1252` | `edit` | `(543,43,21,12)` | 否 | — | 隐藏 | — |
| 37 | `-1` | `static` | `(546,47,18,8)` | 否 | OLen | 隐藏 | — |
| 38 | `1263` | `edit` | `(246,51,25,12)` | 是 | — | BDL | % |
| 39 | `1139` | `edit` | `(53,52,26,12)` | 是 | — | DL | % |
| 40 | `1140` | `edit` | `(149,52,26,12)` | 是 | — | DS | pxl |
| 41 | `1264` | `edit` | `(340,52,25,12)` | 是 | — | BDS | pxl |
| 42 | `-1` | `static` | `(83,53,12,8)` | 是 | % | — | — |
| 43 | `1855` | `static` | `(101,53,44,8)` | 是 | DS | — | — |
| 44 | `1917` | `static` | `(198,53,44,8)` | 是 | BDL | — | — |
| 45 | `1854` | `static` | `(5,54,44,8)` | 是 | DL | — | — |
| 46 | `-1` | `static` | `(179,54,9,8)` | 是 | pxl | — | — |
| 47 | `-1` | `static` | `(275,54,11,8)` | 是 | % | — | — |
| 48 | `1904` | `static` | `(292,54,44,8)` | 是 | BDS | — | — |
| 49 | `-1` | `static` | `(369,54,9,8)` | 是 | pxl | — | — |
| 50 | `1251` | `edit` | `(543,56,21,12)` | 否 | — | 隐藏 | — |
| 51 | `1253` | `edit` | `(543,56,21,12)` | 否 | — | 隐藏 | — |
| 52 | `-1` | `static` | `(546,59,18,8)` | 否 | MLen | 隐藏 | — |
| 53 | `1248` | `edit` | `(246,63,25,12)` | 是 | — | PL | % |
| 54 | `1245` | `edit` | `(53,64,26,12)` | 是 | — | OL | % |
| 55 | `1249` | `edit` | `(340,64,25,12)` | 是 | — | PS | pxl |
| 56 | `-1` | `static` | `(83,65,12,8)` | 是 | % | — | — |
| 57 | `1883` | `static` | `(198,65,44,8)` | 是 | PL | — | — |
| 58 | `1856` | `static` | `(5,66,44,8)` | 是 | OL | — | — |
| 59 | `1027` | `checkbox` | `(101,66,41,10)` | 是 | AbsGV | — | — |
| 60 | `1396` | `static` | `(275,66,11,8)` | 是 | % | — | — |
| 61 | `1884` | `static` | `(292,66,44,8)` | 是 | PS | — | — |
| 62 | `2123` | `checkbox` | `(150,67,32,8)` | 是 | AMM | — | — |
| 63 | `-1` | `static` | `(369,67,9,8)` | 是 | pxl | — | — |
| 64 | `1085` | `edit` | `(543,68,21,12)` | 否 | — | 隐藏 | — |
| 65 | `1087` | `edit` | `(543,68,21,12)` | 否 | — | 隐藏 | — |
| 66 | `-1` | `static` | `(546,71,18,8)` | 否 | SLen | 隐藏 | — |
| 67 | `1257` | `edit` | `(246,75,25,12)` | 是 | — | DL | % |
| 68 | `1151` | `edit` | `(53,76,26,12)` | 是 | — | SSS | pxl |
| 69 | `1258` | `edit` | `(340,76,25,12)` | 是 | — | DS | pxl |
| 70 | `-1` | `static` | `(84,77,9,8)` | 是 | pxl | — | — |
| 71 | `1152` | `edit` | `(149,77,26,12)` | 是 | — | SSD | pxl |
| 72 | `1885` | `static` | `(198,77,44,8)` | 是 | DL | — | — |
| 73 | `1857` | `static` | `(5,78,44,8)` | 是 | SSS | — | — |
| 74 | `-1` | `static` | `(369,78,9,8)` | 是 | pxl | — | — |
| 75 | `1858` | `static` | `(101,79,44,8)` | 是 | SSD | — | — |
| 76 | `-1` | `static` | `(179,79,9,8)` | 是 | pxl | — | — |
| 77 | `-1` | `static` | `(275,79,11,8)` | 是 | % | — | — |
| 78 | `1886` | `static` | `(292,79,44,8)` | 是 | DS | — | — |
| 79 | `1086` | `edit` | `(543,80,21,12)` | 否 | — | 隐藏 | — |
| 80 | `1095` | `edit` | `(543,80,21,12)` | 否 | — | 隐藏 | — |
| 81 | `-1` | `static` | `(546,83,18,8)` | 否 | ULen | 隐藏 | — |
| 82 | `1121` | `edit` | `(246,87,25,12)` | 是 | — | OL | % |
| 83 | `1164` | `edit` | `(53,88,26,12)` | 是 | — | Spot Lvl | % |
| 84 | `1165` | `edit` | `(149,89,26,12)` | 是 | — | Spot Size | % |
| 85 | `1887` | `static` | `(198,89,44,8)` | 是 | OL | — | — |
| 86 | `1919` | `static` | `(5,90,44,8)` | 是 | Spot Lvl | — | — |
| 87 | `-1` | `static` | `(84,90,9,8)` | 是 | % | — | — |
| 88 | `-1` | `static` | `(275,90,11,8)` | 是 | % | — | — |
| 89 | `1026` | `checkbox` | `(292,90,48,10)` | 是 | AbsGV | — | — |
| 90 | `1920` | `static` | `(101,91,44,8)` | 是 | Spot Size | — | — |
| 91 | `-1` | `static` | `(179,91,9,8)` | 是 | % | — | — |
| 92 | `2127` | `checkbox` | `(340,91,40,8)` | 是 | AMM | — | — |
| 93 | `1254` | `checkbox` | `(462,92,102,10)` | 否 | Connection inspection only | 隐藏 | — |
| 94 | `1182` | `checkbox` | `(493,92,71,10)` | 否 | Thin check only | 隐藏 | — |
| 95 | `1389` | `checkbox` | `(525,92,39,10)` | 否 | Do O/M | 隐藏 | — |
| 96 | `1390` | `checkbox` | `(526,92,38,10)` | 否 | Do S/U | 隐藏 | — |
| 97 | `1153` | `edit` | `(246,99,25,12)` | 是 | — | SSS | pxl |
| 98 | `1888` | `static` | `(198,101,44,8)` | 是 | SSS | — | — |
| 99 | `1693` | `checkbox` | `(292,101,21,10)` | 是 | RS | — | — |
| 100 | `-1` | `static` | `(275,102,9,8)` | 是 | pxl | — | — |
| 101 | `-1` | `static` | `(4,104,187,12)` | 是 | Fence mask - Epoxy | — | — |
| 102 | `1360` | `checkbox` | `(7,107,10,8)` | 是 | — | — | — |
| 103 | `1154` | `edit` | `(246,111,25,12)` | 是 | — | NSS | — |
| 104 | `1889` | `static` | `(198,112,44,8)` | 是 | NSS | — | — |
| 105 | `1115` | `edit` | `(53,116,26,12)` | 是 | — | BPL | % |
| 106 | `1123` | `edit` | `(149,118,26,12)` | 是 | — | BPS | pxl |
| 107 | `1859` | `static` | `(5,119,44,8)` | 是 | BPL | — | — |
| 108 | `-1` | `static` | `(83,119,8,8)` | 是 | % | — | — |
| 109 | `1860` | `static` | `(101,119,44,8)` | 是 | BPS | — | — |
| 110 | `-1` | `static` | `(179,121,9,8)` | 是 | pxl | — | — |
| 111 | `-1` | `static` | `(198,124,187,12)` | 是 | Fence mask - Pattern | — | — |
| 112 | `1364` | `checkbox` | `(202,126,10,8)` | 是 | — | BDS | — |
| 113 | `1158` | `edit` | `(53,128,26,12)` | 是 | — | BDL | % |
| 114 | `-1` | `static` | `(83,130,8,8)` | 是 | % | — | — |
| 115 | `1912` | `static` | `(101,130,44,8)` | 是 | BDS | — | — |
| 116 | `1159` | `edit` | `(149,130,26,12)` | 是 | — | BDS | pxl |
| 117 | `1911` | `static` | `(5,131,44,8)` | 是 | BDL | — | — |
| 118 | `-1` | `static` | `(179,132,9,8)` | 是 | pxl | — | — |
| 119 | `1255` | `edit` | `(246,136,25,12)` | 是 | — | BPL | % |
| 120 | `1256` | `edit` | `(340,136,25,12)` | 是 | — | BPS | pxl |
| 121 | `1891` | `static` | `(292,137,44,8)` | 是 | BPS | — | — |
| 122 | `1393` | `static` | `(275,138,11,8)` | 是 | % | — | — |
| 123 | `1890` | `static` | `(198,139,44,8)` | 是 | BPL | — | — |
| 124 | `-1` | `static` | `(369,139,9,8)` | 是 | pxl | — | — |
| 125 | `1124` | `edit` | `(53,140,26,12)` | 是 | — | PL | % |
| 126 | `1125` | `edit` | `(149,142,26,12)` | 是 | — | PS | pxl |
| 127 | `-1` | `static` | `(83,143,8,8)` | 是 | % | — | — |
| 128 | `1862` | `static` | `(101,143,44,8)` | 是 | PS | — | — |
| 129 | `1861` | `static` | `(5,144,44,8)` | 是 | PL | — | — |
| 130 | `-1` | `static` | `(179,144,9,8)` | 是 | pxl | — | — |
| 131 | `1265` | `edit` | `(246,148,25,12)` | 是 | — | BDL | % |
| 132 | `1266` | `edit` | `(340,148,25,12)` | 是 | — | BDS | pxl |
| 133 | `1918` | `static` | `(292,149,44,8)` | 是 | BDS | — | — |
| 134 | `1905` | `static` | `(198,150,44,8)` | 是 | BDL | — | — |
| 135 | `-1` | `static` | `(275,151,11,8)` | 是 | % | — | — |
| 136 | `-1` | `static` | `(369,151,9,8)` | 是 | pxl | — | — |
| 137 | `1134` | `edit` | `(53,152,26,12)` | 是 | — | DL | % |
| 138 | `1135` | `edit` | `(149,154,26,12)` | 是 | — | DS | pxl |
| 139 | `1863` | `static` | `(5,155,44,8)` | 是 | DL | — | — |
| 140 | `-1` | `static` | `(83,155,8,8)` | 是 | % | — | — |
| 141 | `1864` | `static` | `(101,155,44,8)` | 是 | DS | — | — |
| 142 | `-1` | `static` | `(179,156,9,8)` | 是 | pxl | — | — |
| 143 | `1259` | `edit` | `(246,160,25,12)` | 是 | — | PL | % |
| 144 | `1260` | `edit` | `(340,160,25,12)` | 是 | — | PS | pxl |
| 145 | `1893` | `static` | `(292,161,44,8)` | 是 | PS | — | — |
| 146 | `1892` | `static` | `(198,162,44,8)` | 是 | PL | — | — |
| 147 | `1401` | `static` | `(275,163,11,8)` | 是 | % | — | — |
| 148 | `-1` | `static` | `(369,163,9,8)` | 是 | pxl | — | — |
| 149 | `1126` | `edit` | `(53,164,26,12)` | 是 | — | OL | % |
| 150 | `1865` | `static` | `(5,166,44,8)` | 是 | OL | — | — |
| 151 | `-1` | `static` | `(83,167,8,8)` | 是 | % | — | — |
| 152 | `1030` | `checkbox` | `(101,167,64,10)` | 是 | AbsGV | — | — |
| 153 | `2124` | `checkbox` | `(149,168,40,8)` | 是 | AMM | — | — |
| 154 | `1261` | `edit` | `(246,172,25,12)` | 是 | — | DL | % |
| 155 | `1262` | `edit` | `(340,172,25,12)` | 是 | — | DS | pxl |
| 156 | `-1` | `static` | `(275,174,11,8)` | 是 | % | — | — |
| 157 | `-1` | `static` | `(369,174,9,8)` | 是 | pxl | — | — |
| 158 | `1894` | `static` | `(198,175,44,8)` | 是 | DL | — | — |
| 159 | `1166` | `edit` | `(53,176,26,12)` | 是 | — | Spot Lvl | % |
| 160 | `1895` | `static` | `(292,176,44,8)` | 是 | DS | — | — |
| 161 | `1167` | `edit` | `(149,177,26,12)` | 是 | — | Spot Size | % |
| 162 | `1921` | `static` | `(5,178,44,8)` | 是 | Spot Lvl | — | — |
| 163 | `-1` | `static` | `(83,179,9,8)` | 是 | % | — | — |
| 164 | `1922` | `static` | `(101,179,44,8)` | 是 | Spot Size | — | — |
| 165 | `-1` | `static` | `(179,179,9,8)` | 是 | % | — | — |
| 166 | `1147` | `edit` | `(246,184,25,12)` | 是 | — | OL | % |
| 167 | `1029` | `checkbox` | `(292,186,48,10)` | 是 | AbsGV | — | — |
| 168 | `1896` | `static` | `(198,187,44,8)` | 是 | OL | — | — |
| 169 | `-1` | `static` | `(275,187,11,8)` | 是 | % | — | — |
| 170 | `2128` | `checkbox` | `(340,187,40,8)` | 是 | AMM | — | — |
| 171 | `-1` | `static` | `(4,194,187,12)` | 是 | Fence mask - Marking | — | — |
| 172 | `1155` | `edit` | `(246,196,25,12)` | 是 | — | SSS | pxl |
| 173 | `1156` | `edit` | `(340,196,25,12)` | 是 | — | SSD | — |
| 174 | `1361` | `checkbox` | `(7,197,10,8)` | 是 | — | — | — |
| 175 | `1897` | `static` | `(198,198,44,8)` | 是 | SSS | — | — |
| 176 | `-1` | `static` | `(275,198,9,8)` | 是 | pxl | — | — |
| 177 | `1898` | `static` | `(292,199,44,8)` | 是 | SSD | — | — |
| 178 | `1127` | `edit` | `(53,207,26,12)` | 是 | — | BPL | % |
| 179 | `1128` | `edit` | `(149,207,26,12)` | 是 | — | BPS | pxl |
| 180 | `-1` | `static` | `(179,208,9,8)` | 是 | pxl | — | — |
| 181 | `1866` | `static` | `(5,209,44,8)` | 是 | BPL | — | — |
| 182 | `-1` | `static` | `(83,209,8,8)` | 是 | % | — | — |
| 183 | `1867` | `static` | `(101,209,44,8)` | 是 | BPS | — | — |
| 184 | `-1` | `static` | `(198,209,187,12)` | 是 | Fence mask - Zero Paint | — | — |
| 185 | `1365` | `checkbox` | `(202,212,10,8)` | 是 | — | BPS | — |
| 186 | `1160` | `edit` | `(53,219,26,12)` | 是 | — | BDL | % |
| 187 | `1161` | `edit` | `(149,219,26,12)` | 是 | — | BDS | pxl |
| 188 | `1913` | `static` | `(5,221,44,8)` | 是 | BDL | — | — |
| 189 | `-1` | `static` | `(83,221,8,8)` | 是 | % | — | — |
| 190 | `1914` | `static` | `(101,221,44,8)` | 是 | BDS | — | — |
| 191 | `-1` | `static` | `(179,221,9,8)` | 是 | pxl | — | — |
| 192 | `1020` | `edit` | `(246,224,25,12)` | 是 | — | Avg brightness | GV |
| 193 | `-1` | `static` | `(275,226,11,8)` | 是 | GV | — | — |
| 194 | `1903` | `static` | `(198,228,44,8)` | 是 | Avg brightness | — | — |
| 195 | `1129` | `edit` | `(53,231,26,12)` | 是 | — | PL | % |
| 196 | `1130` | `edit` | `(149,231,26,12)` | 是 | — | PS | pxl |
| 197 | `1868` | `static` | `(5,233,44,8)` | 是 | PL | — | — |
| 198 | `-1` | `static` | `(83,233,8,8)` | 是 | % | — | — |
| 199 | `1869` | `static` | `(101,233,44,8)` | 是 | PS | — | — |
| 200 | `-1` | `static` | `(179,233,9,8)` | 是 | pxl | — | — |
| 201 | `-1` | `static` | `(198,238,187,12)` | 是 | Via hole | — | — |
| 202 | `1136` | `edit` | `(53,243,26,12)` | 是 | — | DL | % |
| 203 | `1137` | `edit` | `(149,243,26,12)` | 是 | — | DS | pxl |
| 204 | `-1` | `static` | `(179,244,9,8)` | 是 | pxl | — | — |
| 205 | `1870` | `static` | `(5,245,44,8)` | 是 | DL | — | — |
| 206 | `-1` | `static` | `(83,245,8,8)` | 是 | % | — | — |
| 207 | `1871` | `static` | `(101,245,44,8)` | 是 | DS | — | — |
| 208 | `1018` | `edit` | `(353,252,25,12)` | 是 | — | Check1 | % |
| 209 | `-1` | `static` | `(379,253,9,8)` | 是 | % | — | — |
| 210 | `1899` | `static` | `(198,254,44,8)` | 是 | Blind lev | — | — |
| 211 | `1022` | `checkbox` | `(344,254,8,10)` | 是 | Check1 | — | — |
| 212 | `1131` | `edit` | `(53,255,26,12)` | 是 | — | OL | % |
| 213 | `1766` | `edit` | `(149,255,26,12)` | 是 | — | Min avg. | — |
| 214 | `1872` | `static` | `(5,256,44,8)` | 是 | OL | — | — |
| 215 | `-1` | `static` | `(101,256,44,8)` | 是 | Min avg. | — | — |
| 216 | `-1` | `static` | `(83,257,8,8)` | 是 | % | — | — |
| 217 | `1109` | `edit` | `(353,264,25,12)` | 是 | — | Check1 | pxl |
| 218 | `-1` | `static` | `(379,265,9,8)` | 是 | pxl | — | — |
| 219 | `1900` | `static` | `(198,266,44,8)` | 是 | Min thickness | — | — |
| 220 | `1024` | `checkbox` | `(344,266,8,10)` | 是 | Check1 | — | — |
| 221 | `1692` | `checkbox` | `(284,268,51,8)` | 是 | Area# insp | — | — |
| 222 | `2125` | `checkbox` | `(149,269,40,8)` | 是 | AMM | — | — |
| 223 | `1019` | `edit` | `(353,276,25,12)` | 是 | — | Check1 | % |
| 224 | `1901` | `static` | `(198,277,44,8)` | 是 | Dark hole | — | — |
| 225 | `-1` | `static` | `(379,277,9,8)` | 是 | % | — | — |
| 226 | `1023` | `checkbox` | `(344,278,8,10)` | 是 | Check1 | — | — |
| 227 | `-1` | `static` | `(4,279,187,12)` | 是 | Fence mask - Ground 1 | — | — |
| 228 | `1363` | `checkbox` | `(8,282,10,8)` | 是 | — | — | — |
| 229 | `1110` | `edit` | `(353,288,25,12)` | 是 | — | Check1 | % |
| 230 | `-1` | `static` | `(379,289,9,8)` | 是 | % | — | — |
| 231 | `1902` | `static` | `(198,290,44,8)` | 是 | Bright hole | — | — |
| 232 | `1025` | `checkbox` | `(344,290,8,10)` | 是 | Check1 | — | — |
| 233 | `1138` | `edit` | `(53,291,26,12)` | 是 | — | BPL | % |
| 234 | `1141` | `edit` | `(149,293,26,12)` | 是 | — | BPS | pxl |
| 235 | `1873` | `static` | `(5,294,44,8)` | 是 | BPL | — | — |
| 236 | `1400` | `static` | `(83,294,10,8)` | 是 | % | — | — |
| 237 | `1874` | `static` | `(101,294,44,8)` | 是 | BPS | — | — |
| 238 | `-1` | `static` | `(179,296,9,8)` | 是 | pxl | — | — |
| 239 | `-1` | `static` | `(198,301,187,12)` | 是 | Lead XY | — | — |
| 240 | `1162` | `edit` | `(53,303,26,12)` | 是 | — | BDL | % |
| 241 | `3827` | `checkbox` | `(201,304,10,8)` | 是 | — | BDS | — |
| 242 | `-1` | `static` | `(83,305,10,8)` | 是 | % | — | — |
| 243 | `1163` | `edit` | `(149,305,26,12)` | 是 | — | BDS | pxl |
| 244 | `1915` | `static` | `(5,306,44,8)` | 是 | BDL | — | — |
| 245 | `1916` | `static` | `(101,306,44,8)` | 是 | BDS | — | — |
| 246 | `-1` | `static` | `(179,308,9,8)` | 是 | pxl | — | — |
| 247 | `3834` | `edit` | `(246,314,25,12)` | 是 | — | SR | % |
| 248 | `3836` | `edit` | `(340,314,25,12)` | 是 | — | MR | % |
| 249 | `1142` | `edit` | `(53,315,26,12)` | 是 | — | PL | % |
| 250 | `3832` | `static` | `(292,316,33,8)` | 是 | MR | — | — |
| 251 | `1399` | `static` | `(83,317,10,8)` | 是 | % | — | — |
| 252 | `1143` | `edit` | `(149,317,26,12)` | 是 | — | PS | pxl |
| 253 | `3830` | `static` | `(198,317,33,8)` | 是 | SR | — | — |
| 254 | `-1` | `static` | `(275,317,8,8)` | 是 | % | — | — |
| 255 | `1875` | `static` | `(5,318,44,8)` | 是 | PL | — | — |
| 256 | `1876` | `static` | `(101,318,44,8)` | 是 | PS | — | — |
| 257 | `-1` | `static` | `(370,318,8,8)` | 是 | % | — | — |
| 258 | `-1` | `static` | `(179,319,9,8)` | 是 | pxl | — | — |
| 259 | `1144` | `edit` | `(53,327,26,12)` | 是 | — | DL | % |
| 260 | `3835` | `edit` | `(246,327,25,12)` | 是 | — | SW | — |
| 261 | `3837` | `edit` | `(340,327,25,12)` | 是 | — | MW | — |
| 262 | `-1` | `static` | `(83,329,10,8)` | 是 | % | — | — |
| 263 | `1878` | `static` | `(101,329,44,8)` | 是 | DS | — | — |
| 264 | `1145` | `edit` | `(149,329,26,12)` | 是 | — | DS | pxl |
| 265 | `-1` | `static` | `(276,329,13,8)` | 是 | mcr | — | — |
| 266 | `3833` | `static` | `(292,329,33,8)` | 是 | MW | — | — |
| 267 | `1877` | `static` | `(5,330,44,8)` | 是 | DL | — | — |
| 268 | `-1` | `static` | `(179,330,9,8)` | 是 | pxl | — | — |
| 269 | `3831` | `static` | `(198,331,33,8)` | 是 | SW | — | — |
| 270 | `-1` | `static` | `(370,332,13,8)` | 是 | mcr | — | — |
| 271 | `1146` | `edit` | `(53,339,26,12)` | 是 | — | OL | % |
| 272 | `-1` | `static` | `(83,340,10,8)` | 是 | % | — | — |
| 273 | `1879` | `static` | `(5,341,44,8)` | 是 | OL | — | — |
| 274 | `1028` | `checkbox` | `(101,341,44,10)` | 是 | AbsGV | — | — |
| 275 | `2126` | `checkbox` | `(149,342,40,8)` | 是 | AMM | — | — |
| 276 | `-1` | `static` | `(4,353,187,12)` | 是 | Slot | — | — |
| 277 | `2206` | `edit` | `(53,365,26,12)` | 是 | — | OL | % |
| 278 | `3703` | `static` | `(6,368,44,8)` | 是 | OL | — | — |
| 279 | `1402` | `static` | `(83,368,13,8)` | 是 | % | — | — |
| 280 | `3709` | `edit` | `(53,377,26,12)` | 是 | — | Slot shift Min | — |
| 281 | `3707` | `static` | `(83,379,13,8)` | 是 | mcr | — | — |
| 282 | `3704` | `static` | `(6,380,44,8)` | 是 | Slot shift Min | — | — |
| 283 | `1001` | `button` | `(241,380,72,19)` | 是 | Ext. surface | — | — |
| 284 | `1042` | `button` | `(314,380,72,19)` | 是 | Pattern tolerance | — | — |
| 285 | `1150` | `edit` | `(53,389,26,12)` | 是 | — | Slot shift Max | — |
| 286 | `3708` | `static` | `(83,390,13,8)` | 是 | mcr | — | — |
| 287 | `3705` | `static` | `(6,391,44,8)` | 是 | Slot shift Max | — | — |
| 288 | `2845` | `button` | `(241,399,72,19)` | 是 | Ext.SPM | — | — |
| 289 | `2846` | `button` | `(314,399,72,19)` | 是 | Ext.PM | — | — |
| 290 | `1149` | `edit` | `(53,401,26,12)` | 是 | — | StandardGV | GV |
| 291 | `3706` | `static` | `(6,403,44,8)` | 是 | StandardGV | — | — |
| 292 | `-1` | `static` | `(83,403,13,8)` | 是 | GV | — | — |
| 293 | `2504` | `button` | `(349,418,17,13)` | 是 | 1 | — | — |
| 294 | `2482` | `button` | `(367,418,17,13)` | 是 | 2 | — | — |

#### DLG `287` — Control Tab 3: `PadPrm`

- **原始标题**：`(无标题)` | **尺寸**：`568×433 DLU` | **控件数**：总 `181` / 可见 `178` / 隐藏 `3` | 焊盘检测参数主表（`Via hole`/`Trigger`/`Ring`/`Search lev`）

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `-1` | `static` | `(4,3,163,12)` | 是 | Fence mask - Ground | — | — |
| 2 | `-1` | `static` | `(175,3,163,12)` | 是 | Via hole | — | — |
| 3 | `1063` | `edit` | `(301,15,25,12)` | 是 | — | Trigger dist | pxl |
| 4 | `1234` | `edit` | `(53,16,13,12)` | 是 | — | Trigger # | pxl |
| 5 | `1626` | `checkbox` | `(88,17,21,10)` | 是 | FG | — | — |
| 6 | `1023` | `checkbox` | `(125,17,26,10)` | 是 | Dark | — | — |
| 7 | `1992` | `static` | `(4,18,45,8)` | 是 | Trigger # | — | — |
| 8 | `-1` | `static` | `(71,18,11,8)` | 是 | pxl | — | — |
| 9 | `2002` | `static` | `(175,19,121,8)` | 是 | Trigger dist | — | — |
| 10 | `-1` | `static` | `(331,19,9,8)` | 是 | pxl | — | — |
| 11 | `1064` | `edit` | `(301,27,25,12)` | 是 | — | Ring dist | pxl |
| 12 | `-1` | `static` | `(4,29,163,12)` | 是 | Fence mask - Epoxy | — | — |
| 13 | `2003` | `static` | `(175,31,121,8)` | 是 | Ring dist | — | — |
| 14 | `-1` | `static` | `(331,31,10,8)` | 是 | pxl | — | — |
| 15 | `1065` | `edit` | `(301,39,25,12)` | 是 | — | Ring thickness | pxl |
| 16 | `1122` | `edit` | `(53,42,13,12)` | 是 | — | Trigger # | pxl |
| 17 | `1627` | `checkbox` | `(88,43,21,10)` | 是 | FG | — | — |
| 18 | `2004` | `static` | `(175,43,122,8)` | 是 | Ring thickness | — | — |
| 19 | `-1` | `static` | `(331,43,9,8)` | 是 | pxl | — | — |
| 20 | `1993` | `static` | `(4,44,45,8)` | 是 | Trigger # | — | — |
| 21 | `-1` | `static` | `(71,44,11,8)` | 是 | pxl | — | — |
| 22 | `2123` | `checkbox` | `(125,44,31,10)` | 是 | Dark | — | — |
| 23 | `1066` | `edit` | `(301,51,25,12)` | 是 | — | Search lev | GV |
| 24 | `-1` | `static` | `(4,55,163,12)` | 是 | Fence mask - Marking | — | — |
| 25 | `2005` | `static` | `(175,55,121,8)` | 是 | Search lev | — | — |
| 26 | `-1` | `static` | `(331,55,12,8)` | 是 | GV | — | — |
| 27 | `1068` | `edit` | `(301,63,25,12)` | 是 | — | Search len | pxl |
| 28 | `2006` | `static` | `(175,67,121,8)` | 是 | Search len | — | — |
| 29 | `-1` | `static` | `(331,67,9,8)` | 是 | pxl | — | — |
| 30 | `1123` | `edit` | `(53,68,13,12)` | 是 | — | Trigger # | pxl |
| 31 | `1628` | `checkbox` | `(88,69,21,10)` | 是 | FG | — | — |
| 32 | `1022` | `checkbox` | `(125,69,26,10)` | 是 | Dark | — | — |
| 33 | `1994` | `static` | `(4,70,45,8)` | 是 | Trigger # | — | — |
| 34 | `-1` | `static` | `(71,70,11,8)` | 是 | pxl | — | — |
| 35 | `1067` | `edit` | `(301,75,25,12)` | 是 | — | Hole size | pxl |
| 36 | `2007` | `static` | `(175,79,121,8)` | 是 | Hole size | — | — |
| 37 | `-1` | `static` | `(331,79,9,8)` | 是 | pxl | — | — |
| 38 | `-1` | `static` | `(4,81,163,12)` | 是 | Fence mask - Gold tab | — | — |
| 39 | `-1` | `static` | `(175,89,163,12)` | 是 | Pattern | — | — |
| 40 | `1124` | `edit` | `(53,94,13,12)` | 是 | — | Trigger # | pxl |
| 41 | `1629` | `checkbox` | `(88,95,21,10)` | 是 | FG | — | — |
| 42 | `1995` | `static` | `(4,96,45,8)` | 是 | Trigger # | — | — |
| 43 | `-1` | `static` | `(71,96,11,8)` | 是 | pxl | — | — |
| 44 | `1025` | `checkbox` | `(125,96,26,8)` | 是 | Dark | — | — |
| 45 | `1059` | `edit` | `(302,102,25,12)` | 是 | — | B. ptn search lev | % |
| 46 | `2118` | `edit` | `(121,104,26,12)` | 是 | — | FG # | — |
| 47 | `2008` | `static` | `(175,105,123,8)` | 是 | B. ptn search lev | — | — |
| 48 | `-1` | `static` | `(332,105,8,8)` | 是 | % | — | — |
| 49 | `1636` | `checkbox` | `(11,106,66,10)` | 是 | Lower average | — | — |
| 50 | `-1` | `static` | `(94,106,16,8)` | 是 | FG # | — | — |
| 51 | `-1` | `static` | `(150,106,18,8)` | 是 | times | — | — |
| 52 | `1060` | `edit` | `(302,114,25,12)` | 是 | — | D. ptn search lev | % |
| 53 | `-1` | `static` | `(4,117,163,12)` | 是 | Fence mask - Routing | — | — |
| 54 | `2009` | `static` | `(175,117,123,8)` | 是 | D. ptn search lev | — | — |
| 55 | `-1` | `static` | `(332,117,8,8)` | 是 | % | — | — |
| 56 | `1078` | `edit` | `(302,126,25,12)` | 是 | — | Search len | % |
| 57 | `2010` | `static` | `(175,129,123,8)` | 是 | Search len | — | — |
| 58 | `1609` | `static` | `(332,129,14,8)` | 是 | % | — | — |
| 59 | `1129` | `edit` | `(53,130,13,12)` | 是 | — | Trigger # | pxl |
| 60 | `1630` | `checkbox` | `(88,131,21,10)` | 是 | FG | — | — |
| 61 | `2124` | `checkbox` | `(125,131,40,11)` | 是 | Dark | — | — |
| 62 | `1996` | `static` | `(4,132,45,8)` | 是 | Trigger # | — | — |
| 63 | `-1` | `static` | `(71,132,11,8)` | 是 | pxl | — | — |
| 64 | `1079` | `edit` | `(302,139,25,12)` | 是 | — | Search from | pxl |
| 65 | `2011` | `static` | `(175,142,122,8)` | 是 | Search from | — | — |
| 66 | `-1` | `static` | `(332,142,11,8)` | 是 | pxl | — | — |
| 67 | `-1` | `static` | `(4,143,163,12)` | 是 | Fence mask - Ground 1 | — | — |
| 68 | `1080` | `edit` | `(302,152,25,12)` | 是 | — | Teach search len | pxl |
| 69 | `2012` | `static` | `(175,155,122,8)` | 是 | Teach search len | — | — |
| 70 | `-1` | `static` | `(332,155,11,8)` | 是 | pxl | — | — |
| 71 | `1235` | `edit` | `(53,156,13,12)` | 是 | — | Trigger # | pxl |
| 72 | `1631` | `checkbox` | `(88,157,21,10)` | 是 | FG | — | — |
| 73 | `1997` | `static` | `(4,158,45,8)` | 是 | Trigger # | — | — |
| 74 | `-1` | `static` | `(71,158,11,8)` | 是 | pxl | — | — |
| 75 | `2125` | `checkbox` | `(125,158,39,9)` | 是 | Dark | — | — |
| 76 | `1082` | `edit` | `(302,165,25,12)` | 是 | — | Trigger dist | pxl |
| 77 | `2013` | `static` | `(175,167,122,8)` | 是 | Trigger dist | — | — |
| 78 | `-1` | `static` | `(332,167,11,8)` | 是 | pxl | — | — |
| 79 | `-1` | `static` | `(4,169,163,12)` | 是 | Fence mask - Pattern | — | — |
| 80 | `1081` | `edit` | `(302,177,25,12)` | 否 | — | BG search length ; 隐藏 | — |
| 81 | `2014` | `static` | `(175,179,122,8)` | 否 | BG search length | 隐藏 | — |
| 82 | `-1` | `static` | `(332,179,11,8)` | 否 | pxl | 隐藏 | — |
| 83 | `1236` | `edit` | `(53,182,13,12)` | 是 | — | Trigger # | pxl |
| 84 | `1026` | `checkbox` | `(88,183,21,10)` | 是 | FG | — | — |
| 85 | `1024` | `checkbox` | `(125,183,26,10)` | 是 | Dark | — | — |
| 86 | `1998` | `static` | `(4,184,45,8)` | 是 | Trigger # | — | — |
| 87 | `-1` | `static` | `(71,184,11,8)` | 是 | pxl | — | — |
| 88 | `1083` | `edit` | `(302,189,25,12)` | 是 | — | Dust GV | GV |
| 89 | `2015` | `static` | `(175,191,122,8)` | 是 | Dust GV | — | — |
| 90 | `-1` | `static` | `(332,191,11,8)` | 是 | GV | — | — |
| 91 | `-1` | `static` | `(175,203,163,12)` | 是 | Area ratio | — | — |
| 92 | `2117` | `edit` | `(28,206,26,12)` | 是 | — | FG # | — |
| 93 | `-1` | `static` | `(369,206,166,12)` | 是 | SR Alignment | — | — |
| 94 | `-1` | `static` | `(4,208,16,8)` | 是 | FG # | — | — |
| 95 | `-1` | `static` | `(58,208,18,8)` | 是 | times | — | — |
| 96 | `1125` | `edit` | `(302,217,25,12)` | 是 | — | Search level | % |
| 97 | `-1` | `static` | `(332,218,11,8)` | 是 | % | — | — |
| 98 | `2016` | `static` | `(175,219,123,8)` | 是 | Search level | — | — |
| 99 | `2638` | `edit` | `(496,221,25,12)` | 是 | — | Inner Search Level | % |
| 100 | `3876` | `static` | `(369,222,114,8)` | 是 | Inner Search Level | — | — |
| 101 | `2205` | `button` | `(4,223,165,11)` | 是 | Warpage Correction | — | — |
| 102 | `-1` | `static` | `(526,223,11,8)` | 是 | % | — | — |
| 103 | `-1` | `static` | `(175,232,165,12)` | 是 | Fence mask - Zero Paint | — | — |
| 104 | `2639` | `edit` | `(496,233,25,12)` | 是 | — | Outer Search Level | % |
| 105 | `1126` | `edit` | `(128,234,25,12)` | 是 | — | Trigger # | pxl |
| 106 | `-1` | `static` | `(526,234,11,8)` | 是 | % | — | — |
| 107 | `3877` | `static` | `(369,235,98,8)` | 是 | Outer Search Level | — | — |
| 108 | `1999` | `static` | `(4,236,119,8)` | 是 | Trigger # | — | — |
| 109 | `-1` | `static` | `(161,239,11,8)` | 是 | pxl | — | — |
| 110 | `2641` | `edit` | `(496,245,25,12)` | 是 | — | Dust GV | GV |
| 111 | `1130` | `edit` | `(128,246,25,12)` | 是 | — | Strip level trigger # | pxl |
| 112 | `1131` | `edit` | `(302,246,25,12)` | 是 | — | Trigger # | pxl |
| 113 | `3878` | `static` | `(369,246,93,8)` | 是 | Dust GV | — | — |
| 114 | `-1` | `static` | `(525,246,11,8)` | 是 | GV | — | — |
| 115 | `-1` | `static` | `(332,247,11,8)` | 是 | pxl | — | — |
| 116 | `2017` | `static` | `(4,248,119,8)` | 是 | Strip level trigger # | — | — |
| 117 | `3880` | `static` | `(175,249,123,8)` | 是 | Trigger # | — | — |
| 118 | `-1` | `static` | `(161,251,11,8)` | 是 | pxl | — | — |
| 119 | `2640` | `edit` | `(496,257,25,12)` | 是 | — | Minimum Approach Dist | pxl |
| 120 | `1127` | `edit` | `(128,258,25,12)` | 是 | — | Inner stretching | pxl |
| 121 | `3881` | `static` | `(369,258,101,8)` | 是 | Minimum Approach Dist | — | — |
| 122 | `-1` | `static` | `(526,258,11,8)` | 是 | pxl | — | — |
| 123 | `2000` | `static` | `(4,260,119,8)` | 是 | Inner stretching | — | — |
| 124 | `-1` | `static` | `(175,261,163,12)` | 是 | LEAD XY | — | — |
| 125 | `-1` | `static` | `(161,263,11,8)` | 是 | pxl | — | — |
| 126 | `1128` | `edit` | `(128,271,25,12)` | 是 | — | Outer stretching | pxl |
| 127 | `2001` | `static` | `(4,273,119,8)` | 是 | Outer stretching | — | — |
| 128 | `3849` | `edit` | `(302,274,25,12)` | 是 | — | Shrinkage | % |
| 129 | `3838` | `static` | `(175,275,124,8)` | 是 | Shrinkage | — | — |
| 130 | `-1` | `static` | `(161,276,11,8)` | 是 | pxl | — | — |
| 131 | `-1` | `static` | `(332,276,8,8)` | 是 | % | — | — |
| 132 | `-1` | `static` | `(4,284,163,12)` | 是 | Slot | — | — |
| 133 | `3850` | `edit` | `(302,286,25,12)` | 是 | — | Inspection area | % |
| 134 | `3839` | `static` | `(175,287,124,8)` | 是 | Inspection area | — | — |
| 135 | `-1` | `static` | `(332,288,8,8)` | 是 | % | — | — |
| 136 | `1132` | `edit` | `(128,297,25,12)` | 是 | — | Pad search level | % |
| 137 | `3851` | `edit` | `(302,298,25,12)` | 是 | — | Width lev | % |
| 138 | `2019` | `static` | `(4,299,119,8)` | 是 | Pad search level | — | — |
| 139 | `3840` | `static` | `(175,299,124,8)` | 是 | Width lev | — | — |
| 140 | `-1` | `static` | `(332,300,8,8)` | 是 | % | — | — |
| 141 | `-1` | `static` | `(162,302,11,8)` | 是 | % | — | — |
| 142 | `1133` | `edit` | `(128,309,25,12)` | 是 | — | Slot search level | % |
| 143 | `3852` | `edit` | `(302,310,25,12)` | 是 | — | Space lev | % |
| 144 | `2020` | `static` | `(4,311,119,8)` | 是 | Slot search level | — | — |
| 145 | `3841` | `static` | `(175,311,124,8)` | 是 | Space lev | — | — |
| 146 | `-1` | `static` | `(332,312,8,8)` | 是 | % | — | — |
| 147 | `-1` | `static` | `(161,315,11,8)` | 是 | % | — | — |
| 148 | `2207` | `edit` | `(128,321,25,12)` | 是 | — | Seg width | pxl |
| 149 | `3853` | `edit` | `(302,322,25,12)` | 是 | — | Missing len | pxl |
| 150 | `2022` | `static` | `(4,323,119,8)` | 是 | Seg width | — | — |
| 151 | `3842` | `static` | `(175,323,124,8)` | 是 | Missing len | — | — |
| 152 | `-1` | `static` | `(332,324,10,8)` | 是 | pxl | — | — |
| 153 | `-1` | `static` | `(162,326,11,8)` | 是 | pxl | — | — |
| 154 | `2208` | `edit` | `(128,333,25,12)` | 是 | — | Seg thickness | pxl |
| 155 | `3854` | `edit` | `(302,334,25,12)` | 是 | — | Search from | pxl |
| 156 | `2023` | `static` | `(4,335,119,8)` | 是 | Seg thickness | — | — |
| 157 | `3843` | `static` | `(175,335,124,8)` | 是 | Search from | — | — |
| 158 | `-1` | `static` | `(332,336,10,8)` | 是 | pxl | — | — |
| 159 | `-1` | `static` | `(162,338,11,8)` | 是 | pxl | — | — |
| 160 | `1134` | `edit` | `(128,345,25,12)` | 是 | — | Edge offset | pxl |
| 161 | `3855` | `edit` | `(302,346,25,12)` | 是 | — | Search len | pxl |
| 162 | `2021` | `static` | `(4,347,119,8)` | 是 | Edge offset | — | — |
| 163 | `3844` | `static` | `(175,347,124,8)` | 是 | Search len | — | — |
| 164 | `-1` | `static` | `(332,348,10,8)` | 是 | pxl | — | — |
| 165 | `-1` | `static` | `(162,350,11,8)` | 是 | pxl | — | — |
| 166 | `1135` | `edit` | `(128,357,25,12)` | 是 | — | Back ground GV | pxl |
| 167 | `1020` | `edit` | `(302,358,25,12)` | 是 | — | Connect lev | % |
| 168 | `2024` | `static` | `(4,359,119,8)` | 是 | Back ground GV | — | — |
| 169 | `3845` | `static` | `(175,359,124,8)` | 是 | Connect lev | — | — |
| 170 | `-1` | `static` | `(332,360,8,8)` | 是 | % | — | — |
| 171 | `-1` | `static` | `(162,362,11,8)` | 是 | pxl | — | — |
| 172 | `3856` | `edit` | `(302,370,25,12)` | 是 | — | Calib ratio | % |
| 173 | `3848` | `static` | `(175,371,124,8)` | 是 | Calib ratio | — | — |
| 174 | `-1` | `static` | `(332,372,8,8)` | 是 | % | — | — |
| 175 | `3846` | `static` | `(175,382,124,8)` | 是 | Trigger dist | — | — |
| 176 | `3142` | `edit` | `(302,382,25,12)` | 是 | — | Trigger dist | pxl |
| 177 | `-1` | `static` | `(332,384,10,8)` | 是 | pxl | — | — |
| 178 | `1001` | `button` | `(195,396,49,19)` | 是 | Ext. surface | — | — |
| 179 | `1004` | `button` | `(248,396,49,19)` | 是 | Ext.SPM | — | — |
| 180 | `2861` | `button` | `(300,396,49,19)` | 是 | Ext.PM | — | — |
| 181 | `2504` | `button` | `(332,416,17,13)` | 是 | 1 | — | — |

#### DLG `232` — Control Tab 4: `Pad II`

- **原始标题**：`(无标题)` | **尺寸**：`350×367 DLU` | **控件数**：总 `150` / 可见 `147` / 隐藏 `3` | `SPM II Tolerance` 与扩展焊盘公差

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `1042` | `button` | `(3,2,165,12)` | 是 | SPM II Tolerance | — | — |
| 2 | `-1` | `static` | `(175,2,165,12)` | 是 | SPM II Parameter | — | — |
| 3 | `1068` | `edit` | `(312,17,25,12)` | 是 | — | Avg. denoising | % |
| 4 | `1073` | `edit` | `(136,18,25,12)` | 是 | — | Open | % |
| 5 | `1946` | `static` | `(175,19,136,8)` | 是 | Avg. denoising | — | — |
| 6 | `-1` | `static` | `(338,19,9,8)` | 是 | % | — | — |
| 7 | `1931` | `static` | `(3,20,120,8)` | 是 | Open | — | — |
| 8 | `1022` | `checkbox` | `(126,20,10,8)` | 是 | — | Open | — |
| 9 | `-1` | `static` | `(161,20,8,8)` | 是 | % | — | — |
| 10 | `1069` | `edit` | `(312,29,25,12)` | 否 | — | Pit level offset ; 隐藏 | — |
| 11 | `1074` | `edit` | `(136,30,25,12)` | 是 | — | Pit lev | % |
| 12 | `1947` | `static` | `(175,31,136,8)` | 否 | Pit level offset | 隐藏 | — |
| 13 | `-1` | `static` | `(338,31,9,8)` | 否 | % | 隐藏 | — |
| 14 | `1932` | `static` | `(3,32,120,8)` | 是 | Pit lev | — | — |
| 15 | `1023` | `checkbox` | `(126,32,10,8)` | 是 | — | Pit lev | — |
| 16 | `-1` | `static` | `(161,32,8,8)` | 是 | % | — | — |
| 17 | `1070` | `edit` | `(312,41,25,12)` | 是 | — | Trigger dist | pxl |
| 18 | `1075` | `edit` | `(136,42,25,12)` | 是 | — | Pit size | pxl |
| 19 | `1948` | `static` | `(175,43,136,8)` | 是 | Trigger dist | — | — |
| 20 | `-1` | `static` | `(338,43,9,8)` | 是 | pxl | — | — |
| 21 | `1933` | `static` | `(3,44,120,8)` | 是 | Pit size | — | — |
| 22 | `-1` | `static` | `(161,44,11,8)` | 是 | pxl | — | — |
| 23 | `1071` | `edit` | `(312,53,25,12)` | 是 | — | Inner stretching | pxl |
| 24 | `1076` | `edit` | `(136,54,25,12)` | 是 | — | Discolor lev | % |
| 25 | `1949` | `static` | `(175,55,136,8)` | 是 | Inner stretching | — | — |
| 26 | `-1` | `static` | `(338,55,9,8)` | 是 | pxl | — | — |
| 27 | `1934` | `static` | `(3,56,120,8)` | 是 | Discolor lev | — | — |
| 28 | `1024` | `checkbox` | `(126,56,10,8)` | 是 | — | Discolor lev | — |
| 29 | `-1` | `static` | `(161,56,8,8)` | 是 | % | — | — |
| 30 | `1072` | `edit` | `(312,65,25,12)` | 是 | — | Outer stretching | pxl |
| 31 | `1077` | `edit` | `(136,66,25,12)` | 是 | — | Discolor size | pxl |
| 32 | `1950` | `static` | `(175,67,136,8)` | 是 | Outer stretching | — | — |
| 33 | `-1` | `static` | `(338,67,9,8)` | 是 | pxl | — | — |
| 34 | `1935` | `static` | `(3,68,120,8)` | 是 | Discolor size | — | — |
| 35 | `-1` | `static` | `(161,68,11,8)` | 是 | pxl | — | — |
| 36 | `1081` | `edit` | `(312,77,25,12)` | 是 | — | Insp. stretching | pxl |
| 37 | `1079` | `edit` | `(136,78,25,12)` | 是 | — | Scratch lev | % |
| 38 | `1951` | `static` | `(175,79,136,8)` | 是 | Insp. stretching | — | — |
| 39 | `-1` | `static` | `(338,79,9,8)` | 是 | pxl | — | — |
| 40 | `1936` | `static` | `(3,80,120,8)` | 是 | Scratch lev | — | — |
| 41 | `1025` | `checkbox` | `(126,80,10,8)` | 是 | — | Scratch lev | — |
| 42 | `-1` | `static` | `(161,80,8,8)` | 是 | % | — | — |
| 43 | `1084` | `edit` | `(312,89,25,12)` | 是 | — | Quality search lev | % |
| 44 | `1080` | `edit` | `(136,90,25,12)` | 是 | — | Scratch size | pxl |
| 45 | `1952` | `static` | `(175,91,136,8)` | 是 | Quality search lev | — | — |
| 46 | `-1` | `static` | `(338,91,9,8)` | 是 | % | — | — |
| 47 | `1937` | `static` | `(3,92,120,8)` | 是 | Scratch size | — | — |
| 48 | `-1` | `static` | `(161,92,11,8)` | 是 | pxl | — | — |
| 49 | `1086` | `edit` | `(312,101,25,12)` | 是 | — | Quality stretching | pxl |
| 50 | `1083` | `edit` | `(136,102,25,12)` | 是 | — | Cont. lev | % |
| 51 | `1953` | `static` | `(175,103,136,8)` | 是 | Quality stretching | — | — |
| 52 | `-1` | `static` | `(338,103,9,8)` | 是 | pxl | — | — |
| 53 | `1938` | `static` | `(3,104,120,8)` | 是 | Cont. lev | — | — |
| 54 | `1026` | `checkbox` | `(126,104,10,8)` | 是 | — | Cont. lev | — |
| 55 | `-1` | `static` | `(161,104,8,8)` | 是 | % | — | — |
| 56 | `2288` | `edit` | `(312,113,25,12)` | 是 | — | Quality stretching II | pxl |
| 57 | `1118` | `edit` | `(136,114,25,12)` | 是 | — | Shape quality | pxl |
| 58 | `-1` | `static` | `(339,115,9,8)` | 是 | pxl | — | — |
| 59 | `1939` | `static` | `(3,116,120,8)` | 是 | Shape quality | — | — |
| 60 | `1143` | `checkbox` | `(126,116,10,8)` | 是 | — | Shape quality | — |
| 61 | `-1` | `static` | `(161,116,10,8)` | 是 | pxl | — | — |
| 62 | `1956` | `static` | `(175,116,136,8)` | 是 | Quality stretching II | — | — |
| 63 | `2862` | `edit` | `(312,126,25,12)` | 是 | — | By fence | pxl |
| 64 | `2289` | `edit` | `(136,127,25,12)` | 是 | — | Shape quality II | pxl |
| 65 | `1955` | `static` | `(3,128,120,8)` | 是 | Shape quality II | — | — |
| 66 | `1144` | `checkbox` | `(126,128,10,8)` | 是 | — | Shape quality II | — |
| 67 | `-1` | `static` | `(162,128,10,8)` | 是 | pxl | — | — |
| 68 | `1957` | `static` | `(175,129,80,8)` | 是 | Etching factor allowance | — | — |
| 69 | `2124` | `checkbox` | `(267,129,42,8)` | 是 | By fence | — | — |
| 70 | `-1` | `static` | `(339,129,10,8)` | 是 | pxl | — | — |
| 71 | `2643` | `edit` | `(136,139,25,12)` | 是 | — | ABS open | GV |
| 72 | `2644` | `static` | `(3,141,121,8)` | 是 | ABS open | — | — |
| 73 | `-1` | `static` | `(162,141,12,8)` | 是 | GV | — | — |
| 74 | `-1` | `static` | `(177,141,165,11)` | 是 | SPM II - Critical area | — | — |
| 75 | `1078` | `edit` | `(318,154,20,12)` | 是 | — | Insp. stretching | pxl |
| 76 | `-1` | `static` | `(338,155,9,8)` | 是 | pxl | — | — |
| 77 | `1954` | `static` | `(175,156,140,8)` | 是 | Insp. stretching | — | — |
| 78 | `1712` | `button` | `(3,158,165,10)` | 是 | SPM II - Critcal area | — | — |
| 79 | `1082` | `edit` | `(136,170,25,12)` | 是 | — | Pit lev | % |
| 80 | `1940` | `static` | `(4,172,120,8)` | 是 | Pit lev | — | — |
| 81 | `1709` | `checkbox` | `(126,172,10,8)` | 是 | — | Pit lev | — |
| 82 | `-1` | `static` | `(161,172,8,8)` | 是 | % | — | — |
| 83 | `-1` | `static` | `(177,178,165,11)` | 是 | LEAD XY - II  Parameter | — | — |
| 84 | `1085` | `edit` | `(136,182,25,12)` | 是 | — | Pit size | pxl |
| 85 | `1941` | `static` | `(4,184,120,8)` | 是 | Pit size | — | — |
| 86 | `-1` | `static` | `(161,184,11,8)` | 是 | pxl | — | — |
| 87 | `1087` | `edit` | `(136,194,25,12)` | 是 | — | Discolor lev | % |
| 88 | `1942` | `static` | `(4,196,120,8)` | 是 | Discolor lev | — | — |
| 89 | `1710` | `checkbox` | `(126,196,10,8)` | 是 | — | Discolor lev | — |
| 90 | `-1` | `static` | `(161,196,8,8)` | 是 | % | — | — |
| 91 | `2291` | `edit` | `(313,196,25,12)` | 是 | — | Shrinkage | % |
| 92 | `2300` | `static` | `(178,198,136,9)` | 是 | Shrinkage | — | — |
| 93 | `-1` | `static` | `(339,198,8,8)` | 是 | % | — | — |
| 94 | `1088` | `edit` | `(136,206,25,12)` | 是 | — | Discolor size | pxl |
| 95 | `1943` | `static` | `(4,208,120,8)` | 是 | Discolor size | — | — |
| 96 | `-1` | `static` | `(161,208,11,8)` | 是 | pxl | — | — |
| 97 | `2292` | `edit` | `(313,209,25,12)` | 是 | — | Inspection area | % |
| 98 | `2301` | `static` | `(178,212,136,9)` | 是 | Inspection area | — | — |
| 99 | `-1` | `static` | `(339,212,8,8)` | 是 | % | — | — |
| 100 | `1089` | `edit` | `(136,218,25,12)` | 是 | — | Scratch lev | % |
| 101 | `1944` | `static` | `(4,220,120,8)` | 是 | Scratch lev | — | — |
| 102 | `1711` | `checkbox` | `(126,220,10,8)` | 是 | — | Scratch lev | — |
| 103 | `-1` | `static` | `(161,220,8,8)` | 是 | % | — | — |
| 104 | `2293` | `edit` | `(313,222,25,12)` | 是 | — | Width lev | % |
| 105 | `2302` | `static` | `(178,224,136,9)` | 是 | Width lev | — | — |
| 106 | `-1` | `static` | `(339,225,8,8)` | 是 | % | — | — |
| 107 | `1090` | `edit` | `(136,230,25,12)` | 是 | — | Scratch size | pxl |
| 108 | `1945` | `static` | `(4,232,120,8)` | 是 | Scratch size | — | — |
| 109 | `-1` | `static` | `(161,232,11,8)` | 是 | pxl | — | — |
| 110 | `2294` | `edit` | `(313,235,25,12)` | 是 | — | Space lev | % |
| 111 | `2303` | `static` | `(178,237,136,9)` | 是 | Space lev | — | — |
| 112 | `-1` | `static` | `(339,237,8,8)` | 是 | % | — | — |
| 113 | `2295` | `edit` | `(313,248,25,12)` | 是 | — | Missing len | pxl |
| 114 | `2264` | `button` | `(3,249,72,19)` | 是 | Ext SPM | — | — |
| 115 | `2304` | `static` | `(178,251,136,9)` | 是 | Missing len | — | — |
| 116 | `-1` | `static` | `(339,251,10,8)` | 是 | pxl | — | — |
| 117 | `2296` | `edit` | `(313,261,25,12)` | 是 | — | Search from | pxl |
| 118 | `-1` | `static` | `(339,264,10,8)` | 是 | pxl | — | — |
| 119 | `2305` | `static` | `(178,265,136,9)` | 是 | Search from | — | — |
| 120 | `2297` | `edit` | `(313,274,25,12)` | 是 | — | Search len | pxl |
| 121 | `2306` | `static` | `(178,277,136,9)` | 是 | Search len | — | — |
| 122 | `-1` | `static` | `(339,277,10,8)` | 是 | pxl | — | — |
| 123 | `-1` | `static` | `(4,279,165,11)` | 是 | LEAD XY - II  Tolerance | — | — |
| 124 | `2123` | `checkbox` | `(6,281,16,8)` | 是 | — | — | — |
| 125 | `1020` | `edit` | `(313,287,25,12)` | 是 | — | Connect lev | % |
| 126 | `-1` | `static` | `(339,289,8,8)` | 是 | % | — | — |
| 127 | `2307` | `static` | `(178,290,136,9)` | 是 | Connect lev | — | — |
| 128 | `2298` | `edit` | `(43,295,26,12)` | 是 | — | SR | % |
| 129 | `1028` | `edit` | `(133,295,26,12)` | 是 | — | MR | % |
| 130 | `2310` | `static` | `(96,296,35,9)` | 是 | MR | — | — |
| 131 | `-1` | `static` | `(163,296,12,9)` | 是 | % | — | — |
| 132 | `2308` | `static` | `(4,297,39,9)` | 是 | SR | — | — |
| 133 | `-1` | `static` | `(72,297,11,9)` | 是 | % | — | — |
| 134 | `1021` | `edit` | `(313,300,25,12)` | 是 | — | Calib ratio | % |
| 135 | `-1` | `static` | `(339,302,8,8)` | 是 | % | — | — |
| 136 | `-1` | `static` | `(178,304,136,9)` | 是 | Calib ratio | — | — |
| 137 | `2309` | `static` | `(3,308,39,9)` | 是 | SW | — | — |
| 138 | `-1` | `static` | `(72,308,15,9)` | 是 | mcr | — | — |
| 139 | `2311` | `static` | `(95,308,37,9)` | 是 | MW | — | — |
| 140 | `1029` | `edit` | `(134,308,26,12)` | 是 | — | MW | — |
| 141 | `1027` | `edit` | `(43,309,26,12)` | 是 | — | SW | — |
| 142 | `-1` | `static` | `(161,309,14,9)` | 是 | mcr | — | — |
| 143 | `1031` | `edit` | `(313,312,25,12)` | 是 | — | Trigger dist | pxl |
| 144 | `-1` | `static` | `(339,314,10,8)` | 是 | pxl | — | — |
| 145 | `-1` | `static` | `(178,316,136,9)` | 是 | Trigger dist | — | — |
| 146 | `1030` | `edit` | `(134,321,26,12)` | 是 | — | AverSpaRange | pxl |
| 147 | `2313` | `checkbox` | `(3,323,68,10)` | 是 | Average Space | — | — |
| 148 | `-1` | `static` | `(161,323,10,8)` | 是 | pxl | — | — |
| 149 | `2312` | `static` | `(74,324,59,8)` | 是 | AverSpaRange | — | — |
| 150 | `2504` | `button` | `(330,354,17,13)` | 是 | 1 | — | — |

#### DLG `169` — Control Tab 5: `PSRTol`

- **原始标题**：`(无标题)` | **尺寸**：`400×435 DLU` | **控件数**：总 `254` / 可见 `254` / 隐藏 `0` | 防焊检测公差主表（`SPM`/`SR`/`MR`/`Open`/`Pit`）

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `1042` | `button` | `(3,2,169,9)` | 是 | SPM | — | — |
| 2 | `3681` | `static` | `(180,3,211,10)` | 是 | PSR Mask I | — | — |
| 3 | `1131` | `checkbox` | `(182,4,21,8)` | 是 | — | — | — |
| 4 | `1073` | `edit` | `(131,12,25,12)` | 是 | — | Open | % |
| 5 | `1108` | `edit` | `(219,13,20,12)` | 是 | — | SL | % |
| 6 | `1020` | `edit` | `(290,13,34,12)` | 是 | — | SS | pxl |
| 7 | `1807` | `static` | `(3,14,46,8)` | 是 | Open | — | — |
| 8 | `1022` | `checkbox` | `(119,14,10,8)` | 是 | — | Open | — |
| 9 | `-1` | `static` | `(161,14,8,8)` | 是 | % | — | — |
| 10 | `1824` | `static` | `(183,15,33,8)` | 是 | SL | — | — |
| 11 | `-1` | `static` | `(239,15,8,8)` | 是 | % | — | — |
| 12 | `1825` | `static` | `(251,15,33,8)` | 是 | SS | — | — |
| 13 | `-1` | `static` | `(326,15,9,8)` | 是 | pxl | — | — |
| 14 | `2189` | `checkbox` | `(343,16,54,8)` | 是 | V-Average | — | — |
| 15 | `1074` | `edit` | `(131,24,25,12)` | 是 | — | Pit lev | % |
| 16 | `1109` | `edit` | `(219,25,20,12)` | 是 | — | PL | % |
| 17 | `1021` | `edit` | `(290,25,34,12)` | 是 | — | PS | pxl |
| 18 | `1808` | `static` | `(3,26,46,8)` | 是 | Pit lev | — | — |
| 19 | `1023` | `checkbox` | `(119,26,10,8)` | 是 | — | Pit lev | — |
| 20 | `-1` | `static` | `(161,26,8,8)` | 是 | % | — | — |
| 21 | `2190` | `checkbox` | `(343,26,54,8)` | 是 | H-Average | — | — |
| 22 | `1826` | `static` | `(183,27,33,8)` | 是 | PL | — | — |
| 23 | `-1` | `static` | `(239,27,8,8)` | 是 | % | — | — |
| 24 | `1827` | `static` | `(251,27,33,8)` | 是 | PS | — | — |
| 25 | `-1` | `static` | `(326,27,11,8)` | 是 | pxl | — | — |
| 26 | `2126` | `checkbox` | `(343,34,32,10)` | 是 | AMM | — | — |
| 27 | `1075` | `edit` | `(131,36,25,12)` | 是 | — | Pit size | pxl |
| 28 | `1111` | `edit` | `(219,37,20,12)` | 是 | — | DL | % |
| 29 | `1028` | `edit` | `(290,37,34,12)` | 是 | — | DS | pxl |
| 30 | `1809` | `static` | `(3,38,46,8)` | 是 | Pit size | — | — |
| 31 | `-1` | `static` | `(161,38,11,8)` | 是 | pxl | — | — |
| 32 | `1828` | `static` | `(183,39,33,8)` | 是 | DL | — | — |
| 33 | `-1` | `static` | `(239,39,8,8)` | 是 | % | — | — |
| 34 | `1829` | `static` | `(251,39,33,8)` | 是 | DS | — | — |
| 35 | `-1` | `static` | `(326,39,11,8)` | 是 | pxl | — | — |
| 36 | `3827` | `checkbox` | `(343,44,35,10)` | 是 | I-Filter | — | — |
| 37 | `1076` | `edit` | `(131,48,25,12)` | 是 | — | Discolor lev | % |
| 38 | `1040` | `edit` | `(299,49,25,12)` | 是 | — | Abs Open | GV |
| 39 | `1810` | `static` | `(3,50,46,8)` | 是 | Discolor lev | — | — |
| 40 | `1024` | `checkbox` | `(119,50,10,8)` | 是 | — | Discolor lev | — |
| 41 | `-1` | `static` | `(161,50,8,8)` | 是 | % | — | — |
| 42 | `1030` | `edit` | `(219,50,20,12)` | 是 | — | Open lev | % |
| 43 | `3682` | `static` | `(251,51,33,8)` | 是 | Abs Open | — | — |
| 44 | `-1` | `static` | `(327,51,11,8)` | 是 | GV | — | — |
| 45 | `1830` | `static` | `(183,52,33,8)` | 是 | Open lev | — | — |
| 46 | `-1` | `static` | `(239,52,8,8)` | 是 | % | — | — |
| 47 | `1077` | `edit` | `(131,60,25,12)` | 是 | — | Discolor size | pxl |
| 48 | `3683` | `static` | `(180,61,211,10)` | 是 | PSR Mask II | — | — |
| 49 | `1811` | `static` | `(3,62,46,8)` | 是 | Discolor size | — | — |
| 50 | `-1` | `static` | `(161,62,11,8)` | 是 | pxl | — | — |
| 51 | `1135` | `checkbox` | `(182,63,17,8)` | 是 | — | — | — |
| 52 | `1079` | `edit` | `(131,72,25,12)` | 是 | — | Scratch lev | % |
| 53 | `1113` | `edit` | `(219,72,20,12)` | 是 | — | SL | % |
| 54 | `1035` | `edit` | `(290,72,34,12)` | 是 | — | SS | pxl |
| 55 | `1812` | `static` | `(3,74,46,8)` | 是 | Scratch lev | — | — |
| 56 | `1025` | `checkbox` | `(119,74,10,8)` | 是 | — | Scratch lev | — |
| 57 | `-1` | `static` | `(161,74,8,8)` | 是 | % | — | — |
| 58 | `1831` | `static` | `(183,74,33,8)` | 是 | SL | — | — |
| 59 | `-1` | `static` | `(239,74,8,8)` | 是 | % | — | — |
| 60 | `1832` | `static` | `(251,74,33,8)` | 是 | SS | — | — |
| 61 | `-1` | `static` | `(326,74,11,8)` | 是 | pxl | — | — |
| 62 | `2191` | `checkbox` | `(343,75,54,8)` | 是 | V-Average | — | — |
| 63 | `1080` | `edit` | `(131,84,25,12)` | 是 | — | Scratch size | pxl |
| 64 | `1114` | `edit` | `(219,84,20,12)` | 是 | — | PL | % |
| 65 | `1036` | `edit` | `(290,84,34,12)` | 是 | — | PS | pxl |
| 66 | `2192` | `checkbox` | `(343,84,54,8)` | 是 | H-Average | — | — |
| 67 | `1813` | `static` | `(3,86,46,8)` | 是 | Scratch size | — | — |
| 68 | `-1` | `static` | `(161,86,11,8)` | 是 | pxl | — | — |
| 69 | `1833` | `static` | `(183,86,33,8)` | 是 | PL | — | — |
| 70 | `-1` | `static` | `(239,86,8,8)` | 是 | % | — | — |
| 71 | `1834` | `static` | `(251,86,33,8)` | 是 | PS | — | — |
| 72 | `-1` | `static` | `(326,86,11,8)` | 是 | pxl | — | — |
| 73 | `2127` | `checkbox` | `(343,92,32,10)` | 是 | AMM | — | — |
| 74 | `1083` | `edit` | `(131,96,25,12)` | 是 | — | Cont. lev | % |
| 75 | `1120` | `edit` | `(219,96,20,12)` | 是 | — | DL | % |
| 76 | `1038` | `edit` | `(290,96,34,12)` | 是 | — | DS | pxl |
| 77 | `1814` | `static` | `(3,98,46,8)` | 是 | Cont. lev | — | — |
| 78 | `1026` | `checkbox` | `(119,98,10,8)` | 是 | — | Cont. lev | — |
| 79 | `-1` | `static` | `(161,98,8,8)` | 是 | % | — | — |
| 80 | `1835` | `static` | `(183,98,33,8)` | 是 | DL | — | — |
| 81 | `-1` | `static` | `(239,98,8,8)` | 是 | % | — | — |
| 82 | `1836` | `static` | `(251,98,33,8)` | 是 | DS | — | — |
| 83 | `-1` | `static` | `(326,98,11,8)` | 是 | pxl | — | — |
| 84 | `3702` | `checkbox` | `(343,101,35,10)` | 是 | I-Filter | — | — |
| 85 | `1118` | `edit` | `(131,108,25,12)` | 是 | — | Shape quality | pxl |
| 86 | `1041` | `edit` | `(299,108,25,12)` | 是 | — | ABS Open | GV |
| 87 | `1037` | `edit` | `(219,109,20,12)` | 是 | — | Open lev | % |
| 88 | `1815` | `static` | `(3,110,46,8)` | 是 | Shape quality | — | — |
| 89 | `1143` | `checkbox` | `(119,110,10,8)` | 是 | — | Shape quality | — |
| 90 | `-1` | `static` | `(161,110,10,8)` | 是 | pxl | — | — |
| 91 | `1837` | `static` | `(183,110,33,8)` | 是 | Open lev | — | — |
| 92 | `3690` | `static` | `(251,110,35,8)` | 是 | ABS Open | — | — |
| 93 | `-1` | `static` | `(239,111,11,8)` | 是 | % | — | — |
| 94 | `-1` | `static` | `(326,111,11,8)` | 是 | GV | — | — |
| 95 | `2289` | `edit` | `(131,120,25,12)` | 是 | — | Shape quality II | pxl |
| 96 | `1144` | `checkbox` | `(119,122,10,8)` | 是 | — | Shape quality II | — |
| 97 | `-1` | `static` | `(161,122,10,8)` | 是 | pxl | — | — |
| 98 | `3684` | `static` | `(180,122,211,10)` | 是 | LPR | — | — |
| 99 | `1823` | `static` | `(3,123,61,8)` | 是 | Shape quality II | — | — |
| 100 | `1134` | `checkbox` | `(181,124,18,8)` | 是 | — | — | — |
| 101 | `1078` | `edit` | `(131,132,25,12)` | 是 | — | Pad open | % |
| 102 | `-1` | `static` | `(161,133,8,8)` | 是 | % | — | — |
| 103 | `1112` | `edit` | `(219,133,20,12)` | 是 | — | SL | GV |
| 104 | `1034` | `edit` | `(299,133,25,12)` | 是 | — | SS | pxl |
| 105 | `1231` | `static` | `(183,135,33,8)` | 是 | SL | — | — |
| 106 | `-1` | `static` | `(239,135,12,8)` | 是 | GV | — | — |
| 107 | `1232` | `static` | `(251,135,33,8)` | 是 | SS | — | — |
| 108 | `-1` | `static` | `(325,135,11,8)` | 是 | pxl | — | — |
| 109 | `1816` | `static` | `(3,136,46,8)` | 是 | Pad open | — | — |
| 110 | `1097` | `edit` | `(131,145,25,12)` | 是 | — | ABS open 1 | GV |
| 111 | `3685` | `static` | `(180,145,211,10)` | 是 | LEAD XY | — | — |
| 112 | `1838` | `static` | `(3,147,121,8)` | 是 | ABS open 1 | — | — |
| 113 | `-1` | `static` | `(161,147,12,8)` | 是 | GV | — | — |
| 114 | `1133` | `checkbox` | `(182,147,19,8)` | 是 | — | ABS open 1 | — |
| 115 | `1115` | `edit` | `(219,156,20,12)` | 是 | — | SR | % |
| 116 | `1116` | `edit` | `(299,156,25,12)` | 是 | — | MR | % |
| 117 | `1839` | `static` | `(3,157,121,8)` | 是 | ABS open 2 | — | — |
| 118 | `1098` | `edit` | `(131,157,25,12)` | 是 | — | ABS open 2 | GV |
| 119 | `2137` | `static` | `(183,158,33,8)` | 是 | SR | — | — |
| 120 | `-1` | `static` | `(239,158,8,8)` | 是 | % | — | — |
| 121 | `2139` | `static` | `(251,158,33,8)` | 是 | MR | — | — |
| 122 | `-1` | `static` | `(326,158,8,8)` | 是 | % | — | — |
| 123 | `-1` | `static` | `(161,159,12,8)` | 是 | GV | — | — |
| 124 | `1117` | `edit` | `(219,168,20,12)` | 是 | — | SW | — |
| 125 | `1119` | `edit` | `(299,168,25,12)` | 是 | — | MW | — |
| 126 | `2138` | `static` | `(183,170,33,8)` | 是 | SW | — | — |
| 127 | `-1` | `static` | `(239,170,11,8)` | 是 | mcr | — | — |
| 128 | `2140` | `static` | `(251,170,33,8)` | 是 | MW | — | — |
| 129 | `-1` | `static` | `(326,170,13,8)` | 是 | mcr | — | — |
| 130 | `2187` | `checkbox` | `(3,171,68,8)` | 是 | SPM V-Average | — | — |
| 131 | `2188` | `checkbox` | `(78,172,68,8)` | 是 | SPM H-Average | — | — |
| 132 | `1122` | `edit` | `(299,180,25,12)` | 是 | — | AveSpaRange | pxl |
| 133 | `2123` | `checkbox` | `(182,181,74,10)` | 是 | Average Space | — | — |
| 134 | `1712` | `button` | `(3,182,169,9)` | 是 | SPM - Critcal area | — | — |
| 135 | `2171` | `static` | `(248,182,47,8)` | 是 | AveSpaRange | — | — |
| 136 | `-1` | `static` | `(325,182,10,8)` | 是 | pxl | — | — |
| 137 | `1081` | `edit` | `(131,192,25,12)` | 是 | — | Pit lev | % |
| 138 | `3686` | `static` | `(180,193,211,10)` | 是 | Pattern | — | — |
| 139 | `1817` | `static` | `(4,194,56,8)` | 是 | Pit lev | — | — |
| 140 | `1029` | `checkbox` | `(119,194,10,8)` | 是 | — | Pit lev | — |
| 141 | `-1` | `static` | `(161,194,8,8)` | 是 | % | — | — |
| 142 | `1127` | `checkbox` | `(182,194,16,8)` | 是 | — | — | — |
| 143 | `1094` | `edit` | `(299,203,25,12)` | 是 | — | OLv | % |
| 144 | `1082` | `edit` | `(131,204,25,12)` | 是 | — | Pit size | pxl |
| 145 | `-1` | `static` | `(161,205,11,8)` | 是 | pxl | — | — |
| 146 | `-1` | `static` | `(325,205,8,8)` | 是 | % | — | — |
| 147 | `1818` | `static` | `(4,206,61,8)` | 是 | Pit size | — | — |
| 148 | `1842` | `static` | `(183,206,101,8)` | 是 | OLv | — | — |
| 149 | `1088` | `edit` | `(299,215,25,12)` | 是 | — | OLn | pxl |
| 150 | `1084` | `edit` | `(131,216,25,12)` | 是 | — | Discolor lev | % |
| 151 | `1843` | `static` | `(183,217,100,8)` | 是 | OLn | — | — |
| 152 | `-1` | `static` | `(325,217,9,8)` | 是 | pxl | — | — |
| 153 | `1819` | `static` | `(4,218,46,8)` | 是 | Discolor lev | — | — |
| 154 | `1031` | `checkbox` | `(119,218,10,8)` | 是 | — | Discolor lev | — |
| 155 | `-1` | `static` | `(161,218,8,8)` | 是 | % | — | — |
| 156 | `1092` | `edit` | `(299,227,25,12)` | 是 | — | SLv | % |
| 157 | `1085` | `edit` | `(131,228,25,12)` | 是 | — | Discolor size | pxl |
| 158 | `-1` | `static` | `(161,228,11,8)` | 是 | pxl | — | — |
| 159 | `1844` | `static` | `(183,229,98,8)` | 是 | SLv | — | — |
| 160 | `-1` | `static` | `(325,229,8,8)` | 是 | % | — | — |
| 161 | `1820` | `static` | `(4,230,44,8)` | 是 | Discolor size | — | — |
| 162 | `1089` | `edit` | `(299,239,25,12)` | 是 | — | SLn | pxl |
| 163 | `1086` | `edit` | `(131,240,25,12)` | 是 | — | — | % |
| 164 | `1845` | `static` | `(183,241,100,8)` | 是 | SLn | — | — |
| 165 | `-1` | `static` | `(325,241,9,8)` | 是 | pxl | — | — |
| 166 | `1821` | `static` | `(4,242,38,8)` | 是 | Scratch lev | — | — |
| 167 | `1032` | `checkbox` | `(119,242,10,8)` | 是 | — | Scratch lev | — |
| 168 | `-1` | `static` | `(161,242,8,8)` | 是 | % | — | — |
| 169 | `1090` | `edit` | `(299,251,25,12)` | 是 | — | MLv | % |
| 170 | `1087` | `edit` | `(131,252,25,12)` | 是 | — | — | pxl |
| 171 | `-1` | `static` | `(161,252,11,8)` | 是 | pxl | — | — |
| 172 | `1822` | `static` | `(4,254,41,8)` | 是 | Scratch size | — | — |
| 173 | `1846` | `static` | `(183,254,97,8)` | 是 | MLv | — | — |
| 174 | `-1` | `static` | `(324,254,8,8)` | 是 | % | — | — |
| 175 | `1093` | `edit` | `(299,263,25,12)` | 是 | — | MLn | pxl |
| 176 | `3677` | `static` | `(2,264,169,10)` | 是 | PSR Pattern Mask | — | — |
| 177 | `1132` | `checkbox` | `(4,266,18,8)` | 是 | — | — | — |
| 178 | `1847` | `static` | `(183,266,98,8)` | 是 | MLn | — | — |
| 179 | `-1` | `static` | `(325,266,9,8)` | 是 | pxl | — | — |
| 180 | `1110` | `edit` | `(47,275,25,12)` | 是 | — | SL | GV |
| 181 | `1027` | `edit` | `(130,275,25,12)` | 是 | — | SS | pxl |
| 182 | `1091` | `edit` | `(299,275,25,12)` | 是 | — | ULv | % |
| 183 | `-1` | `static` | `(161,276,11,8)` | 是 | pxl | — | — |
| 184 | `1229` | `static` | `(5,277,40,8)` | 是 | SL | — | — |
| 185 | `-1` | `static` | `(74,277,12,8)` | 是 | GV | — | — |
| 186 | `1230` | `static` | `(95,277,33,8)` | 是 | SS | — | — |
| 187 | `1848` | `static` | `(183,278,98,8)` | 是 | ULv | — | — |
| 188 | `-1` | `static` | `(325,278,8,8)` | 是 | % | — | — |
| 189 | `1121` | `edit` | `(92,287,29,12)` | 是 | — | Scratch mark size | — |
| 190 | `1095` | `edit` | `(299,287,25,12)` | 是 | — | ULn | pxl |
| 191 | `1233` | `static` | `(4,289,84,8)` | 是 | Scratch mark size | — | — |
| 192 | `1849` | `static` | `(183,289,101,8)` | 是 | ULn | — | — |
| 193 | `-1` | `static` | `(325,289,9,8)` | 是 | pxl | — | — |
| 194 | `1033` | `checkbox` | `(180,299,128,10)` | 是 | Connection inspection only | — | — |
| 195 | `3676` | `static` | `(3,300,169,10)` | 是 | PSR Pattern Mask II | — | — |
| 196 | `1137` | `checkbox` | `(5,302,22,8)` | 是 | — | — | — |
| 197 | `1182` | `checkbox` | `(180,308,114,10)` | 是 | Thin check only | — | — |
| 198 | `1123` | `edit` | `(47,311,25,12)` | 是 | — | SL | GV |
| 199 | `1039` | `edit` | `(130,311,25,12)` | 是 | — | SS | pxl |
| 200 | `-1` | `static` | `(161,312,11,8)` | 是 | pxl | — | — |
| 201 | `-1` | `static` | `(73,313,12,8)` | 是 | GV | — | — |
| 202 | `1234` | `static` | `(5,314,41,8)` | 是 | SL | — | — |
| 203 | `1235` | `static` | `(93,314,32,8)` | 是 | SS | — | — |
| 204 | `2159` | `button` | `(346,317,51,19)` | 是 | Ext. surface | — | — |
| 205 | `3680` | `static` | `(181,319,162,10)` | 是 | SR Edge Insp | — | — |
| 206 | `2271` | `checkbox` | `(183,321,22,8)` | 是 | — | — | — |
| 207 | `1124` | `edit` | `(91,325,29,12)` | 是 | — | Scratch mark size | — |
| 208 | `1236` | `static` | `(5,327,82,8)` | 是 | Scratch mark size | — | — |
| 209 | `2266` | `edit` | `(299,330,25,12)` | 是 | — | SR Violation Value | pxl |
| 210 | `-1` | `static` | `(324,332,10,8)` | 是 | pxl | — | — |
| 211 | `2265` | `static` | `(180,333,115,8)` | 是 | SR Violation Value | — | — |
| 212 | `2162` | `button` | `(346,336,51,19)` | 是 | Ext. PM | — | — |
| 213 | `3678` | `static` | `(3,340,169,10)` | 是 | Slot | — | — |
| 214 | `2128` | `checkbox` | `(5,342,22,8)` | 是 | — | — | — |
| 215 | `3688` | `static` | `(180,345,162,10)` | 是 | Punch1 | — | — |
| 216 | `2124` | `checkbox` | `(182,347,21,8)` | 是 | — | — | — |
| 217 | `2206` | `edit` | `(48,351,26,12)` | 是 | — | OL | % |
| 218 | `1150` | `edit` | `(125,351,26,12)` | 是 | — | Slot shift | — |
| 219 | `1906` | `static` | `(6,353,37,8)` | 是 | OL | — | — |
| 220 | `1402` | `static` | `(75,353,9,8)` | 是 | % | — | — |
| 221 | `1908` | `static` | `(87,353,37,8)` | 是 | Slot shift | — | — |
| 222 | `1403` | `static` | `(153,353,13,8)` | 是 | mcr | — | — |
| 223 | `2160` | `button` | `(346,355,51,19)` | 是 | PSR Alignment | — | — |
| 224 | `2863` | `edit` | `(212,356,25,12)` | 是 | — | Min | pxl |
| 225 | `2864` | `edit` | `(299,356,25,12)` | 是 | — | Max | pxl |
| 226 | `-1` | `static` | `(239,358,10,8)` | 是 | pxl | — | — |
| 227 | `-1` | `static` | `(325,358,10,8)` | 是 | pxl | — | — |
| 228 | `2867` | `static` | `(183,359,18,8)` | 是 | Min | — | — |
| 229 | `3692` | `static` | `(279,359,14,8)` | 是 | Max | — | — |
| 230 | `1149` | `edit` | `(48,364,26,12)` | 是 | — | StandardGV | GV |
| 231 | `2613` | `edit` | `(125,364,26,12)` | 是 | — | DDS | Pxl |
| 232 | `1907` | `static` | `(6,365,42,8)` | 是 | StandardGV | — | — |
| 233 | `-1` | `static` | `(75,365,12,8)` | 是 | GV | — | — |
| 234 | `3679` | `static` | `(88,365,32,8)` | 是 | DDS | — | — |
| 235 | `1404` | `static` | `(154,366,15,8)` | 是 | Pxl | — | — |
| 236 | `3689` | `static` | `(181,373,162,10)` | 是 | Punch2 | — | — |
| 237 | `2125` | `checkbox` | `(182,374,21,8)` | 是 | — | Tip Cutting | — |
| 238 | `2161` | `button` | `(346,374,51,19)` | 是 | Via Hole | — | — |
| 239 | `3687` | `static` | `(5,379,167,9)` | 是 | Tip Cutting | — | — |
| 240 | `2865` | `edit` | `(212,384,25,12)` | 是 | — | Min | pxl |
| 241 | `2866` | `edit` | `(299,384,25,12)` | 是 | — | Max | pxl |
| 242 | `-1` | `static` | `(240,386,10,8)` | 是 | pxl | — | — |
| 243 | `-1` | `static` | `(325,386,10,8)` | 是 | pxl | — | — |
| 244 | `3693` | `static` | `(183,388,12,8)` | 是 | Min | — | — |
| 245 | `3694` | `static` | `(279,388,14,8)` | 是 | Max | — | — |
| 246 | `1096` | `edit` | `(135,389,26,12)` | 是 | — | Tip Cutting Different | pxl |
| 247 | `1784` | `static` | `(5,390,110,8)` | 是 | Tip Cutting Different | — | — |
| 248 | `-1` | `static` | `(162,390,11,8)` | 是 | pxl | — | — |
| 249 | `2163` | `button` | `(346,393,51,19)` | 是 | Bump SPM | — | — |
| 250 | `3691` | `static` | `(5,402,89,8)` | 是 | Absolute Diff | — | — |
| 251 | `2615` | `edit` | `(135,402,26,12)` | 是 | — | Absolute Diff | pxl |
| 252 | `-1` | `static` | `(162,404,11,8)` | 是 | pxl | — | — |
| 253 | `2373` | `button` | `(0,418,17,13)` | 是 | 1 | — | — |
| 254 | `2374` | `button` | `(17,418,17,13)` | 是 | 2 | — | — |

#### DLG `164` — Control Tab 6: `PSRPrm`

- **原始标题**：`(无标题)` | **尺寸**：`399×432 DLU` | **控件数**：总 `187` / 可见 `184` / 隐藏 `3` | 防焊检测参数主表（`Tip Cutting`/`Shrinkage`/`Width·Space`）

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `2205` | `button` | `(2,3,169,10)` | 是 | Warpage Correction | — | — |
| 2 | `-1` | `static` | `(175,3,168,11)` | 是 | LEAD XY | — | — |
| 3 | `1077` | `edit` | `(318,15,20,12)` | 是 | — | Shrinkage | % |
| 4 | `1094` | `edit` | `(139,17,20,12)` | 是 | — | Trigger dist | pxl |
| 5 | `1917` | `static` | `(175,17,141,8)` | 是 | Shrinkage | — | — |
| 6 | `-1` | `static` | `(338,17,8,8)` | 是 | % | — | — |
| 7 | `1903` | `static` | `(3,19,134,8)` | 是 | Trigger dist | — | — |
| 8 | `-1` | `static` | `(161,19,10,8)` | 是 | pxl | — | — |
| 9 | `1078` | `edit` | `(318,27,20,12)` | 是 | — | Inspection area | % |
| 10 | `1099` | `edit` | `(139,29,20,12)` | 是 | — | Strip level Trigger dist | pxl |
| 11 | `1918` | `static` | `(175,29,141,8)` | 是 | Inspection area | — | — |
| 12 | `-1` | `static` | `(338,29,8,8)` | 是 | % | — | — |
| 13 | `1933` | `static` | `(3,31,134,8)` | 是 | Strip level Trigger dist | — | — |
| 14 | `-1` | `static` | `(161,31,10,8)` | 是 | pxl | — | — |
| 15 | `1079` | `edit` | `(318,39,20,12)` | 是 | — | Width lev | % |
| 16 | `1095` | `edit` | `(139,41,20,12)` | 是 | — | Inner stretching | pxl |
| 17 | `1919` | `static` | `(175,41,141,8)` | 是 | Width lev | — | — |
| 18 | `-1` | `static` | `(338,41,8,8)` | 是 | % | — | — |
| 19 | `1904` | `static` | `(3,43,134,8)` | 是 | Inner stretching | — | — |
| 20 | `-1` | `static` | `(161,43,10,8)` | 是 | pxl | — | — |
| 21 | `1080` | `edit` | `(318,51,20,12)` | 是 | — | Space lev | % |
| 22 | `1096` | `edit` | `(139,53,20,12)` | 是 | — | Outer stretching | pxl |
| 23 | `1920` | `static` | `(175,53,141,8)` | 是 | Space lev | — | — |
| 24 | `-1` | `static` | `(338,53,8,8)` | 是 | % | — | — |
| 25 | `1905` | `static` | `(3,55,134,8)` | 是 | Outer stretching | — | — |
| 26 | `-1` | `static` | `(161,55,10,8)` | 是 | pxl | — | — |
| 27 | `1081` | `edit` | `(318,63,20,12)` | 是 | — | Missing len | pxl |
| 28 | `-1` | `static` | `(3,65,168,11)` | 是 | SPM | — | — |
| 29 | `1921` | `static` | `(175,65,141,8)` | 是 | Missing len | — | — |
| 30 | `-1` | `static` | `(338,65,11,8)` | 是 | pxl | — | — |
| 31 | `1082` | `edit` | `(318,75,20,12)` | 是 | — | Search from | pxl |
| 32 | `1922` | `static` | `(175,77,141,8)` | 是 | Search from | — | — |
| 33 | `-1` | `static` | `(338,77,11,8)` | 是 | pxl | — | — |
| 34 | `1068` | `edit` | `(139,79,20,12)` | 是 | — | Avg. denoising | % |
| 35 | `1906` | `static` | `(3,81,134,8)` | 是 | Avg. denoising | — | — |
| 36 | `-1` | `static` | `(161,81,8,8)` | 是 | % | — | — |
| 37 | `1083` | `edit` | `(318,87,20,12)` | 是 | — | Search len | pxl |
| 38 | `1923` | `static` | `(175,89,141,8)` | 是 | Search len | — | — |
| 39 | `-1` | `static` | `(338,89,11,8)` | 是 | pxl | — | — |
| 40 | `1069` | `edit` | `(139,91,20,12)` | 否 | — | Pit level offset ; 隐藏 | — |
| 41 | `1907` | `static` | `(3,93,134,8)` | 否 | Pit level offset | 隐藏 | — |
| 42 | `-1` | `static` | `(161,93,8,8)` | 否 | % | 隐藏 | — |
| 43 | `1089` | `edit` | `(318,99,20,12)` | 是 | — | Connect lev | % |
| 44 | `1924` | `static` | `(175,101,141,8)` | 是 | Connect lev | — | — |
| 45 | `-1` | `static` | `(338,101,8,8)` | 是 | % | — | — |
| 46 | `1070` | `edit` | `(139,103,20,12)` | 是 | — | Trigger dist | pxl |
| 47 | `1908` | `static` | `(3,105,134,8)` | 是 | Trigger dist | — | — |
| 48 | `-1` | `static` | `(161,105,11,8)` | 是 | pxl | — | — |
| 49 | `1098` | `edit` | `(318,111,20,12)` | 是 | — | Calib ratio | % |
| 50 | `1932` | `static` | `(175,113,141,8)` | 是 | Calib ratio | — | — |
| 51 | `-1` | `static` | `(338,113,8,8)` | 是 | % | — | — |
| 52 | `1071` | `edit` | `(139,115,20,12)` | 是 | — | Inner stretching | pxl |
| 53 | `1909` | `static` | `(3,117,134,8)` | 是 | Inner stretching | — | — |
| 54 | `-1` | `static` | `(161,117,14,8)` | 是 | pxl | — | — |
| 55 | `1101` | `edit` | `(318,123,20,12)` | 是 | — | Trigger dist | pxl |
| 56 | `1936` | `static` | `(175,125,141,8)` | 是 | Trigger dist | — | — |
| 57 | `-1` | `static` | `(338,125,10,8)` | 是 | pxl | — | — |
| 58 | `1072` | `edit` | `(139,127,20,12)` | 是 | — | Outer stretching | pxl |
| 59 | `1910` | `static` | `(3,129,134,8)` | 是 | Outer stretching | — | — |
| 60 | `-1` | `static` | `(161,129,14,8)` | 是 | pxl | — | — |
| 61 | `-1` | `static` | `(175,137,168,11)` | 是 | Tip cutting | — | — |
| 62 | `1073` | `edit` | `(139,139,20,12)` | 是 | — | Insp. stretching | pxl |
| 63 | `1911` | `static` | `(3,141,134,8)` | 是 | Insp. stretching | — | — |
| 64 | `-1` | `static` | `(161,141,14,8)` | 是 | pxl | — | — |
| 65 | `1104` | `checkbox` | `(175,149,99,8)` | 是 | Enable Tip Cutting | — | — |
| 66 | `1084` | `edit` | `(139,151,20,12)` | 是 | — | Quality search lev | % |
| 67 | `1912` | `static` | `(2,153,134,8)` | 是 | Quality search lev | — | — |
| 68 | `-1` | `static` | `(161,153,8,8)` | 是 | % | — | — |
| 69 | `1105` | `edit` | `(318,156,20,12)` | 是 | — | Tip cut offset | pxl |
| 70 | `1927` | `static` | `(175,158,141,8)` | 是 | Tip cut offset | — | — |
| 71 | `-1` | `static` | `(338,158,11,8)` | 是 | pxl | — | — |
| 72 | `1086` | `edit` | `(139,163,20,12)` | 是 | — | Quality stretching | pxl |
| 73 | `1913` | `static` | `(2,165,134,8)` | 是 | Quality stretching | — | — |
| 74 | `-1` | `static` | `(161,165,10,8)` | 是 | pxl | — | — |
| 75 | `1066` | `edit` | `(318,168,20,12)` | 是 | — | Search ratio | % |
| 76 | `1928` | `static` | `(175,170,141,8)` | 是 | Search ratio | — | — |
| 77 | `-1` | `static` | `(338,170,8,8)` | 是 | % | — | — |
| 78 | `2288` | `edit` | `(139,176,20,12)` | 是 | — | Quality stretching II | pxl |
| 79 | `1935` | `static` | `(2,178,134,8)` | 是 | Quality stretching II | — | — |
| 80 | `-1` | `static` | `(161,178,10,8)` | 是 | pxl | — | — |
| 81 | `1085` | `edit` | `(318,180,20,12)` | 是 | — | Search from | pxl |
| 82 | `1929` | `static` | `(175,182,141,8)` | 是 | Search from | — | — |
| 83 | `-1` | `static` | `(338,182,11,8)` | 是 | pxl | — | — |
| 84 | `1097` | `edit` | `(139,188,20,12)` | 是 | — | By fence | pxl |
| 85 | `1931` | `static` | `(2,190,80,8)` | 是 | Etching factor allowance | — | — |
| 86 | `2123` | `checkbox` | `(93,190,42,8)` | 是 | By fence | — | — |
| 87 | `-1` | `static` | `(161,190,10,8)` | 是 | pxl | — | — |
| 88 | `1016` | `edit` | `(318,192,20,12)` | 是 | — | Search len | pxl |
| 89 | `1930` | `static` | `(175,194,141,8)` | 是 | Search len | — | — |
| 90 | `-1` | `static` | `(338,194,11,8)` | 是 | pxl | — | — |
| 91 | `-1` | `static` | `(3,202,168,11)` | 是 | SPM - Critical area | — | — |
| 92 | `-1` | `static` | `(175,206,168,11)` | 是 | Pattern | — | — |
| 93 | `1074` | `edit` | `(139,214,20,12)` | 是 | — | Insp. stretching | pxl |
| 94 | `1914` | `static` | `(4,216,134,8)` | 是 | Insp. stretching | — | — |
| 95 | `-1` | `static` | `(161,216,14,8)` | 是 | pxl | — | — |
| 96 | `1059` | `edit` | `(291,217,20,12)` | 是 | — | B. ptn search lev | % |
| 97 | `2630` | `static` | `(175,219,113,8)` | 是 | B. ptn search lev | — | — |
| 98 | `-1` | `static` | `(314,219,8,8)` | 是 | % | — | — |
| 99 | `-1` | `static` | `(3,226,168,11)` | 是 | LPR | — | — |
| 100 | `1060` | `edit` | `(291,229,20,12)` | 是 | — | D. ptn search lev | % |
| 101 | `2632` | `static` | `(175,231,113,8)` | 是 | D. ptn search lev | — | — |
| 102 | `-1` | `static` | `(314,231,8,8)` | 是 | % | — | — |
| 103 | `1075` | `edit` | `(92,238,25,12)` | 是 | — | Trigger # | pxl |
| 104 | `1022` | `checkbox` | `(139,239,26,10)` | 是 | Dark | — | — |
| 105 | `1915` | `static` | `(3,240,87,8)` | 是 | Trigger # | — | — |
| 106 | `-1` | `static` | `(119,240,14,8)` | 是 | pxl | — | — |
| 107 | `1087` | `edit` | `(291,241,20,12)` | 是 | — | Search len | pxl |
| 108 | `2634` | `static` | `(175,243,112,8)` | 是 | Search len | — | — |
| 109 | `-1` | `static` | `(314,243,13,8)` | 是 | pxl | — | — |
| 110 | `-1` | `static` | `(3,251,168,11)` | 是 | PSR ptn mask | — | — |
| 111 | `1088` | `edit` | `(291,255,20,12)` | 是 | — | Search from | pxl |
| 112 | `-1` | `static` | `(314,256,11,8)` | 是 | pxl | — | — |
| 113 | `2631` | `static` | `(175,257,112,8)` | 是 | Search from | — | — |
| 114 | `1076` | `edit` | `(92,263,25,12)` | 是 | — | Trigger # | pxl |
| 115 | `1023` | `checkbox` | `(139,264,26,10)` | 是 | Dark | — | — |
| 116 | `1916` | `static` | `(3,265,87,8)` | 是 | Trigger # | — | — |
| 117 | `-1` | `static` | `(119,265,14,8)` | 是 | pxl | — | — |
| 118 | `1092` | `edit` | `(291,267,20,12)` | 是 | — | Teach search len | pxl |
| 119 | `-1` | `static` | `(314,268,11,8)` | 是 | pxl | — | — |
| 120 | `2633` | `static` | `(175,269,113,8)` | 是 | Teach search len | — | — |
| 121 | `2338` | `button` | `(347,275,52,19)` | 是 | Ext. TipCutting | — | — |
| 122 | `-1` | `static` | `(3,277,168,11)` | 是 | PSR ptn mask II | — | — |
| 123 | `1093` | `edit` | `(291,279,20,12)` | 是 | — | Trigger dist | pxl |
| 124 | `-1` | `static` | `(314,280,11,8)` | 是 | pxl | — | — |
| 125 | `2635` | `static` | `(175,281,112,8)` | 是 | Trigger dist | — | — |
| 126 | `1100` | `edit` | `(92,290,25,12)` | 是 | — | Trigger # | pxl |
| 127 | `1934` | `static` | `(3,291,87,8)` | 是 | Trigger # | — | — |
| 128 | `1026` | `checkbox` | `(139,291,26,10)` | 是 | Dark | — | — |
| 129 | `-1` | `static` | `(119,292,14,8)` | 是 | pxl | — | — |
| 130 | `-1` | `static` | `(175,292,163,11)` | 是 | Slot | — | — |
| 131 | `1042` | `button` | `(347,295,52,19)` | 是 | SR alignment | — | — |
| 132 | `-1` | `static` | `(3,303,168,11)` | 是 | PSR Mask | — | — |
| 133 | `1132` | `edit` | `(299,303,25,12)` | 是 | — | Pad search level | % |
| 134 | `2019` | `static` | `(175,304,119,8)` | 是 | Pad search level | — | — |
| 135 | `-1` | `static` | `(333,307,11,8)` | 是 | % | — | — |
| 136 | `1090` | `edit` | `(92,315,25,12)` | 是 | — | Trigger # | pxl |
| 137 | `1133` | `edit` | `(299,315,25,12)` | 是 | — | Slot search level | % |
| 138 | `1043` | `button` | `(347,315,52,19)` | 是 | Ext. surface | — | — |
| 139 | `1024` | `checkbox` | `(140,316,27,10)` | 是 | Dark | — | — |
| 140 | `2024` | `static` | `(175,316,119,8)` | 是 | Slot search level | — | — |
| 141 | `1925` | `static` | `(3,317,87,8)` | 是 | Trigger # | — | — |
| 142 | `-1` | `static` | `(118,317,11,8)` | 是 | pxl | — | — |
| 143 | `-1` | `static` | `(334,318,11,8)` | 是 | % | — | — |
| 144 | `2020` | `static` | `(175,327,119,8)` | 是 | Seg width | — | — |
| 145 | `2207` | `edit` | `(299,327,25,12)` | 是 | — | Seg width | pxl |
| 146 | `-1` | `static` | `(3,328,168,11)` | 是 | PSR Mask II | — | — |
| 147 | `-1` | `static` | `(333,329,11,8)` | 是 | pxl | — | — |
| 148 | `2355` | `button` | `(347,335,52,19)` | 是 | Ext. PM | — | — |
| 149 | `2022` | `static` | `(175,339,119,8)` | 是 | Seg thickness | — | — |
| 150 | `2208` | `edit` | `(299,339,25,12)` | 是 | — | Seg thickness | pxl |
| 151 | `1091` | `edit` | `(92,340,25,12)` | 是 | — | Trigger # | pxl |
| 152 | `1025` | `checkbox` | `(140,341,26,10)` | 是 | Dark | — | — |
| 153 | `-1` | `static` | `(333,341,11,8)` | 是 | pxl | — | — |
| 154 | `1926` | `static` | `(3,342,87,8)` | 是 | Trigger # | — | — |
| 155 | `-1` | `static` | `(118,342,11,8)` | 是 | pxl | — | — |
| 156 | `2021` | `static` | `(175,351,119,8)` | 是 | Edge offset | — | — |
| 157 | `1134` | `edit` | `(299,351,25,12)` | 是 | — | Edge offset | pxl |
| 158 | `-1` | `static` | `(3,353,168,11)` | 是 | Punch I | — | — |
| 159 | `-1` | `static` | `(333,353,11,8)` | 是 | pxl | — | — |
| 160 | `2171` | `button` | `(347,355,52,19)` | 是 | Laser Via Hole | — | — |
| 161 | `2023` | `static` | `(175,363,119,8)` | 是 | Background GV | — | — |
| 162 | `1135` | `edit` | `(299,363,25,12)` | 是 | — | Background GV | pxl |
| 163 | `3721` | `edit` | `(37,365,25,12)` | 是 | — | F Search | % |
| 164 | `3722` | `edit` | `(134,365,25,12)` | 是 | — | B Search | % |
| 165 | `-1` | `static` | `(333,365,11,8)` | 是 | pxl | — | — |
| 166 | `-1` | `static` | `(4,368,30,8)` | 是 | F Search | — | — |
| 167 | `-1` | `static` | `(97,368,31,8)` | 是 | B Search | — | — |
| 168 | `-1` | `static` | `(65,369,8,8)` | 是 | % | — | — |
| 169 | `-1` | `static` | `(161,369,8,8)` | 是 | % | — | — |
| 170 | `-1` | `static` | `(175,375,168,11)` | 是 | SR Edge Insp | — | — |
| 171 | `2172` | `button` | `(347,375,52,19)` | 是 | Via Hole | — | — |
| 172 | `-1` | `static` | `(3,378,168,11)` | 是 | Punch II | — | — |
| 173 | `2272` | `edit` | `(302,387,25,12)` | 是 | — | Search Level | % |
| 174 | `-1` | `static` | `(175,389,65,8)` | 是 | Search Level | — | — |
| 175 | `3723` | `edit` | `(37,390,25,12)` | 是 | — | F Search | % |
| 176 | `3724` | `edit` | `(135,390,25,12)` | 是 | — | B Search | % |
| 177 | `-1` | `static` | `(335,390,11,8)` | 是 | % | — | — |
| 178 | `-1` | `static` | `(5,392,30,8)` | 是 | F Search | — | — |
| 179 | `-1` | `static` | `(99,392,31,8)` | 是 | B Search | — | — |
| 180 | `-1` | `static` | `(67,393,8,8)` | 是 | % | — | — |
| 181 | `-1` | `static` | `(163,393,8,8)` | 是 | % | — | — |
| 182 | `1044` | `button` | `(347,394,52,19)` | 是 | Bump SPM | — | — |
| 183 | `2273` | `edit` | `(302,399,25,12)` | 是 | — | Search Length | pxl |
| 184 | `-1` | `static` | `(175,400,104,9)` | 是 | Search Length | — | — |
| 185 | `-1` | `static` | `(333,401,11,8)` | 是 | pxl | — | — |
| 186 | `2373` | `button` | `(0,418,17,13)` | 是 | 1 | — | — |
| 187 | `2374` | `button` | `(17,418,17,13)` | 是 | 2 | — | — |

#### DLG `377` — Control Tab 7: `ReInspExt`

- **原始标题**：`(无标题)` | **尺寸**：`363×466 DLU` | **控件数**：总 `316` / 可见 `316` / 隐藏 `0` | 复检扩展围栏公差（`Fence mask - Ext1..Ext12`）

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `3309` | `static` | `(8,0,161,13)` | 是 | Fence mask - Ext1 | — | — |
| 2 | `3328` | `static` | `(176,0,161,13)` | 是 | Fence mask - Ext7 | — | — |
| 3 | `3308` | `checkbox` | `(11,1,8,11)` | 是 | — | — | — |
| 4 | `3353` | `checkbox` | `(179,1,8,11)` | 是 | — | Fence mask - Ext1 | — |
| 5 | `3253` | `edit` | `(209,13,30,13)` | 是 | — | BPL | % |
| 6 | `3277` | `edit` | `(294,13,30,13)` | 是 | — | BPS | pxl |
| 7 | `3183` | `edit` | `(40,14,30,13)` | 是 | — | BPL | % |
| 8 | `3189` | `edit` | `(126,14,30,13)` | 是 | — | BPS | pxl |
| 9 | `3172` | `static` | `(7,16,30,9)` | 是 | BPL | — | — |
| 10 | `3176` | `static` | `(73,16,13,9)` | 是 | % | — | — |
| 11 | `3310` | `static` | `(90,16,30,9)` | 是 | BPS | — | — |
| 12 | `3190` | `static` | `(158,16,9,9)` | 是 | pxl | — | — |
| 13 | `3198` | `static` | `(175,16,30,9)` | 是 | BPL | — | — |
| 14 | `3247` | `static` | `(241,16,11,9)` | 是 | % | — | — |
| 15 | `3443` | `static` | `(257,16,30,9)` | 是 | BPS | — | — |
| 16 | `3369` | `static` | `(326,16,11,9)` | 是 | pxl | — | — |
| 17 | `3264` | `edit` | `(209,26,30,13)` | 是 | — | PL | % |
| 18 | `3278` | `edit` | `(294,26,30,13)` | 是 | — | PS | pxl |
| 19 | `3182` | `edit` | `(40,27,30,13)` | 是 | — | PL | % |
| 20 | `3188` | `edit` | `(126,27,30,13)` | 是 | — | PS | pxl |
| 21 | `3173` | `static` | `(7,29,30,9)` | 是 | PL | — | — |
| 22 | `3177` | `static` | `(73,29,11,9)` | 是 | % | — | — |
| 23 | `3311` | `static` | `(90,29,30,9)` | 是 | PS | — | — |
| 24 | `3191` | `static` | `(158,29,11,9)` | 是 | pxl | — | — |
| 25 | `3205` | `static` | `(175,29,30,9)` | 是 | PL | — | — |
| 26 | `3442` | `static` | `(241,29,11,9)` | 是 | % | — | — |
| 27 | `3444` | `static` | `(257,29,30,9)` | 是 | PS | — | — |
| 28 | `3378` | `static` | `(326,29,11,9)` | 是 | pxl | — | — |
| 29 | `3275` | `edit` | `(209,39,30,13)` | 是 | — | DL | % |
| 30 | `3279` | `edit` | `(294,39,30,13)` | 是 | — | DS | pxl |
| 31 | `3181` | `edit` | `(40,40,30,13)` | 是 | — | DL | % |
| 32 | `3187` | `edit` | `(126,40,30,13)` | 是 | — | DS | pxl |
| 33 | `3174` | `static` | `(7,42,30,9)` | 是 | DL | — | — |
| 34 | `3178` | `static` | `(73,42,11,9)` | 是 | % | — | — |
| 35 | `3312` | `static` | `(90,42,30,9)` | 是 | DS | — | — |
| 36 | `3192` | `static` | `(158,42,11,9)` | 是 | pxl | — | — |
| 37 | `3220` | `static` | `(175,42,30,9)` | 是 | DL | — | — |
| 38 | `3426` | `static` | `(241,42,11,9)` | 是 | % | — | — |
| 39 | `3445` | `static` | `(257,42,30,9)` | 是 | DS | — | — |
| 40 | `3387` | `static` | `(326,42,11,9)` | 是 | pxl | — | — |
| 41 | `3276` | `edit` | `(209,52,30,13)` | 是 | — | OL | % |
| 42 | `3180` | `edit` | `(40,53,30,13)` | 是 | — | OL | % |
| 43 | `3184` | `checkbox` | `(88,54,36,11)` | 是 | AbsGV | — | — |
| 44 | `3307` | `checkbox` | `(259,54,36,11)` | 是 | AbsGV | — | — |
| 45 | `3400` | `checkbox` | `(308,54,22,11)` | 是 | RS | — | — |
| 46 | `3175` | `static` | `(7,55,30,9)` | 是 | OL | — | — |
| 47 | `3179` | `static` | `(73,55,11,9)` | 是 | % | — | — |
| 48 | `3186` | `checkbox` | `(132,55,22,11)` | 是 | RS | — | — |
| 49 | `3227` | `static` | `(175,55,30,9)` | 是 | OL | — | — |
| 50 | `3429` | `static` | `(241,55,11,9)` | 是 | % | — | — |
| 51 | `3185` | `checkbox` | `(88,64,32,11)` | 是 | AMM | — | — |
| 52 | `3401` | `checkbox` | `(259,64,32,11)` | 是 | AMM | — | — |
| 53 | `3314` | `static` | `(8,76,161,13)` | 是 | Fence mask - Ext2 | — | — |
| 54 | `3313` | `checkbox` | `(11,77,8,11)` | 是 | — | — | — |
| 55 | `3329` | `static` | `(174,77,161,13)` | 是 | Fence mask - Ext8 | — | — |
| 56 | `3354` | `checkbox` | `(176,78,8,11)` | 是 | — | Fence mask - Ext2 | — |
| 57 | `3248` | `edit` | `(40,90,30,13)` | 是 | — | BPL | % |
| 58 | `3281` | `edit` | `(126,90,30,13)` | 是 | — | BPS | pxl |
| 59 | `3254` | `edit` | `(209,90,30,13)` | 是 | — | BPL | % |
| 60 | `3452` | `edit` | `(292,90,30,13)` | 是 | — | BPS | pxl |
| 61 | `3193` | `static` | `(7,93,30,9)` | 是 | BPL | — | — |
| 62 | `3237` | `static` | `(73,93,11,9)` | 是 | % | — | — |
| 63 | `3318` | `static` | `(90,93,30,9)` | 是 | BPS | — | — |
| 64 | `3321` | `static` | `(158,93,11,9)` | 是 | pxl | — | — |
| 65 | `3199` | `static` | `(172,93,30,9)` | 是 | BPL | — | — |
| 66 | `3246` | `static` | `(241,93,11,9)` | 是 | % | — | — |
| 67 | `3449` | `static` | `(257,93,30,9)` | 是 | BPS | — | — |
| 68 | `3370` | `static` | `(324,93,11,9)` | 是 | pxl | — | — |
| 69 | `3259` | `edit` | `(40,103,30,13)` | 是 | — | PL | % |
| 70 | `3282` | `edit` | `(126,103,30,13)` | 是 | — | PS | pxl |
| 71 | `3265` | `edit` | `(209,103,30,13)` | 是 | — | PL | % |
| 72 | `3453` | `edit` | `(292,103,30,13)` | 是 | — | PS | pxl |
| 73 | `3200` | `static` | `(7,106,30,9)` | 是 | PL | — | — |
| 74 | `3315` | `static` | `(73,106,11,9)` | 是 | % | — | — |
| 75 | `3319` | `static` | `(90,106,30,9)` | 是 | PS | — | — |
| 76 | `3322` | `static` | `(158,106,11,9)` | 是 | pxl | — | — |
| 77 | `3206` | `static` | `(172,106,30,9)` | 是 | PL | — | — |
| 78 | `3448` | `static` | `(241,106,11,9)` | 是 | % | — | — |
| 79 | `3450` | `static` | `(257,106,30,9)` | 是 | PS | — | — |
| 80 | `3379` | `static` | `(324,106,11,9)` | 是 | pxl | — | — |
| 81 | `3446` | `edit` | `(209,115,30,13)` | 是 | — | DL | % |
| 82 | `3454` | `edit` | `(292,115,30,13)` | 是 | — | DS | pxl |
| 83 | `3270` | `edit` | `(40,116,30,13)` | 是 | — | DL | % |
| 84 | `3283` | `edit` | `(126,116,30,13)` | 是 | — | DS | pxl |
| 85 | `3215` | `static` | `(7,119,30,9)` | 是 | DL | — | — |
| 86 | `3316` | `static` | `(73,119,11,9)` | 是 | % | — | — |
| 87 | `3320` | `static` | `(90,119,30,9)` | 是 | DS | — | — |
| 88 | `3323` | `static` | `(158,119,11,9)` | 是 | pxl | — | — |
| 89 | `3221` | `static` | `(172,119,30,9)` | 是 | DL | — | — |
| 90 | `3425` | `static` | `(241,119,11,9)` | 是 | % | — | — |
| 91 | `3451` | `static` | `(257,119,30,9)` | 是 | DS | — | — |
| 92 | `3388` | `static` | `(324,119,11,9)` | 是 | pxl | — | — |
| 93 | `3408` | `checkbox` | `(89,127,51,11)` | 是 | AbsGV | — | — |
| 94 | `3410` | `checkbox` | `(259,127,36,11)` | 是 | AbsGV | — | — |
| 95 | `3447` | `edit` | `(209,128,30,13)` | 是 | — | OL | % |
| 96 | `3280` | `edit` | `(40,129,30,13)` | 是 | — | OL | % |
| 97 | `3399` | `checkbox` | `(306,129,22,11)` | 是 | RS | — | — |
| 98 | `3393` | `checkbox` | `(129,130,22,11)` | 是 | RS | — | — |
| 99 | `3226` | `static` | `(7,131,30,9)` | 是 | OL | — | — |
| 100 | `3317` | `static` | `(73,131,11,9)` | 是 | % | — | — |
| 101 | `3228` | `static` | `(172,132,30,9)` | 是 | OL | — | — |
| 102 | `3430` | `static` | `(241,132,11,9)` | 是 | % | — | — |
| 103 | `3334` | `checkbox` | `(89,137,32,11)` | 是 | AMM | — | — |
| 104 | `3402` | `checkbox` | `(259,137,32,11)` | 是 | AMM | — | — |
| 105 | `3324` | `static` | `(8,149,161,13)` | 是 | Fence mask - Ext3 | — | — |
| 106 | `3330` | `static` | `(175,149,161,13)` | 是 | Fence mask - Ext9 | — | — |
| 107 | `3335` | `checkbox` | `(11,150,8,11)` | 是 | — | — | — |
| 108 | `3355` | `checkbox` | `(177,150,8,11)` | 是 | — | Fence mask - Ext3 | — |
| 109 | `3249` | `edit` | `(40,162,30,13)` | 是 | — | BPL | % |
| 110 | `3284` | `edit` | `(126,162,30,13)` | 是 | — | BPS | pxl |
| 111 | `3255` | `edit` | `(209,162,30,13)` | 是 | — | BPL | % |
| 112 | `3461` | `edit` | `(296,162,30,13)` | 是 | — | BPS | pxl |
| 113 | `3194` | `static` | `(7,164,30,9)` | 是 | BPL | — | — |
| 114 | `3238` | `static` | `(73,164,11,9)` | 是 | % | — | — |
| 115 | `3339` | `static` | `(92,164,30,9)` | 是 | BPS | — | — |
| 116 | `3342` | `static` | `(158,164,11,9)` | 是 | pxl | — | — |
| 117 | `3211` | `static` | `(175,165,30,9)` | 是 | BPL | — | — |
| 118 | `3245` | `static` | `(241,165,13,9)` | 是 | % | — | — |
| 119 | `3458` | `static` | `(258,165,30,9)` | 是 | BPS | — | — |
| 120 | `3371` | `static` | `(328,165,9,9)` | 是 | pxl | — | — |
| 121 | `3260` | `edit` | `(40,175,30,13)` | 是 | — | PL | % |
| 122 | `3285` | `edit` | `(126,175,30,13)` | 是 | — | PS | pxl |
| 123 | `3266` | `edit` | `(209,175,30,13)` | 是 | — | PL | % |
| 124 | `3462` | `edit` | `(296,175,30,13)` | 是 | — | PS | pxl |
| 125 | `3201` | `static` | `(7,177,30,9)` | 是 | PL | — | — |
| 126 | `3336` | `static` | `(73,177,11,9)` | 是 | % | — | — |
| 127 | `3340` | `static` | `(92,177,30,9)` | 是 | PS | — | — |
| 128 | `3343` | `static` | `(158,177,11,9)` | 是 | pxl | — | — |
| 129 | `3207` | `static` | `(175,178,30,9)` | 是 | PL | — | — |
| 130 | `3457` | `static` | `(241,178,11,9)` | 是 | % | — | — |
| 131 | `3459` | `static` | `(258,178,30,9)` | 是 | PS | — | — |
| 132 | `3380` | `static` | `(328,178,11,9)` | 是 | pxl | — | — |
| 133 | `3271` | `edit` | `(40,188,30,13)` | 是 | — | DL | % |
| 134 | `3286` | `edit` | `(126,188,30,13)` | 是 | — | DS | pxl |
| 135 | `3455` | `edit` | `(209,189,30,13)` | 是 | — | DL | % |
| 136 | `3463` | `edit` | `(296,189,30,13)` | 是 | — | DS | pxl |
| 137 | `3216` | `static` | `(7,190,30,9)` | 是 | DL | — | — |
| 138 | `3337` | `static` | `(73,190,11,9)` | 是 | % | — | — |
| 139 | `3341` | `static` | `(92,190,30,9)` | 是 | DS | — | — |
| 140 | `3344` | `static` | `(158,190,11,9)` | 是 | pxl | — | — |
| 141 | `3222` | `static` | `(175,191,30,9)` | 是 | DL | — | — |
| 142 | `3424` | `static` | `(241,191,11,9)` | 是 | % | — | — |
| 143 | `3460` | `static` | `(258,191,30,9)` | 是 | DS | — | — |
| 144 | `3389` | `static` | `(328,191,11,9)` | 是 | pxl | — | — |
| 145 | `3411` | `checkbox` | `(257,200,36,11)` | 是 | AbsGV | — | — |
| 146 | `3291` | `edit` | `(40,201,30,13)` | 是 | — | OL | % |
| 147 | `3345` | `checkbox` | `(89,202,38,11)` | 是 | AbsGV | — | — |
| 148 | `3456` | `edit` | `(209,202,30,13)` | 是 | — | OL | % |
| 149 | `3398` | `checkbox` | `(312,202,22,11)` | 是 | RS | — | — |
| 150 | `3229` | `static` | `(7,203,30,9)` | 是 | OL | — | — |
| 151 | `3338` | `static` | `(73,203,11,9)` | 是 | % | — | — |
| 152 | `3347` | `checkbox` | `(129,203,22,11)` | 是 | RS | — | — |
| 153 | `3230` | `static` | `(175,204,30,9)` | 是 | OL | — | — |
| 154 | `3431` | `static` | `(241,204,11,9)` | 是 | % | — | — |
| 155 | `3403` | `checkbox` | `(257,210,32,11)` | 是 | AMM | — | — |
| 156 | `3346` | `checkbox` | `(89,212,32,11)` | 是 | AMM | — | — |
| 157 | `3331` | `static` | `(173,222,161,13)` | 是 | Fence mask - Ext10 | — | — |
| 158 | `3325` | `static` | `(8,223,161,13)` | 是 | Fence mask - Ext4 | — | — |
| 159 | `3350` | `checkbox` | `(11,224,8,11)` | 是 | — | — | — |
| 160 | `3356` | `checkbox` | `(175,224,8,11)` | 是 | — | Fence mask - Ext4 | — |
| 161 | `3250` | `edit` | `(40,236,30,13)` | 是 | — | BPL | % |
| 162 | `3287` | `edit` | `(127,236,30,13)` | 是 | — | BPS | pxl |
| 163 | `3256` | `edit` | `(209,236,30,13)` | 是 | — | BPL | % |
| 164 | `3473` | `edit` | `(292,236,30,13)` | 是 | — | BPS | pxl |
| 165 | `3195` | `static` | `(7,238,30,9)` | 是 | BPL | — | — |
| 166 | `3239` | `static` | `(73,238,11,9)` | 是 | % | — | — |
| 167 | `3363` | `static` | `(91,238,30,9)` | 是 | BPS | — | — |
| 168 | `3366` | `static` | `(159,238,11,9)` | 是 | pxl | — | — |
| 169 | `3214` | `static` | `(171,239,30,9)` | 是 | BPL | — | — |
| 170 | `3244` | `static` | `(241,239,11,9)` | 是 | % | — | — |
| 171 | `3476` | `static` | `(257,239,30,9)` | 是 | BPS | — | — |
| 172 | `3372` | `static` | `(324,239,9,9)` | 是 | pxl | — | — |
| 173 | `3261` | `edit` | `(40,249,30,13)` | 是 | — | PL | % |
| 174 | `3288` | `edit` | `(127,249,30,13)` | 是 | — | PS | pxl |
| 175 | `3267` | `edit` | `(209,249,30,13)` | 是 | — | PL | % |
| 176 | `3474` | `edit` | `(292,249,30,13)` | 是 | — | PS | pxl |
| 177 | `3202` | `static` | `(7,251,30,9)` | 是 | PL | — | — |
| 178 | `3417` | `static` | `(73,251,11,9)` | 是 | % | — | — |
| 179 | `3364` | `static` | `(91,251,30,9)` | 是 | PS | — | — |
| 180 | `3375` | `static` | `(159,251,11,9)` | 是 | pxl | — | — |
| 181 | `3208` | `static` | `(171,252,30,9)` | 是 | PL | — | — |
| 182 | `3477` | `static` | `(257,252,30,9)` | 是 | PS | — | — |
| 183 | `3381` | `static` | `(324,252,11,9)` | 是 | pxl | — | — |
| 184 | `3491` | `static` | `(241,253,11,9)` | 是 | % | — | — |
| 185 | `3272` | `edit` | `(40,262,30,13)` | 是 | — | DL | % |
| 186 | `3289` | `edit` | `(127,262,30,13)` | 是 | — | DS | pxl |
| 187 | `3490` | `edit` | `(209,262,30,13)` | 是 | — | DL | % |
| 188 | `3475` | `edit` | `(292,262,30,13)` | 是 | — | DS | pxl |
| 189 | `3217` | `static` | `(7,264,30,9)` | 是 | DL | — | — |
| 190 | `3416` | `static` | `(73,264,11,9)` | 是 | % | — | — |
| 191 | `3365` | `static` | `(91,264,30,9)` | 是 | DS | — | — |
| 192 | `3384` | `static` | `(159,264,11,9)` | 是 | pxl | — | — |
| 193 | `3223` | `static` | `(171,265,30,9)` | 是 | DL | — | — |
| 194 | `3423` | `static` | `(241,265,11,9)` | 是 | % | — | — |
| 195 | `3478` | `static` | `(257,265,30,9)` | 是 | DS | — | — |
| 196 | `3390` | `static` | `(324,265,11,9)` | 是 | pxl | — | — |
| 197 | `3409` | `checkbox` | `(89,273,38,11)` | 是 | AbsGV | — | — |
| 198 | `3412` | `checkbox` | `(256,273,36,11)` | 是 | AbsGV | — | — |
| 199 | `3290` | `edit` | `(40,275,30,13)` | 是 | — | OL | % |
| 200 | `3484` | `edit` | `(209,275,30,13)` | 是 | — | OL | % |
| 201 | `3394` | `checkbox` | `(129,276,22,11)` | 是 | RS | — | — |
| 202 | `3232` | `static` | `(171,276,30,9)` | 是 | OL | — | — |
| 203 | `3432` | `static` | `(241,276,11,9)` | 是 | % | — | — |
| 204 | `3397` | `checkbox` | `(307,276,22,11)` | 是 | RS | — | — |
| 205 | `3231` | `static` | `(7,277,30,9)` | 是 | OL | — | — |
| 206 | `3418` | `static` | `(73,277,11,9)` | 是 | % | — | — |
| 207 | `3407` | `checkbox` | `(89,283,32,11)` | 是 | AMM | — | — |
| 208 | `3404` | `checkbox` | `(256,283,32,11)` | 是 | AMM | — | — |
| 209 | `3326` | `static` | `(10,294,161,13)` | 是 | Fence mask - Ext5 | — | — |
| 210 | `3332` | `static` | `(175,294,161,13)` | 是 | Fence mask - Ext11 | — | — |
| 211 | `3351` | `checkbox` | `(11,296,8,11)` | 是 | — | — | — |
| 212 | `3357` | `checkbox` | `(177,296,8,11)` | 是 | — | Fence mask - Ext5 | — |
| 213 | `3251` | `edit` | `(40,308,30,13)` | 是 | — | BPL | % |
| 214 | `3294` | `edit` | `(127,308,30,13)` | 是 | — | BPS | pxl |
| 215 | `3257` | `edit` | `(209,308,30,13)` | 是 | — | BPL | % |
| 216 | `3467` | `edit` | `(293,308,30,13)` | 是 | — | BPS | pxl |
| 217 | `3196` | `static` | `(7,310,30,9)` | 是 | BPL | — | — |
| 218 | `3435` | `static` | `(91,310,30,9)` | 是 | BPS | — | — |
| 219 | `3212` | `static` | `(173,310,30,9)` | 是 | BPL | — | — |
| 220 | `3243` | `static` | `(241,310,11,9)` | 是 | % | — | — |
| 221 | `3482` | `static` | `(257,310,30,9)` | 是 | BPS | — | — |
| 222 | `3373` | `static` | `(325,310,11,9)` | 是 | pxl | — | — |
| 223 | `3240` | `static` | `(72,311,13,9)` | 是 | % | — | — |
| 224 | `3367` | `static` | `(159,311,9,9)` | 是 | pxl | — | — |
| 225 | `3262` | `edit` | `(40,321,30,13)` | 是 | — | PL | % |
| 226 | `3295` | `edit` | `(127,321,30,13)` | 是 | — | PS | pxl |
| 227 | `3268` | `edit` | `(209,321,30,13)` | 是 | — | PL | % |
| 228 | `3468` | `edit` | `(293,321,30,13)` | 是 | — | PS | pxl |
| 229 | `3203` | `static` | `(7,323,30,9)` | 是 | PL | — | — |
| 230 | `3436` | `static` | `(91,323,30,9)` | 是 | PS | — | — |
| 231 | `3415` | `static` | `(72,324,11,9)` | 是 | % | — | — |
| 232 | `3376` | `static` | `(159,324,11,9)` | 是 | pxl | — | — |
| 233 | `3209` | `static` | `(173,324,30,9)` | 是 | PL | — | — |
| 234 | `3480` | `static` | `(241,324,11,9)` | 是 | % | — | — |
| 235 | `3479` | `static` | `(257,324,30,9)` | 是 | PS | — | — |
| 236 | `3382` | `static` | `(325,324,11,9)` | 是 | pxl | — | — |
| 237 | `3273` | `edit` | `(40,334,30,13)` | 是 | — | DL | % |
| 238 | `3296` | `edit` | `(127,334,30,13)` | 是 | — | DS | pxl |
| 239 | `3489` | `edit` | `(209,334,30,13)` | 是 | — | DL | % |
| 240 | `3469` | `edit` | `(293,334,30,13)` | 是 | — | DS | pxl |
| 241 | `3218` | `static` | `(7,336,30,9)` | 是 | DL | — | — |
| 242 | `3437` | `static` | `(91,336,30,9)` | 是 | DS | — | — |
| 243 | `3419` | `static` | `(72,337,11,9)` | 是 | % | — | — |
| 244 | `3385` | `static` | `(159,337,11,9)` | 是 | pxl | — | — |
| 245 | `3224` | `static` | `(173,337,30,9)` | 是 | DL | — | — |
| 246 | `3481` | `static` | `(241,337,11,9)` | 是 | % | — | — |
| 247 | `3422` | `static` | `(257,337,30,9)` | 是 | DS | — | — |
| 248 | `3391` | `static` | `(325,337,11,9)` | 是 | pxl | — | — |
| 249 | `3293` | `edit` | `(40,347,30,13)` | 是 | — | OL | % |
| 250 | `3485` | `edit` | `(209,348,30,13)` | 是 | — | OL | % |
| 251 | `3413` | `checkbox` | `(258,348,36,11)` | 是 | AbsGV | — | — |
| 252 | `3396` | `checkbox` | `(307,348,22,11)` | 是 | RS | — | — |
| 253 | `3233` | `static` | `(7,349,30,9)` | 是 | OL | — | — |
| 254 | `3297` | `checkbox` | `(91,349,38,11)` | 是 | AbsGV | — | — |
| 255 | `3298` | `checkbox` | `(130,349,22,11)` | 是 | RS | — | — |
| 256 | `3427` | `static` | `(72,350,11,9)` | 是 | % | — | — |
| 257 | `3234` | `static` | `(173,350,30,9)` | 是 | OL | — | — |
| 258 | `3433` | `static` | `(241,350,11,9)` | 是 | % | — | — |
| 259 | `3405` | `checkbox` | `(258,358,32,11)` | 是 | AMM | — | — |
| 260 | `3299` | `checkbox` | `(91,359,32,11)` | 是 | AMM | — | — |
| 261 | `3327` | `static` | `(8,370,161,13)` | 是 | Fence mask - Ext6 | — | — |
| 262 | `3333` | `static` | `(174,370,161,13)` | 是 | Fence mask - Ext12 | — | — |
| 263 | `3352` | `checkbox` | `(10,372,8,11)` | 是 | — | — | — |
| 264 | `3358` | `checkbox` | `(177,372,8,11)` | 是 | — | Fence mask - Ext6 | — |
| 265 | `3252` | `edit` | `(40,383,30,13)` | 是 | — | BPL | % |
| 266 | `3241` | `static` | `(72,383,11,9)` | 是 | % | — | — |
| 267 | `3305` | `edit` | `(127,383,30,13)` | 是 | — | BPS | pxl |
| 268 | `3368` | `static` | `(159,383,11,9)` | 是 | pxl | — | — |
| 269 | `3258` | `edit` | `(209,383,30,13)` | 是 | — | BPL | % |
| 270 | `3470` | `edit` | `(293,383,30,13)` | 是 | — | BPS | pxl |
| 271 | `3197` | `static` | `(6,386,30,9)` | 是 | BPL | — | — |
| 272 | `3439` | `static` | `(90,386,30,9)` | 是 | BPS | — | — |
| 273 | `3213` | `static` | `(173,386,30,9)` | 是 | BPL | — | — |
| 274 | `3242` | `static` | `(241,386,11,9)` | 是 | % | — | — |
| 275 | `3464` | `static` | `(257,386,30,9)` | 是 | BPS | — | — |
| 276 | `3374` | `static` | `(325,386,11,9)` | 是 | pxl | — | — |
| 277 | `3263` | `edit` | `(40,396,30,13)` | 是 | — | PL | % |
| 278 | `3304` | `edit` | `(127,396,30,13)` | 是 | — | PS | pxl |
| 279 | `3269` | `edit` | `(209,396,30,13)` | 是 | — | PL | % |
| 280 | `3471` | `edit` | `(293,396,30,13)` | 是 | — | PS | pxl |
| 281 | `3306` | `static` | `(72,397,11,9)` | 是 | % | — | — |
| 282 | `3377` | `static` | `(159,397,11,9)` | 是 | pxl | — | — |
| 283 | `3204` | `static` | `(6,399,30,9)` | 是 | PL | — | — |
| 284 | `3440` | `static` | `(90,399,30,9)` | 是 | PS | — | — |
| 285 | `3210` | `static` | `(173,399,30,9)` | 是 | PL | — | — |
| 286 | `3488` | `static` | `(241,399,11,9)` | 是 | % | — | — |
| 287 | `3465` | `static` | `(257,399,30,9)` | 是 | PS | — | — |
| 288 | `3383` | `static` | `(325,399,11,9)` | 是 | pxl | — | — |
| 289 | `3274` | `edit` | `(40,409,30,13)` | 是 | — | DL | % |
| 290 | `3303` | `edit` | `(127,409,30,13)` | 是 | — | DS | pxl |
| 291 | `3420` | `static` | `(72,410,11,9)` | 是 | % | — | — |
| 292 | `3386` | `static` | `(159,410,11,9)` | 是 | pxl | — | — |
| 293 | `3483` | `edit` | `(209,410,30,13)` | 是 | — | DL | % |
| 294 | `3472` | `edit` | `(293,410,30,13)` | 是 | — | DS | pxl |
| 295 | `3219` | `static` | `(6,412,30,9)` | 是 | DL | — | — |
| 296 | `3441` | `static` | `(90,412,30,9)` | 是 | DS | — | — |
| 297 | `3225` | `static` | `(173,412,30,9)` | 是 | DL | — | — |
| 298 | `3421` | `static` | `(241,412,11,9)` | 是 | % | — | — |
| 299 | `3466` | `static` | `(257,412,30,9)` | 是 | DS | — | — |
| 300 | `3392` | `static` | `(325,412,11,9)` | 是 | pxl | — | — |
| 301 | `3438` | `edit` | `(40,421,30,13)` | 是 | — | OL | % |
| 302 | `3300` | `checkbox` | `(90,421,38,11)` | 是 | AbsGV | — | — |
| 303 | `3301` | `checkbox` | `(129,421,22,11)` | 是 | RS | — | — |
| 304 | `3414` | `checkbox` | `(256,422,36,11)` | 是 | AbsGV | — | — |
| 305 | `3235` | `static` | `(6,423,30,9)` | 是 | OL | — | — |
| 306 | `3428` | `static` | `(72,423,11,9)` | 是 | % | — | — |
| 307 | `3487` | `edit` | `(209,423,30,13)` | 是 | — | OL | % |
| 308 | `3395` | `checkbox` | `(307,423,22,11)` | 是 | RS | — | — |
| 309 | `3236` | `static` | `(173,425,30,9)` | 是 | OL | — | — |
| 310 | `3434` | `static` | `(241,425,11,9)` | 是 | % | — | — |
| 311 | `3302` | `checkbox` | `(90,431,32,11)` | 是 | AMM | — | — |
| 312 | `3406` | `checkbox` | `(256,432,32,11)` | 是 | AMM | — | — |
| 313 | `3674` | `button` | `(194,446,72,20)` | 是 | Warpage correction | — | — |
| 314 | `3649` | `button` | `(267,446,72,20)` | 是 | Ext Param | — | — |
| 315 | `3492` | `button` | `(7,452,17,14)` | 是 | 1 | — | — |
| 316 | `3493` | `button` | `(25,452,17,14)` | 是 | 2 | — | — |

#### DLG `114` — Control Tab 8: `Option`

- **原始标题**：`(无标题)` | **尺寸**：`350×385 DLU` | **控件数**：总 `66` / 可见 `63` / 隐藏 `3` | 检测/显示/保存开关项（`DLGINIT 114`: `3990`/`3991` 下拉）

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `1000` | `checkbox` | `(15,5,154,10)` | 是 | Enable inspection | — | — |
| 2 | `1007` | `checkbox` | `(175,5,154,10)` | 是 | Display reject | — | — |
| 3 | `1003` | `checkbox` | `(15,17,154,10)` | 是 | Reject history | — | — |
| 4 | `1009` | `checkbox` | `(175,17,154,10)` | 是 | Display mask | — | — |
| 5 | `1004` | `checkbox` | `(15,29,154,10)` | 是 | Draw reject text | — | — |
| 6 | `1010` | `checkbox` | `(175,29,154,10)` | 是 | Display image | — | — |
| 7 | `1045` | `checkbox` | `(15,41,154,10)` | 是 | Near unit insp. | — | — |
| 8 | `1012` | `checkbox` | `(175,41,154,10)` | 是 | Display all objects | — | — |
| 9 | `1123` | `checkbox` | `(15,53,154,10)` | 是 | Non matrix type | — | — |
| 10 | `1051` | `checkbox` | `(175,53,154,10)` | 是 | Save defect | — | — |
| 11 | `1093` | `checkbox` | `(15,65,154,10)` | 是 | Display insp time | — | — |
| 12 | `1024` | `checkbox` | `(175,65,154,10)` | 是 | Show announce dlg | — | — |
| 13 | `1022` | `checkbox` | `(15,77,154,10)` | 是 | Ignore dust on surface trigger | — | — |
| 14 | `1026` | `checkbox` | `(175,77,154,10)` | 是 | 2D Matrix Barcode | — | — |
| 15 | `1023` | `checkbox` | `(15,89,154,10)` | 是 | Save Reject History | — | — |
| 16 | `1410` | `checkbox` | `(175,89,154,10)` | 是 | make matrix type | — | — |
| 17 | `3701` | `checkbox` | `(15,101,154,10)` | 是 | Insp Item Check | — | — |
| 18 | `2123` | `checkbox` | `(175,101,154,10)` | 是 | Allocate defect to Memory | — | — |
| 19 | `1096` | `edit` | `(119,115,45,12)` | 是 | — | Pos out distance | — |
| 20 | `1097` | `edit` | `(277,115,45,12)` | 是 | — | Reject zoom magnification | — |
| 21 | `2025` | `static` | `(17,117,96,8)` | 是 | Pos out distance | — | — |
| 22 | `2031` | `static` | `(175,117,96,8)` | 是 | Reject zoom magnification | — | — |
| 23 | `1094` | `edit` | `(119,128,45,12)` | 否 | — | Max reject unit ; 隐藏 | — |
| 24 | `2026` | `static` | `(17,130,96,8)` | 否 | Max reject unit | 隐藏 | — |
| 25 | `3169` | `groupbox` | `(175,130,166,95)` | 是 | 2D Barcode Setting Dlg | — | — |
| 26 | `2190` | `edit` | `(277,140,34,13)` | 是 | — | 2D Barcode Setting Dlg / Barcode Search Length | — |
| 27 | `1095` | `edit` | `(119,141,45,12)` | 是 | — | Max defect | — |
| 28 | `2188` | `static` | `(185,142,78,8)` | 是 | Barcode Search Length | 2D Barcode Setting Dlg | — |
| 29 | `2027` | `static` | `(17,143,96,8)` | 是 | Max defect | — | — |
| 30 | `1544` | `edit` | `(119,154,45,12)` | 是 | — | Number of frames : | — |
| 31 | `2191` | `edit` | `(277,154,34,13)` | 是 | — | 2D Barcode Setting Dlg / Barcode Search Level | GV |
| 32 | `2028` | `static` | `(17,156,96,8)` | 是 | Number of frames : | — | — |
| 33 | `3171` | `static` | `(320,156,12,8)` | 是 | GV | 2D Barcode Setting Dlg | — |
| 34 | `2189` | `static` | `(185,157,73,8)` | 是 | Barcode Search Level | 2D Barcode Setting Dlg | — |
| 35 | `2193` | `edit` | `(277,169,34,13)` | 是 | — | 2D Barcode Setting Dlg / Barcode Position Level | — |
| 36 | `1409` | `checkbox` | `(15,172,107,10)` | 是 | Disp Insp Area On Image Dlg | — | — |
| 37 | `2192` | `static` | `(185,172,74,8)` | 是 | Barcode Position Level | 2D Barcode Setting Dlg | — |
| 38 | `3695` | `checkbox` | `(15,184,69,10)` | 是 | Enable Disp Help | — | — |
| 39 | `3702` | `checkbox` | `(180,186,68,10)` | 是 | Barcode Lot Mix | 2D Barcode Setting Dlg | — |
| 40 | `3826` | `checkbox` | `(252,186,87,10)` | 是 | Send Result to Handler | 2D Barcode Setting Dlg | — |
| 41 | `3827` | `checkbox` | `(15,197,66,10)` | 否 | Use Defect Log | 隐藏 | — |
| 42 | `3982` | `edit` | `(206,198,21,12)` | 是 | — | 2D Barcode Setting Dlg / LotStart | — |
| 43 | `3983` | `edit` | `(270,198,21,12)` | 是 | — | 2D Barcode Setting Dlg / LotLength | — |
| 44 | `3985` | `static` | `(179,200,26,8)` | 是 | LotStart | 2D Barcode Setting Dlg | — |
| 45 | `3986` | `static` | `(235,200,33,8)` | 是 | LotLength | 2D Barcode Setting Dlg | — |
| 46 | `-1` | `groupbox` | `(11,210,153,29)` | 是 | Specific sorting | — | — |
| 47 | `3918` | `checkbox` | `(180,212,59,10)` | 是 | NewBarcode | 2D Barcode Setting Dlg | — |
| 48 | `3720` | `checkbox` | `(246,212,55,10)` | 是 | Use L Angle | 2D Barcode Setting Dlg | — |
| 49 | `3916` | `edit` | `(116,221,31,14)` | 是 | — | Specific sorting | — |
| 50 | `3915` | `combo` | `(19,222,89,91)` | 是 | — | CSurface directional trigger | — |
| 51 | `-1` | `groupbox` | `(175,226,81,24)` | 是 | Save AvgGV | — | — |
| 52 | `-1` | `groupbox` | `(260,226,81,24)` | 是 | SaveSlotDam | — | — |
| 53 | `3990` | `combo` | `(178,235,76,43)` | 是 | — | — | — |
| 54 | `3991` | `combo` | `(263,236,76,47)` | 是 | — | View Bump Diameter | — |
| 55 | `2029` | `groupbox` | `(11,241,153,37)` | 是 | CSurface directional trigger | — | — |
| 56 | `2127` | `checkbox` | `(175,252,83,10)` | 是 | View Bump Diameter | — | — |
| 57 | `1025` | `checkbox` | `(23,253,37,10)` | 是 | Enable | CSurface directional trigger | — |
| 58 | `1717` | `edit` | `(99,262,30,12)` | 是 | — | CSurface directional trigger / Length ratio | — |
| 59 | `2128` | `checkbox` | `(175,263,98,10)` | 是 | Display Bump Minor Axes | — | — |
| 60 | `2030` | `static` | `(23,265,71,8)` | 是 | Length ratio | CSurface directional trigger | — |
| 61 | `-1` | `groupbox` | `(175,278,166,53)` | 是 | Teach Data Tuning | — | — |
| 62 | `-1` | `groupbox` | `(11,281,153,36)` | 是 | Parameter Lock | — | — |
| 63 | `2124` | `checkbox` | `(189,292,114,10)` | 是 | Enable Auto Tuning | Teach Data Tuning | — |
| 64 | `4008` | `combo` | `(21,295,136,82)` | 是 | — | — | — |
| 65 | `2125` | `checkbox` | `(189,304,114,10)` | 是 | Enable Data Move | Teach Data Tuning | — |
| 66 | `2126` | `checkbox` | `(189,316,114,10)` | 是 | Enable Modify (beta) | Teach Data Tuning | — |

#### DLG `195` — Control Tab 9: `Setting`

- **原始标题**：`(无标题)` | **尺寸**：`368×367 DLU` | **控件数**：总 `105` / 可见 `100` / 隐藏 `5` | 全局设置（含 `1547`: `Circulate buffer on teach` → `[dlg195+0x2B0]` / `g_Option+0x28`，独立于配方 `.opt 312 B`）

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `1085` | `edit` | `(81,2,26,12)` | 是 | — | Num of snap shot | — |
| 2 | `1373` | `static` | `(7,4,70,8)` | 是 | Num of snap shot | — | — |
| 3 | `1087` | `edit` | `(300,7,26,12)` | 是 | — | Jog dlg width | — |
| 4 | `1387` | `static` | `(214,9,80,8)` | 是 | Jog dlg width | — | — |
| 5 | `1157` | `edit` | `(81,14,26,12)` | 是 | — | Invalid frame | — |
| 6 | `2144` | `edit` | `(137,14,26,12)` | 是 | — | Ref. | — |
| 7 | `1374` | `static` | `(7,17,70,8)` | 是 | Invalid frame | — | — |
| 8 | `-1` | `static` | `(119,17,14,8)` | 是 | Ref. | — | — |
| 9 | `1088` | `edit` | `(300,19,26,12)` | 是 | — | ImageDlg text mag. | — |
| 10 | `1389` | `static` | `(214,21,80,8)` | 是 | ImageDlg text mag. | — | — |
| 11 | `1161` | `edit` | `(101,28,26,12)` | 是 | — | Two Way Invaild frame | — |
| 12 | `1162` | `edit` | `(151,28,26,12)` | 是 | — | Rev | — |
| 13 | `2642` | `checkbox` | `(7,31,90,10)` | 是 | Two Way Invaild frame | — | — |
| 14 | `-1` | `static` | `(135,31,14,8)` | 是 | Rev | — | — |
| 15 | `1547` | `checkbox` | `(202,33,169,10)` | 是 | Circulate buffer on teach | — | — |
| 16 | `1158` | `edit` | `(81,42,26,12)` | 是 | — | Resolution / Res | micron |
| 17 | `1024` | `checkbox` | `(202,43,169,10)` | 是 | Reverse image sequence | — | — |
| 18 | `1375` | `static` | `(7,44,70,8)` | 是 | Resolution / Res | — | — |
| 19 | `-1` | `static` | `(109,44,26,8)` | 是 | micron | — | — |
| 20 | `1025` | `checkbox` | `(202,53,169,10)` | 是 | Auto TCP reconnection | — | — |
| 21 | `1160` | `edit` | `(81,55,26,12)` | 是 | — | Height/width ratio | — |
| 22 | `1391` | `static` | `(7,56,70,8)` | 是 | Height/width ratio | — | — |
| 23 | `1955` | `checkbox` | `(202,63,163,10)` | 是 | Remove redundant point | — | — |
| 24 | `1337` | `edit` | `(147,68,19,12)` | 是 | — | Quality | — |
| 25 | `1046` | `checkbox` | `(7,69,106,10)` | 是 | JPEG teach image ---- | — | — |
| 26 | `1376` | `static` | `(119,69,25,8)` | 是 | Quality | — | — |
| 27 | `-1` | `static` | `(173,69,22,8)` | 是 | (1~99) | — | — |
| 28 | `2031` | `checkbox` | `(202,72,169,10)` | 是 | Delete all image on circular teach | — | — |
| 29 | `1026` | `checkbox` | `(7,81,135,10)` | 是 | Use sub-path on teach image loading | — | — |
| 30 | `2032` | `combo` | `(290,85,48,30)` | 是 | — | — | — |
| 31 | `2636` | `static` | `(218,87,64,8)` | 是 | VS Lot name length | — | — |
| 32 | `1638` | `edit` | `(119,92,12,12)` | 是 | — | CSurace trigger path offset | — |
| 33 | `2024` | `static` | `(7,93,107,8)` | 是 | CSurace trigger path offset | — | — |
| 34 | `2033` | `checkbox` | `(232,99,131,10)` | 是 | Enable InspAreaViewer | — | — |
| 35 | `1762` | `checkbox` | `(7,105,175,10)` | 是 | Merge defect size in Tab pad and pad mask | — | — |
| 36 | `2034` | `checkbox` | `(232,110,131,10)` | 是 | Auto inspection enabling | — | — |
| 37 | `1377` | `groupbox` | `(7,117,191,36)` | 是 | Reject block display | — | — |
| 38 | `2123` | `checkbox` | `(232,121,131,10)` | 是 | Sync param-tol with buddy | — | — |
| 39 | `1386` | `groupbox` | `(448,121,336,27)` | 否 | Image VRS | 隐藏 | — |
| 40 | `1022` | `checkbox` | `(15,125,71,10)` | 是 | Enable | Reject block display | — |
| 41 | `2124` | `checkbox` | `(232,132,131,10)` | 是 | TCP Message Display | — | — |
| 42 | `1086` | `edit` | `(61,137,26,12)` | 是 | — | Reject block display / Cell with | pxl |
| 43 | `1159` | `edit` | `(155,137,26,12)` | 是 | — | Reject block display / Cell height | pxl |
| 44 | `1405` | `edit` | `(537,137,40,12)` | 否 | — | Image VRS / Sampling rate ; 隐藏 | — |
| 45 | `1406` | `edit` | `(643,137,40,12)` | 否 | — | Image VRS / Divide factor ; 隐藏 | — |
| 46 | `1378` | `static` | `(19,140,41,8)` | 是 | Cell with | Reject block display | — |
| 47 | `-1` | `static` | `(91,140,11,8)` | 是 | pxl | Reject block display | — |
| 48 | `1379` | `static` | `(111,140,42,8)` | 是 | Cell height | Reject block display | — |
| 49 | `-1` | `static` | `(185,140,11,8)` | 是 | pxl | Reject block display | — |
| 50 | `-1` | `static` | `(487,141,44,8)` | 否 | Sampling rate | Image VRS ; 隐藏 | — |
| 51 | `-1` | `static` | `(599,141,42,8)` | 否 | Divide factor | Image VRS ; 隐藏 | — |
| 52 | `1403` | `edit` | `(300,145,26,12)` | 是 | — | TCP delay | — |
| 53 | `2023` | `static` | `(256,147,42,8)` | 是 | TCP delay | — | — |
| 54 | `-1` | `static` | `(328,147,26,8)` | 是 | millisec | — | — |
| 55 | `1380` | `groupbox` | `(7,154,351,75)` | 是 | VRS | — | — |
| 56 | `1344` | `edit` | `(131,162,40,12)` | 是 | — | VRS / Max defects in a unit | — |
| 57 | `1345` | `edit` | `(295,162,40,12)` | 是 | — | VRS / Defects in strip(=pos error) | — |
| 58 | `1381` | `static` | `(17,163,109,8)` | 是 | Max defects in a unit | VRS | — |
| 59 | `1388` | `static` | `(175,163,107,8)` | 是 | Defects in strip(=pos error) | VRS | — |
| 60 | `3984` | `edit` | `(296,176,28,14)` | 是 | — | VRS / VSImageSize | — |
| 61 | `3992` | `edit` | `(327,176,28,14)` | 是 | — | VRS / VSImageSize | — |
| 62 | `1023` | `checkbox` | `(17,177,83,10)` | 是 | Enable VS | VRS | — |
| 63 | `1124` | `checkbox` | `(115,177,113,10)` | 是 | Coordinate in strip map | VRS | — |
| 64 | `2125` | `checkbox` | `(235,177,57,10)` | 是 | VSImageSize | VRS | — |
| 65 | `1122` | `checkbox` | `(17,191,89,10)` | 是 | Use block code | VRS | — |
| 66 | `1090` | `edit` | `(144,191,29,12)` | 是 | — | VRS / Row | — |
| 67 | `1092` | `edit` | `(214,191,29,12)` | 是 | — | VRS / Column | — |
| 68 | `1382` | `static` | `(106,193,37,8)` | 是 | Row | VRS | — |
| 69 | `1383` | `static` | `(177,193,37,8)` | 是 | Column | VRS | — |
| 70 | `1093` | `edit` | `(115,203,29,12)` | 是 | — | VRS / VS image size | — |
| 71 | `1094` | `edit` | `(265,204,29,12)` | 是 | — | VRS / Origin image size | — |
| 72 | `1384` | `static` | `(19,206,85,8)` | 是 | VS image size | VRS | — |
| 73 | `1392` | `static` | `(177,206,77,8)` | 是 | Origin image size | VRS | — |
| 74 | `3829` | `edit` | `(265,216,29,12)` | 是 | — | VRS / Cam Image size | — |
| 75 | `1385` | `checkbox` | `(17,217,158,10)` | 是 | Send reject point data to handler | VRS | — |
| 76 | `3828` | `static` | `(177,218,77,8)` | 是 | Cam Image size | VRS | — |
| 77 | `2316` | `checkbox` | `(291,232,66,10)` | 是 | Use RAR Image | — | — |
| 78 | `1256` | `checkbox` | `(7,233,111,10)` | 是 | PSR inspcetion | — | — |
| 79 | `1390` | `checkbox` | `(175,233,111,10)` | 是 | PSR inspection first | — | — |
| 80 | `1408` | `checkbox` | `(175,244,111,10)` | 是 | PSR insp only | — | — |
| 81 | `1257` | `checkbox` | `(7,245,111,10)` | 是 | Bump inspcetion on CSP | — | — |
| 82 | `2151` | `edit` | `(292,258,33,12)` | 是 | — | Strip rotation limit | — |
| 83 | `2150` | `edit` | `(117,259,40,12)` | 是 | — | Strip translation limit | mm |
| 84 | `-1` | `static` | `(328,260,24,8)` | 是 | degree | — | — |
| 85 | `2148` | `static` | `(15,261,100,8)` | 是 | Strip translation limit | — | — |
| 86 | `-1` | `static` | `(159,261,12,8)` | 是 | mm | — | — |
| 87 | `2149` | `static` | `(175,261,90,8)` | 是 | Strip rotation limit | — | — |
| 88 | `2830` | `static` | `(15,273,99,8)` | 是 | Strip-Untt Position Gap | — | — |
| 89 | `2831` | `edit` | `(132,273,25,12)` | 是 | — | Strip-Untt Position Gap | pxl |
| 90 | `2155` | `static` | `(160,274,11,8)` | 是 | pxl | — | — |
| 91 | `-1` | `groupbox` | `(7,284,351,52)` | 是 | illumination condition | — | — |
| 92 | `2637` | `static` | `(165,292,85,8)` | 是 | Reference GV(min,max) | illumination condition | — |
| 93 | `-1` | `static` | `(253,292,45,8)` | 是 | Mask Name | illumination condition | — |
| 94 | `2141` | `edit` | `(165,302,30,14)` | 是 | — | illumination condition / Pad | — |
| 95 | `2618` | `edit` | `(209,302,30,14)` | 是 | — | illumination condition / Pad | — |
| 96 | `2616` | `combo` | `(251,302,96,105)` | 是 | — | — | — |
| 97 | `1963` | `checkbox` | `(27,303,91,10)` | 是 | Check illumination | illumination condition | — |
| 98 | `-1` | `static` | `(131,304,13,8)` | 是 | Pad | illumination condition | — |
| 99 | `2619` | `edit` | `(165,317,30,14)` | 是 | — | illumination condition / PSR | — |
| 100 | `2620` | `edit` | `(209,317,30,14)` | 是 | — | illumination condition / PSR | — |
| 101 | `2621` | `combo` | `(251,318,96,113)` | 是 | — | — | — |
| 102 | `-1` | `static` | `(131,320,14,8)` | 是 | PSR | illumination condition | — |
| 103 | `3918` | `checkbox` | `(15,339,92,10)` | 是 | TeachData Load Server | — | — |
| 104 | `3980` | `edit` | `(15,350,141,12)` | 是 | — | — | — |
| 105 | `3981` | `button` | `(156,350,13,12)` | 是 | ... | — | — |

---

### E · 第二部分：13 个高频操作子对话框全量控件表

#### DLG `146` — 高频子对话框：`Strip information`

- **原始标题**：`Strip information` | **尺寸**：`178×377 DLU` | **控件数**：总 `83` / 可见 `83` / 隐藏 `0` | 条带块数/节距、单元行列/节距、`Image 0–11` Row/Col

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `-1` | `groupbox` | `(3,8,172,105)` | 是 | Strip information | — | — |
| 2 | `-1` | `static` | `(7,22,58,8)` | 是 | Block information | Strip information | — |
| 3 | `-1` | `static` | `(126,24,17,8)` | 是 | Pitch | Strip information | — |
| 4 | `1028` | `edit` | `(45,34,39,14)` | 是 | — | Strip information / Row | — |
| 5 | `1030` | `edit` | `(119,34,39,14)` | 是 | — | Strip information / blocks | pxl |
| 6 | `-1` | `static` | `(14,37,15,8)` | 是 | Row | Strip information | — |
| 7 | `-1` | `static` | `(85,37,22,8)` | 是 | blocks | Strip information | — |
| 8 | `-1` | `static` | `(159,37,11,8)` | 是 | pxl | Strip information | — |
| 9 | `-1` | `static` | `(7,62,53,8)` | 是 | Unit information | Strip information | — |
| 10 | `1032` | `edit` | `(45,75,39,14)` | 是 | — | Strip information / Row | — |
| 11 | `1034` | `edit` | `(119,75,39,14)` | 是 | — | Strip information / units | pxl |
| 12 | `-1` | `static` | `(14,78,15,8)` | 是 | Row | Strip information | — |
| 13 | `-1` | `static` | `(85,78,17,8)` | 是 | units | Strip information | — |
| 14 | `-1` | `static` | `(159,78,11,8)` | 是 | pxl | Strip information | — |
| 15 | `1033` | `edit` | `(45,91,39,14)` | 是 | — | Strip information / Column | — |
| 16 | `1020` | `edit` | `(119,91,39,14)` | 是 | — | Strip information / units | pxl |
| 17 | `-1` | `static` | `(14,94,26,8)` | 是 | Column | Strip information | — |
| 18 | `-1` | `static` | `(85,94,17,8)` | 是 | units | Strip information | — |
| 19 | `-1` | `static` | `(159,94,11,8)` | 是 | pxl | Strip information | — |
| 20 | `-1` | `groupbox` | `(3,119,172,234)` | 是 | Unit information in a block | — | — |
| 21 | `1029` | `edit` | `(90,131,39,14)` | 是 | — | Unit information in a block / Total image number | — |
| 22 | `-1` | `static` | `(14,134,66,8)` | 是 | Total image number | Unit information in a block | — |
| 23 | `1035` | `edit` | `(76,148,27,14)` | 是 | — | Unit information in a block / Row | — |
| 24 | `1036` | `edit` | `(130,148,27,14)` | 是 | — | Unit information in a block / Col | — |
| 25 | `-1` | `static` | `(16,151,27,8)` | 是 | Image 0 | Unit information in a block | — |
| 26 | `-1` | `static` | `(60,151,15,8)` | 是 | Row | Unit information in a block | — |
| 27 | `-1` | `static` | `(113,151,12,8)` | 是 | Col | Unit information in a block | — |
| 28 | `1037` | `edit` | `(76,165,27,14)` | 是 | — | Unit information in a block / Row | — |
| 29 | `1038` | `edit` | `(130,165,27,14)` | 是 | — | Unit information in a block / Col | — |
| 30 | `-1` | `static` | `(16,168,27,8)` | 是 | Image 1 | Unit information in a block | — |
| 31 | `-1` | `static` | `(60,168,15,8)` | 是 | Row | Unit information in a block | — |
| 32 | `-1` | `static` | `(113,168,12,8)` | 是 | Col | Unit information in a block | — |
| 33 | `1039` | `edit` | `(76,182,27,14)` | 是 | — | Unit information in a block / Row | — |
| 34 | `1040` | `edit` | `(130,182,27,14)` | 是 | — | Unit information in a block / Col | — |
| 35 | `-1` | `static` | `(16,185,27,8)` | 是 | Image 2 | Unit information in a block | — |
| 36 | `-1` | `static` | `(60,185,15,8)` | 是 | Row | Unit information in a block | — |
| 37 | `-1` | `static` | `(113,185,12,8)` | 是 | Col | Unit information in a block | — |
| 38 | `1041` | `edit` | `(76,199,27,14)` | 是 | — | Unit information in a block / Row | — |
| 39 | `1042` | `edit` | `(130,199,27,14)` | 是 | — | Unit information in a block / Col | — |
| 40 | `-1` | `static` | `(16,202,27,8)` | 是 | Image 3 | Unit information in a block | — |
| 41 | `-1` | `static` | `(60,202,15,8)` | 是 | Row | Unit information in a block | — |
| 42 | `-1` | `static` | `(113,202,12,8)` | 是 | Col | Unit information in a block | — |
| 43 | `1043` | `edit` | `(76,216,27,14)` | 是 | — | Unit information in a block / Row | — |
| 44 | `1044` | `edit` | `(130,216,27,14)` | 是 | — | Unit information in a block / Col | — |
| 45 | `-1` | `static` | `(16,219,27,8)` | 是 | Image 4 | Unit information in a block | — |
| 46 | `-1` | `static` | `(60,219,15,8)` | 是 | Row | Unit information in a block | — |
| 47 | `-1` | `static` | `(113,219,12,8)` | 是 | Col | Unit information in a block | — |
| 48 | `1045` | `edit` | `(76,233,27,14)` | 是 | — | Unit information in a block / Row | — |
| 49 | `1046` | `edit` | `(130,233,27,14)` | 是 | — | Unit information in a block / Col | — |
| 50 | `-1` | `static` | `(16,236,27,8)` | 是 | Image 5 | Unit information in a block | — |
| 51 | `-1` | `static` | `(60,236,15,8)` | 是 | Row | Unit information in a block | — |
| 52 | `-1` | `static` | `(113,236,12,8)` | 是 | Col | Unit information in a block | — |
| 53 | `1047` | `edit` | `(76,249,27,14)` | 是 | — | Unit information in a block / Row | — |
| 54 | `1048` | `edit` | `(130,249,27,14)` | 是 | — | Unit information in a block / Col | — |
| 55 | `-1` | `static` | `(16,252,27,8)` | 是 | Image 6 | Unit information in a block | — |
| 56 | `-1` | `static` | `(60,252,15,8)` | 是 | Row | Unit information in a block | — |
| 57 | `-1` | `static` | `(113,252,12,8)` | 是 | Col | Unit information in a block | — |
| 58 | `1049` | `edit` | `(76,266,27,14)` | 是 | — | Unit information in a block / Row | — |
| 59 | `1050` | `edit` | `(130,266,27,14)` | 是 | — | Unit information in a block / Col | — |
| 60 | `-1` | `static` | `(16,269,27,8)` | 是 | Image 7 | Unit information in a block | — |
| 61 | `-1` | `static` | `(60,269,15,8)` | 是 | Row | Unit information in a block | — |
| 62 | `-1` | `static` | `(113,269,12,8)` | 是 | Col | Unit information in a block | — |
| 63 | `1051` | `edit` | `(76,283,27,14)` | 是 | — | Unit information in a block / Row | — |
| 64 | `1052` | `edit` | `(130,283,27,14)` | 是 | — | Unit information in a block / Col | — |
| 65 | `-1` | `static` | `(16,286,27,8)` | 是 | Image 8 | Unit information in a block | — |
| 66 | `-1` | `static` | `(60,286,15,8)` | 是 | Row | Unit information in a block | — |
| 67 | `-1` | `static` | `(113,286,12,8)` | 是 | Col | Unit information in a block | — |
| 68 | `1053` | `edit` | `(76,300,27,14)` | 是 | — | Unit information in a block / Row | — |
| 69 | `1054` | `edit` | `(130,300,27,14)` | 是 | — | Unit information in a block / Col | — |
| 70 | `-1` | `static` | `(16,303,27,8)` | 是 | Image 9 | Unit information in a block | — |
| 71 | `-1` | `static` | `(60,303,15,8)` | 是 | Row | Unit information in a block | — |
| 72 | `-1` | `static` | `(113,303,12,8)` | 是 | Col | Unit information in a block | — |
| 73 | `3813` | `edit` | `(76,317,27,14)` | 是 | — | Unit information in a block / Row | — |
| 74 | `3814` | `edit` | `(129,317,27,14)` | 是 | — | Unit information in a block / Col | — |
| 75 | `-1` | `static` | `(16,320,32,8)` | 是 | Image 10 | Unit information in a block | — |
| 76 | `-1` | `static` | `(60,320,15,8)` | 是 | Row | Unit information in a block | — |
| 77 | `-1` | `static` | `(114,320,12,8)` | 是 | Col | Unit information in a block | — |
| 78 | `3815` | `edit` | `(75,334,27,14)` | 是 | — | Unit information in a block / Row | — |
| 79 | `3816` | `edit` | `(129,334,27,14)` | 是 | — | Unit information in a block / Col | — |
| 80 | `-1` | `static` | `(16,337,32,8)` | 是 | Image 11 | Unit information in a block | — |
| 81 | `-1` | `static` | `(60,337,15,8)` | 是 | Row | Unit information in a block | — |
| 82 | `-1` | `static` | `(114,337,12,8)` | 是 | Col | Unit information in a block | — |
| 83 | `1` | `button` | `(64,358,50,15)` | 是 | Close | — | — |

#### DLG `178` — 高频子对话框：`Image guide data dialog`

- **原始标题**：`Image guide data dialog` | **尺寸**：`187×237 DLU` | **控件数**：总 `39` / 可见 `39` / 隐藏 `0` | 对应 `.igd`（96 B），`Sub-Image 0–11` `Left`/`Right` 像素边界

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `-1` | `static` | `(74,12,13,8)` | 是 | Left | — | — |
| 2 | `-1` | `static` | `(133,12,18,8)` | 是 | Right | — | — |
| 3 | `1163` | `edit` | `(71,26,41,14)` | 是 | — | Sub-Image 0 | — |
| 4 | `1168` | `edit` | `(133,26,41,14)` | 是 | — | Sub-Image 0 | — |
| 5 | `3996` | `static` | `(11,28,58,8)` | 是 | Sub-Image 0 | — | — |
| 6 | `1164` | `edit` | `(71,41,41,14)` | 是 | — | Sub-Image 1 | — |
| 7 | `1169` | `edit` | `(133,41,41,14)` | 是 | — | Sub-Image 1 | — |
| 8 | `3997` | `static` | `(11,44,58,8)` | 是 | Sub-Image 1 | — | — |
| 9 | `1165` | `edit` | `(71,56,41,14)` | 是 | — | Sub-Image 2 | — |
| 10 | `1170` | `edit` | `(133,56,41,14)` | 是 | — | Sub-Image 2 | — |
| 11 | `3998` | `static` | `(11,59,58,8)` | 是 | Sub-Image 2 | — | — |
| 12 | `1166` | `edit` | `(71,71,41,14)` | 是 | — | Sub-Image 3 | — |
| 13 | `1171` | `edit` | `(133,71,41,14)` | 是 | — | Sub-Image 3 | — |
| 14 | `3999` | `static` | `(11,74,58,8)` | 是 | Sub-Image 3 | — | — |
| 15 | `1167` | `edit` | `(71,86,41,14)` | 是 | — | Sub-Image 4 | — |
| 16 | `1172` | `edit` | `(133,86,41,14)` | 是 | — | Sub-Image 4 | — |
| 17 | `4000` | `static` | `(11,89,58,8)` | 是 | Sub-Image 4 | — | — |
| 18 | `1173` | `edit` | `(71,101,41,14)` | 是 | — | Sub-Image 5 | — |
| 19 | `1180` | `edit` | `(133,101,41,14)` | 是 | — | Sub-Image 5 | — |
| 20 | `4001` | `static` | `(11,104,58,8)` | 是 | Sub-Image 5 | — | — |
| 21 | `1174` | `edit` | `(71,116,41,14)` | 是 | — | Sub-Image 6 | — |
| 22 | `1181` | `edit` | `(133,116,41,14)` | 是 | — | Sub-Image 6 | — |
| 23 | `4002` | `static` | `(11,119,58,8)` | 是 | Sub-Image 6 | — | — |
| 24 | `1175` | `edit` | `(71,131,41,14)` | 是 | — | Sub-Image 7 | — |
| 25 | `1182` | `edit` | `(133,131,41,14)` | 是 | — | Sub-Image 7 | — |
| 26 | `4003` | `static` | `(11,133,58,8)` | 是 | Sub-Image 7 | — | — |
| 27 | `1176` | `edit` | `(71,146,41,14)` | 是 | — | Sub-Image 8 | — |
| 28 | `1183` | `edit` | `(133,146,41,14)` | 是 | — | Sub-Image 8 | — |
| 29 | `4004` | `static` | `(11,149,58,8)` | 是 | Sub-Image 8 | — | — |
| 30 | `1177` | `edit` | `(71,161,41,14)` | 是 | — | Sub-Image 9 | — |
| 31 | `1184` | `edit` | `(133,161,41,14)` | 是 | — | Sub-Image 9 | — |
| 32 | `4005` | `static` | `(11,164,58,8)` | 是 | Sub-Image 9 | — | — |
| 33 | `1178` | `edit` | `(71,176,41,14)` | 是 | — | Sub-Image 10 | — |
| 34 | `1185` | `edit` | `(133,176,41,14)` | 是 | — | Sub-Image 10 | — |
| 35 | `4006` | `static` | `(11,178,58,8)` | 是 | Sub-Image 10 | — | — |
| 36 | `1179` | `edit` | `(71,191,41,14)` | 是 | — | Sub-Image 11 | — |
| 37 | `1186` | `edit` | `(133,191,41,14)` | 是 | — | Sub-Image 11 | — |
| 38 | `4007` | `static` | `(11,194,58,8)` | 是 | Sub-Image 11 | — | — |
| 39 | `1` | `button` | `(69,215,50,15)` | 是 | OK | — | — |

#### DLG `143` — 高频子对话框：`Inspection data converter`

- **原始标题**：`Inspection data converter` | **尺寸**：`640×512 DLU` | **控件数**：总 `154` / 可见 `100` / 隐藏 `54` | S/D/S-D 图像转换、腐蚀/膨胀、十字型、参考位；`DLGINIT 143` 含 `2658/2662/2663`

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `1004` | `static` | `(7,7,308,308)` | 是 | — | — | — |
| 2 | `1005` | `static` | `(325,7,308,308)` | 是 | — | — | — |
| 3 | `1007` | `button` | `(7,318,50,14)` | 是 | Load S image | — | — |
| 4 | `1010` | `button` | `(66,318,50,14)` | 是 | Reset | — | — |
| 5 | `1006` | `button` | `(212,318,103,34)` | 是 | Load S - D Image | — | — |
| 6 | `2596` | `button` | `(213,318,102,34)` | 否 | Convert image | 隐藏 | — |
| 7 | `1008` | `button` | `(325,318,50,14)` | 是 | Load D image | — | — |
| 8 | `1011` | `button` | `(387,318,50,14)` | 是 | Reset | — | — |
| 9 | `1` | `button` | `(583,321,50,14)` | 是 | Close(&X) | — | — |
| 10 | `-1` | `static` | `(7,335,37,8)` | 是 | Image size | — | — |
| 11 | `1009` | `edit` | `(84,335,110,12)` | 是 | — | Image size | — |
| 12 | `-1` | `groupbox` | `(325,338,96,157)` | 是 | Select Image | — | — |
| 13 | `1002` | `button` | `(530,341,103,13)` | 否 | Load matching parameter | 隐藏 | — |
| 14 | `3825` | `checkbox` | `(327,348,74,10)` | 是 | Reference Pos '1' | Select Image | — |
| 15 | `-1` | `static` | `(7,349,68,8)` | 是 | Total image number | — | — |
| 16 | `1641` | `edit` | `(84,349,40,12)` | 是 | — | Total image number | — |
| 17 | `1042` | `button` | `(212,355,103,35)` | 是 | Convert insp data | — | — |
| 18 | `2597` | `button` | `(213,355,102,34)` | 否 | Save converted image | 隐藏 | — |
| 19 | `1001` | `button` | `(530,355,103,13)` | 否 | Save as CAM teach image | 隐藏 | — |
| 20 | `-1` | `static` | `(327,359,15,8)` | 是 | Pad | Select Image | — |
| 21 | `-1` | `static` | `(359,359,15,8)` | 是 | PSR | Select Image | — |
| 22 | `-1` | `static` | `(391,359,24,8)` | 是 | ReInsp | Select Image | — |
| 23 | `-1` | `static` | `(7,363,65,8)` | 是 | Teach image frame | — | — |
| 24 | `1642` | `edit` | `(84,363,40,12)` | 是 | — | Teach image frame | — |
| 25 | `2680` | `groupbox` | `(426,370,207,124)` | 否 | Select Teach Data | 隐藏 | — |
| 26 | `1023` | `checkbox` | `(327,371,29,10)` | 是 | Img 0 | Select Image | — |
| 27 | `2123` | `checkbox` | `(359,371,29,10)` | 是 | Img 0 | Select Image | — |
| 28 | `3700` | `checkbox` | `(391,371,28,10)` | 是 | Img 0 | Select Image | — |
| 29 | `2699` | `static` | `(509,372,15,8)` | 是 | Item | Select Teach Data | — |
| 30 | `2700` | `static` | `(548,372,26,8)` | 是 | Erosion | Select Teach Data | — |
| 31 | `2701` | `static` | `(594,373,26,8)` | 是 | Dilation | Select Teach Data | — |
| 32 | `-1` | `static` | `(7,377,40,8)` | 是 | Total frame | — | — |
| 33 | `1643` | `edit` | `(84,377,40,12)` | 是 | — | Total frame | — |
| 34 | `1024` | `checkbox` | `(327,381,29,10)` | 是 | Img 1 | Select Image | — |
| 35 | `2124` | `checkbox` | `(359,381,29,10)` | 是 | Img 1 | Select Image | — |
| 36 | `3701` | `checkbox` | `(391,381,28,10)` | 是 | Img 1 | Select Image | — |
| 37 | `1669` | `edit` | `(545,385,31,12)` | 是 | — | Select Teach Data / Edge Line | — |
| 38 | `1672` | `edit` | `(596,385,31,12)` | 是 | — | Select Teach Data / Hole | — |
| 39 | `2679` | `checkbox` | `(433,387,43,10)` | 否 | Position | Select Teach Data ; 隐藏 | — |
| 40 | `2659` | `checkbox` | `(488,387,49,10)` | 否 | Edge Line | Select Teach Data ; 隐藏 | — |
| 41 | `1656` | `static` | `(503,387,26,8)` | 是 | TabPad | Select Teach Data | — |
| 42 | `2660` | `checkbox` | `(549,387,31,10)` | 否 | Hole | Select Teach Data ; 隐藏 | — |
| 43 | `2661` | `checkbox` | `(592,387,39,10)` | 否 | Trigger | Select Teach Data ; 隐藏 | — |
| 44 | `-1` | `static` | `(7,391,68,8)` | 是 | Inspection with PSR | — | — |
| 45 | `1648` | `edit` | `(84,391,40,12)` | 是 | — | Inspection with PSR | — |
| 46 | `1025` | `checkbox` | `(327,391,29,10)` | 是 | Img 2 | Select Image | — |
| 47 | `2125` | `checkbox` | `(359,391,29,10)` | 是 | Img 2 | Select Image | — |
| 48 | `3702` | `checkbox` | `(391,391,28,10)` | 是 | Img 2 | Select Image | — |
| 49 | `1043` | `button` | `(212,393,103,35)` | 否 | Save Teach Data (Color) | Create Hole Data ; 隐藏 | — |
| 50 | `2594` | `groupbox` | `(212,394,103,85)` | 否 | Create Hole Data | 隐藏 | — |
| 51 | `1670` | `edit` | `(545,397,31,12)` | 是 | — | Select Teach Data / TabPad | — |
| 52 | `1673` | `edit` | `(596,397,31,12)` | 是 | — | Select Teach Data / TabPad | — |
| 53 | `1657` | `static` | `(503,399,26,8)` | 是 | TabPad | Select Teach Data | — |
| 54 | `1026` | `checkbox` | `(327,401,29,10)` | 是 | Img 3 | Select Image | — |
| 55 | `2126` | `checkbox` | `(359,401,29,10)` | 是 | Img 3 | Select Image | — |
| 56 | `3703` | `checkbox` | `(391,401,28,10)` | 是 | Img 3 | Select Image | — |
| 57 | `-1` | `static` | `(7,405,64,8)` | 是 | Convert image only | — | — |
| 58 | `1649` | `edit` | `(84,405,40,12)` | 是 | — | Convert image only | — |
| 59 | `2658` | `combo` | `(462,405,38,201)` | 否 | — | 隐藏 | — |
| 60 | `2667` | `combo` | `(524,405,38,201)` | 否 | — | 隐藏 | — |
| 61 | `2673` | `combo` | `(589,405,38,201)` | 否 | — | 隐藏 | — |
| 62 | `2681` | `static` | `(433,406,27,8)` | 否 | Tab pad | Select Teach Data ; 隐藏 | — |
| 63 | `2687` | `static` | `(507,406,16,8)` | 否 | Ext1 | Select Teach Data ; 隐藏 | — |
| 64 | `2693` | `static` | `(569,406,16,8)` | 否 | Ext7 | Select Teach Data ; 隐藏 | — |
| 65 | `1195` | `button` | `(217,407,44,14)` | 否 | Open Hole | Create Hole Data ; 隐藏 | — |
| 66 | `1196` | `button` | `(265,407,44,14)` | 否 | Create Hole | Create Hole Data ; 隐藏 | — |
| 67 | `1671` | `edit` | `(545,409,31,12)` | 是 | — | Select Teach Data / TabPad | — |
| 68 | `1674` | `edit` | `(596,409,31,12)` | 是 | — | Select Teach Data / Ext7 | — |
| 69 | `1027` | `checkbox` | `(327,411,29,10)` | 是 | Img 4 | Select Image | — |
| 70 | `2127` | `checkbox` | `(359,411,29,10)` | 是 | Img 4 | Select Image | — |
| 71 | `3704` | `checkbox` | `(391,411,28,10)` | 是 | Img 4 | Select Image | — |
| 72 | `1658` | `static` | `(503,411,26,8)` | 是 | TabPad | Select Teach Data | — |
| 73 | `-1` | `static` | `(7,419,40,8)` | 是 | Finder side | — | — |
| 74 | `1681` | `edit` | `(84,419,40,12)` | 是 | — | Finder side | — |
| 75 | `2662` | `combo` | `(462,419,38,201)` | 否 | — | 隐藏 | — |
| 76 | `2668` | `combo` | `(524,419,38,201)` | 否 | — | 隐藏 | — |
| 77 | `2674` | `combo` | `(589,419,38,201)` | 否 | — | 隐藏 | — |
| 78 | `1022` | `checkbox` | `(128,420,60,10)` | 是 | CROSS TYPE | — | — |
| 79 | `1028` | `checkbox` | `(327,421,29,10)` | 是 | Img 5 | Select Image | — |
| 80 | `2128` | `checkbox` | `(359,421,29,10)` | 是 | Img 5 | Select Image | — |
| 81 | `3705` | `checkbox` | `(391,421,28,10)` | 是 | Img 5 | Select Image | — |
| 82 | `2682` | `static` | `(433,421,14,8)` | 否 | Pad | Select Teach Data ; 隐藏 | — |
| 83 | `2688` | `static` | `(507,421,16,8)` | 否 | Ext2 | Select Teach Data ; 隐藏 | — |
| 84 | `1665` | `edit` | `(545,421,31,12)` | 是 | — | Select Teach Data / TabPad | — |
| 85 | `2694` | `static` | `(569,421,16,8)` | 否 | Ext8 | Select Teach Data ; 隐藏 | — |
| 86 | `1675` | `edit` | `(596,421,31,12)` | 是 | — | Select Teach Data / Ext8 | — |
| 87 | `1659` | `static` | `(503,423,26,8)` | 是 | TabPad | Select Teach Data | — |
| 88 | `2590` | `radio` | `(216,428,64,10)` | 否 | Laser Via Hole | Create Hole Data ; 隐藏 | — |
| 89 | `1029` | `checkbox` | `(327,431,29,10)` | 是 | Img 6 | Select Image | — |
| 90 | `2129` | `checkbox` | `(359,431,29,10)` | 是 | Img 6 | Select Image | — |
| 91 | `3706` | `checkbox` | `(391,431,28,10)` | 是 | Img 6 | Select Image | — |
| 92 | `2663` | `combo` | `(462,433,38,201)` | 否 | — | 隐藏 | — |
| 93 | `2669` | `combo` | `(524,433,38,201)` | 否 | — | 隐藏 | — |
| 94 | `1666` | `edit` | `(545,433,31,12)` | 是 | — | Select Teach Data / TabPad | — |
| 95 | `2675` | `combo` | `(589,433,38,201)` | 否 | — | 隐藏 | — |
| 96 | `1676` | `edit` | `(596,433,31,12)` | 是 | — | Select Teach Data / Ext9 | — |
| 97 | `1644` | `edit` | `(103,435,40,12)` | 是 | — | Target teach image frame | — |
| 98 | `2683` | `static` | `(433,435,25,8)` | 否 | Ground | Select Teach Data ; 隐藏 | — |
| 99 | `1660` | `static` | `(503,435,26,8)` | 是 | TabPad | Select Teach Data | — |
| 100 | `2689` | `static` | `(507,435,16,8)` | 否 | Ext3 | Select Teach Data ; 隐藏 | — |
| 101 | `2695` | `static` | `(569,435,16,8)` | 否 | Ext9 | Select Teach Data ; 隐藏 | — |
| 102 | `-1` | `static` | `(7,437,86,8)` | 是 | Target teach image frame | — | — |
| 103 | `2591` | `radio` | `(216,438,43,10)` | 否 | Via Hole | Create Hole Data ; 隐藏 | — |
| 104 | `1030` | `checkbox` | `(327,441,29,10)` | 是 | Img 7 | Select Image | — |
| 105 | `2130` | `checkbox` | `(359,441,29,10)` | 是 | Img 7 | Select Image | — |
| 106 | `3707` | `checkbox` | `(391,441,28,10)` | 是 | Img 7 | Select Image | — |
| 107 | `1667` | `edit` | `(545,445,31,12)` | 是 | — | Select Teach Data / TabPad | — |
| 108 | `1677` | `edit` | `(596,445,31,12)` | 是 | — | Select Teach Data / Ext10 | — |
| 109 | `2664` | `combo` | `(462,447,38,201)` | 否 | — | 隐藏 | — |
| 110 | `1661` | `static` | `(503,447,26,8)` | 是 | TabPad | Select Teach Data | — |
| 111 | `2670` | `combo` | `(524,447,38,201)` | 否 | — | 隐藏 | — |
| 112 | `2676` | `combo` | `(589,447,38,201)` | 否 | — | 隐藏 | — |
| 113 | `2592` | `radio` | `(216,448,82,10)` | 否 | Laser Via && Via Hole | Create Hole Data ; 隐藏 | — |
| 114 | `2684` | `static` | `(433,449,16,8)` | 否 | Hole | Select Teach Data ; 隐藏 | — |
| 115 | `2690` | `static` | `(507,449,16,8)` | 否 | Ext4 | Select Teach Data ; 隐藏 | — |
| 116 | `2696` | `static` | `(569,449,20,8)` | 否 | Ext10 | Select Teach Data ; 隐藏 | — |
| 117 | `1031` | `checkbox` | `(327,451,29,10)` | 是 | Img 8 | Select Image | — |
| 118 | `2131` | `checkbox` | `(359,451,29,10)` | 是 | Img 8 | Select Image | — |
| 119 | `3708` | `checkbox` | `(391,451,28,10)` | 是 | Img 8 | Select Image | — |
| 120 | `1668` | `edit` | `(545,457,31,12)` | 是 | — | Select Teach Data / TabPad | — |
| 121 | `1678` | `edit` | `(596,457,31,12)` | 是 | — | Select Teach Data / Ext11 | — |
| 122 | `2593` | `edit` | `(251,458,23,12)` | 否 | — | Create Hole Data / Filter : ; 隐藏 | — |
| 123 | `1662` | `static` | `(503,459,26,8)` | 是 | TabPad | Select Teach Data | — |
| 124 | `2595` | `static` | `(226,460,24,8)` | 否 | Filter : | Create Hole Data ; 隐藏 | — |
| 125 | `3718` | `checkbox` | `(327,461,29,10)` | 是 | Img 9 | Select Image | — |
| 126 | `3719` | `checkbox` | `(359,461,29,10)` | 是 | Img 9 | Select Image | — |
| 127 | `3720` | `checkbox` | `(391,461,29,10)` | 是 | Img 9 | Select Image | — |
| 128 | `2665` | `combo` | `(462,461,38,201)` | 否 | — | 隐藏 | — |
| 129 | `2671` | `combo` | `(524,461,38,201)` | 否 | — | 隐藏 | — |
| 130 | `2677` | `combo` | `(589,461,38,201)` | 否 | — | 隐藏 | — |
| 131 | `2685` | `static` | `(433,464,17,8)` | 否 | Land | Select Teach Data ; 隐藏 | — |
| 132 | `2691` | `static` | `(507,464,16,8)` | 否 | Ext5 | Select Teach Data ; 隐藏 | — |
| 133 | `2697` | `static` | `(569,464,20,8)` | 否 | Ext11 | Select Teach Data ; 隐藏 | — |
| 134 | `1020` | `edit` | `(545,469,31,12)` | 是 | — | Select Teach Data / TabPad | — |
| 135 | `1679` | `edit` | `(596,469,31,12)` | 是 | — | Select Teach Data / TabPad | — |
| 136 | `3819` | `checkbox` | `(327,471,29,10)` | 是 | Img10 | Select Image | — |
| 137 | `3820` | `checkbox` | `(359,471,29,10)` | 是 | Img10 | Select Image | — |
| 138 | `3821` | `checkbox` | `(391,471,29,10)` | 是 | Img10 | Select Image | — |
| 139 | `1663` | `static` | `(503,471,26,8)` | 是 | TabPad | Select Teach Data | — |
| 140 | `-1` | `static` | `(7,472,58,8)` | 是 | Target data path : | — | — |
| 141 | `2666` | `combo` | `(462,475,38,201)` | 否 | — | 隐藏 | — |
| 142 | `2672` | `combo` | `(524,475,38,201)` | 否 | — | 隐藏 | — |
| 143 | `2678` | `combo` | `(589,475,38,201)` | 否 | — | 隐藏 | — |
| 144 | `2686` | `static` | `(433,477,29,8)` | 否 | Ground1 | Select Teach Data ; 隐藏 | — |
| 145 | `2692` | `static` | `(507,477,16,8)` | 否 | Ext6 | Select Teach Data ; 隐藏 | — |
| 146 | `2698` | `static` | `(569,477,20,8)` | 否 | Ext12 | Select Teach Data ; 隐藏 | — |
| 147 | `3822` | `checkbox` | `(327,481,29,10)` | 是 | Img11 | Select Image | — |
| 148 | `3823` | `checkbox` | `(359,481,29,10)` | 是 | Img11 | Select Image | — |
| 149 | `3824` | `checkbox` | `(391,481,29,10)` | 是 | Img11 | Select Image | — |
| 150 | `1021` | `edit` | `(545,481,31,12)` | 是 | — | Select Teach Data / TabPad | — |
| 151 | `1680` | `edit` | `(596,481,31,12)` | 是 | — | Select Teach Data / TabPad | — |
| 152 | `1664` | `static` | `(503,483,26,8)` | 是 | TabPad | Select Teach Data | — |
| 153 | `1689` | `edit` | `(87,484,196,14)` | 是 | — | — | — |
| 154 | `1688` | `edit` | `(18,485,66,12)` | 是 | — | — | — |

#### DLG `296` — 高频子对话框：`Illumination Calibration Setting`

- **原始标题**：`Illumination Calibration Setting` | **尺寸**：`390×453 DLU` | **控件数**：总 `39` / 可见 `39` / 隐藏 `0` | `Pad`/`PSR` 各 5 阶 `Stage 1–5`、`Bright Pxl` 与 `Reset`

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `2281` | `static` | `(0,0,390,339)` | 是 | — | — | — |
| 2 | `-1` | `groupbox` | `(24,348,162,98)` | 是 | Pad | — | — |
| 3 | `-1` | `groupbox` | `(203,348,162,98)` | 是 | PSR | — | — |
| 4 | `2286` | `button` | `(311,358,44,16)` | 是 | Reset | PSR | — |
| 5 | `2288` | `edit` | `(260,359,40,13)` | 是 | — | PSR | — |
| 6 | `2285` | `button` | `(133,360,44,16)` | 是 | Reset | Pad | — |
| 7 | `2287` | `edit` | `(79,361,40,14)` | 是 | — | Pad | — |
| 8 | `2284` | `radio` | `(216,361,34,10)` | 是 | Psr | PSR | — |
| 9 | `2283` | `radio` | `(34,362,29,10)` | 是 | Pad | Pad | — |
| 10 | `-1` | `static` | `(216,378,30,10)` | 是 | Stage 1 | PSR | — |
| 11 | `2279` | `edit` | `(261,378,40,12)` | 是 | — | PSR / Stage 1 | — |
| 12 | `1028` | `checkbox` | `(311,378,48,10)` | 是 | Bright Pxl | PSR | — |
| 13 | `-1` | `static` | `(34,379,30,10)` | 是 | Stage 1 | Pad | — |
| 14 | `2274` | `edit` | `(79,379,40,12)` | 是 | — | Pad / Stage 1 | — |
| 15 | `1022` | `checkbox` | `(134,379,48,10)` | 是 | Bright Pxl | Pad | — |
| 16 | `2280` | `edit` | `(261,390,40,12)` | 是 | — | PSR / Stage 2 | — |
| 17 | `1029` | `checkbox` | `(311,390,48,10)` | 是 | Bright Pxl | PSR | — |
| 18 | `2275` | `edit` | `(79,391,40,12)` | 是 | — | Pad / Stage 2 | — |
| 19 | `1023` | `checkbox` | `(134,391,48,10)` | 是 | Bright Pxl | Pad | — |
| 20 | `-1` | `static` | `(216,391,30,10)` | 是 | Stage 2 | PSR | — |
| 21 | `-1` | `static` | `(34,392,30,10)` | 是 | Stage 2 | Pad | — |
| 22 | `1020` | `edit` | `(261,402,40,12)` | 是 | — | PSR / Stage 3 | — |
| 23 | `1030` | `checkbox` | `(311,402,48,10)` | 是 | Bright Pxl | PSR | — |
| 24 | `2276` | `edit` | `(79,403,40,12)` | 是 | — | Pad / Stage 3 | — |
| 25 | `1024` | `checkbox` | `(134,403,48,10)` | 是 | Bright Pxl | Pad | — |
| 26 | `-1` | `static` | `(34,404,30,10)` | 是 | Stage 3 | Pad | — |
| 27 | `-1` | `static` | `(216,404,30,10)` | 是 | Stage 3 | PSR | — |
| 28 | `1021` | `edit` | `(261,414,40,12)` | 是 | — | PSR / Stage 4 | — |
| 29 | `1031` | `checkbox` | `(311,414,48,10)` | 是 | Bright Pxl | PSR | — |
| 30 | `2277` | `edit` | `(79,415,40,12)` | 是 | — | Pad / Stage 4 | — |
| 31 | `1025` | `checkbox` | `(134,415,48,10)` | 是 | Bright Pxl | Pad | — |
| 32 | `-1` | `static` | `(34,416,30,10)` | 是 | Stage 4 | Pad | — |
| 33 | `-1` | `static` | `(216,416,30,10)` | 是 | Stage 4 | PSR | — |
| 34 | `1027` | `edit` | `(261,426,40,12)` | 是 | — | PSR / Stage 5 | — |
| 35 | `1032` | `checkbox` | `(311,426,48,10)` | 是 | Bright Pxl | PSR | — |
| 36 | `2278` | `edit` | `(79,427,40,12)` | 是 | — | Pad / Stage 5 | — |
| 37 | `1026` | `checkbox` | `(134,427,48,10)` | 是 | Bright Pxl | Pad | — |
| 38 | `-1` | `static` | `(216,428,30,10)` | 是 | Stage 5 | PSR | — |
| 39 | `-1` | `static` | `(34,429,30,10)` | 是 | Stage 5 | Pad | — |

#### DLG `334` — 高频子对话框：`Mask Modifier`

- **原始标题**：`Mask Modifier` | **尺寸**：`166×75 DLU` | **控件数**：总 `11` / 可见 `11` / 隐藏 `0` | `Bright Mask`/`Dark Mask`、`Draw`/`Modify`、`Laser Viahole`/`ViaHole`

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `2650` | `button` | `(109,7,50,12)` | 是 | Draw | — | — |
| 2 | `2647` | `combo` | `(56,9,48,119)` | 是 | — | — | — |
| 3 | `-1` | `static` | `(7,10,38,8)` | 是 | Bright Mask | — | — |
| 4 | `2649` | `button` | `(109,24,50,12)` | 是 | Modify | — | — |
| 5 | `2648` | `combo` | `(56,25,48,138)` | 是 | — | — | — |
| 6 | `-1` | `static` | `(7,26,42,8)` | 是 | Dark Mask | — | — |
| 7 | `-1` | `groupbox` | `(7,40,152,28)` | 是 | Paint Hole | — | — |
| 8 | `2788` | `edit` | `(65,51,20,12)` | 是 | — | Paint Hole / Laser Viahole : | — |
| 9 | `2789` | `edit` | `(134,51,20,12)` | 是 | — | Paint Hole / ViaHole : | — |
| 10 | `-1` | `static` | `(12,53,50,8)` | 是 | Laser Viahole : | Paint Hole | — |
| 11 | `-1` | `static` | `(100,53,29,8)` | 是 | ViaHole : | Paint Hole | — |

#### DLG `360` — 高频子对话框：`Image Processing Dlg`

- **原始标题**：`Image Processing Dlg` | **尺寸**：`128×152 DLU` | **控件数**：总 `10` / 可见 `10` / 隐藏 `0` | `Shift`/`Mirror`/`Flip`/`Median`/`Rotation` 预处理

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `2823` | `edit` | `(14,7,40,14)` | 是 | — | — | — |
| 2 | `2824` | `edit` | `(64,7,40,14)` | 是 | — | — | — |
| 3 | `2825` | `button` | `(36,27,50,14)` | 是 | Shift | — | — |
| 4 | `2826` | `button` | `(36,43,50,14)` | 是 | Mirror | — | — |
| 5 | `1002` | `button` | `(36,59,50,14)` | 是 | Flip | — | — |
| 6 | `1006` | `button` | `(36,75,50,14)` | 是 | Median | — | — |
| 7 | `2827` | `edit` | `(13,98,40,14)` | 是 | — | — | — |
| 8 | `1007` | `button` | `(60,98,50,14)` | 是 | Rotation | — | — |
| 9 | `1` | `button` | `(12,131,50,14)` | 是 | OK | — | — |
| 10 | `2` | `button` | `(62,131,50,14)` | 是 | Cancel | — | — |

#### DLG `270` — 高频子对话框：`Teach table`

- **原始标题**：`Teach table` | **尺寸**：`369×304 DLU` | **控件数**：总 `71` / 可见 `69` / 隐藏 `2` | 示教结果汇总表，由 `Teach (111)` `T. table (1721)` 打开

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `1722` | `radio` | `(7,7,90,10)` | 是 | Item 0 | — | — |
| 2 | `1050` | `radio` | `(102,7,90,10)` | 是 | Item 5 | — | — |
| 3 | `1195` | `button` | `(199,7,50,11)` | 是 | Update | — | — |
| 4 | `1737` | `button` | `(253,7,50,11)` | 是 | Move up | — | — |
| 5 | `1749` | `button` | `(310,7,50,11)` | 是 | Write to file | — | — |
| 6 | `1723` | `radio` | `(7,17,90,10)` | 是 | Item 1 | — | — |
| 7 | `1051` | `radio` | `(102,17,90,10)` | 是 | Item 6 | — | — |
| 8 | `1736` | `button` | `(199,18,50,11)` | 是 | Delete | — | — |
| 9 | `1738` | `button` | `(253,18,50,11)` | 是 | Move down | — | — |
| 10 | `1043` | `button` | `(310,18,50,11)` | 是 | Read from file | — | — |
| 11 | `1724` | `radio` | `(7,27,90,10)` | 是 | Item 2 | — | — |
| 12 | `1052` | `radio` | `(102,27,90,10)` | 是 | Item 7 | — | — |
| 13 | `1042` | `button` | `(199,29,50,11)` | 否 | Batch item | 隐藏 | — |
| 14 | `1750` | `button` | `(253,29,50,11)` | 否 | Batch all items | 隐藏 | — |
| 15 | `1740` | `button` | `(310,29,50,11)` | 是 | Clean up | — | — |
| 16 | `1725` | `radio` | `(7,37,90,10)` | 是 | Item 3 | — | — |
| 17 | `1053` | `radio` | `(102,37,90,10)` | 是 | Item 8 | — | — |
| 18 | `1002` | `button` | `(310,42,50,11)` | 是 | Action | — | — |
| 19 | `1741` | `edit` | `(253,43,40,12)` | 是 | — | Command ID | — |
| 20 | `-1` | `static` | `(199,45,43,8)` | 是 | Command ID | — | — |
| 21 | `1049` | `radio` | `(7,47,90,10)` | 是 | Item 4 | — | — |
| 22 | `1742` | `static` | `(7,59,355,90)` | 是 | — | — | — |
| 23 | `1720` | `listview` | `(36,59,79,62)` | 是 | List1 | — | — |
| 24 | `1721` | `listview` | `(86,59,79,62)` | 是 | List1 | — | — |
| 25 | `1745` | `listview` | `(140,59,79,62)` | 是 | List1 | — | — |
| 26 | `1729` | `listview` | `(93,66,79,62)` | 是 | List1 | — | — |
| 27 | `1746` | `listview` | `(147,66,79,62)` | 是 | List1 | — | — |
| 28 | `1743` | `listview` | `(100,73,79,62)` | 是 | List1 | — | — |
| 29 | `1747` | `listview` | `(154,73,79,62)` | 是 | List1 | — | — |
| 30 | `1744` | `listview` | `(107,80,79,62)` | 是 | List1 | — | — |
| 31 | `1748` | `listview` | `(161,80,79,62)` | 是 | List1 | — | — |
| 32 | `-1` | `groupbox` | `(7,148,249,149)` | 是 | — | — | — |
| 33 | `-1` | `groupbox` | `(255,148,107,149)` | 是 | — | — | — |
| 34 | `1735` | `button` | `(17,156,50,14)` | 是 | EBGV | (unnamed group) | — |
| 35 | `1003` | `button` | `(73,156,50,14)` | 是 | Create mask | (unnamed group) | — |
| 36 | `1006` | `button` | `(257,156,25,14)` | 是 | BVH | (unnamed group) | — |
| 37 | `1007` | `button` | `(283,156,25,14)` | 是 | DVH | (unnamed group) | — |
| 38 | `1008` | `button` | `(309,156,25,14)` | 是 | BLVH | (unnamed group) | — |
| 39 | `1009` | `button` | `(335,156,25,14)` | 是 | DLVH | (unnamed group) | — |
| 40 | `1739` | `edit` | `(60,175,40,12)` | 是 | — | (unnamed group) / Group ID | — |
| 41 | `1727` | `edit` | `(185,175,32,12)` | 是 | — | (unnamed group) / Min width | — |
| 42 | `1022` | `checkbox` | `(121,176,47,10)` | 是 | Min width | (unnamed group) | — |
| 43 | `-1` | `static` | `(19,177,30,8)` | 是 | Group ID | (unnamed group) | — |
| 44 | `1728` | `edit` | `(294,178,40,12)` | 是 | — | (unnamed group) | — |
| 45 | `1726` | `edit` | `(185,187,32,12)` | 是 | — | (unnamed group) / Fix line | — |
| 46 | `1023` | `checkbox` | `(121,188,40,10)` | 是 | Fix line | (unnamed group) | — |
| 47 | `1024` | `checkbox` | `(121,200,46,10)` | 是 | Same GV | (unnamed group) | — |
| 48 | `1752` | `button` | `(259,208,50,14)` | 是 | Change pxls | (unnamed group) | — |
| 49 | `1188` | `edit` | `(60,211,40,12)` | 是 | — | (unnamed group) / Threshold | — |
| 50 | `1025` | `checkbox` | `(121,212,49,10)` | 是 | Box teach | (unnamed group) | — |
| 51 | `-1` | `static` | `(19,213,34,8)` | 是 | Threshold | (unnamed group) | — |
| 52 | `1654` | `edit` | `(60,223,40,12)` | 是 | — | (unnamed group) / Erosion | — |
| 53 | `1026` | `checkbox` | `(121,224,55,10)` | 是 | Bright mask | (unnamed group) | — |
| 54 | `-1` | `static` | `(19,225,26,8)` | 是 | Erosion | (unnamed group) | — |
| 55 | `1753` | `edit` | `(284,229,25,12)` | 是 | — | (unnamed group) / From | — |
| 56 | `1754` | `edit` | `(335,229,25,12)` | 是 | — | (unnamed group) / To | — |
| 57 | `-1` | `static` | `(263,231,18,8)` | 是 | From | (unnamed group) | — |
| 58 | `-1` | `static` | `(318,231,9,8)` | 是 | To | (unnamed group) | — |
| 59 | `1655` | `edit` | `(60,235,40,12)` | 是 | — | (unnamed group) / Dilation | — |
| 60 | `1027` | `checkbox` | `(121,236,49,10)` | 是 | Strip level | (unnamed group) | — |
| 61 | `-1` | `static` | `(19,237,26,8)` | 是 | Dilation | (unnamed group) | — |
| 62 | `1751` | `checkbox` | `(19,248,81,10)` | 是 | Exp EdgeLine | (unnamed group) | — |
| 63 | `1028` | `checkbox` | `(121,248,73,10)` | 是 | Reserve skeleton | (unnamed group) | — |
| 64 | `1730` | `edit` | `(185,259,32,12)` | 是 | — | (unnamed group) / Erode from 255 | — |
| 65 | `1029` | `checkbox` | `(121,260,60,10)` | 是 | Erode from 255 | (unnamed group) | — |
| 66 | `1731` | `edit` | `(185,271,32,12)` | 是 | — | (unnamed group) / Size check | — |
| 67 | `1732` | `edit` | `(221,271,32,12)` | 是 | — | (unnamed group) / Size check | — |
| 68 | `1030` | `checkbox` | `(121,272,51,10)` | 是 | Size check | (unnamed group) | — |
| 69 | `1733` | `edit` | `(185,283,32,12)` | 是 | — | (unnamed group) / By size | — |
| 70 | `1734` | `edit` | `(221,283,32,12)` | 是 | — | (unnamed group) / By size | — |
| 71 | `1031` | `checkbox` | `(121,284,41,10)` | 是 | By size | (unnamed group) | — |

#### DLG `116` — 高频子对话框：`TCP connect data`

- **原始标题**：`TCP connect data` | **尺寸**：`186×199 DLU` | **控件数**：总 `31` / 可见 `31` / 隐藏 `0` | Handler/Buddy IP 与端口配置（注意原模板 `1022` x=273 超出 186 DLU；`Save && close` 为字面 `&`）

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `1173` | `edit` | `(77,7,40,14)` | 是 | — | PCs for this cam | — |
| 2 | `-1` | `static` | `(7,10,54,8)` | 是 | PCs for this cam | — | — |
| 3 | `1174` | `edit` | `(77,27,40,14)` | 是 | — | Cam ID | — |
| 4 | `-1` | `static` | `(7,30,25,8)` | 是 | Cam ID | — | — |
| 5 | `1175` | `edit` | `(77,47,40,14)` | 是 | — | PC ID | — |
| 6 | `-1` | `static` | `(7,50,19,8)` | 是 | PC ID | — | — |
| 7 | `1013` | `edit` | `(77,67,19,14)` | 是 | — | Handler IP | — |
| 8 | `1019` | `edit` | `(97,67,6,14)` | 是 | — | Handler IP | — |
| 9 | `1014` | `edit` | `(104,67,19,14)` | 是 | — | Handler IP | — |
| 10 | `1018` | `edit` | `(124,67,6,14)` | 是 | — | Handler IP | — |
| 11 | `1015` | `edit` | `(131,67,19,14)` | 是 | — | — | — |
| 12 | `1017` | `edit` | `(150,67,6,14)` | 是 | — | — | — |
| 13 | `1016` | `edit` | `(158,67,19,14)` | 是 | — | — | — |
| 14 | `-1` | `static` | `(7,70,35,8)` | 是 | Handler IP | — | — |
| 15 | `1022` | `checkbox` | `(273,82,50,10)` | 是 | Auto close | — | — |
| 16 | `1001` | `edit` | `(77,87,46,14)` | 是 | — | Handler Port Number | — |
| 17 | `-1` | `static` | `(7,90,69,8)` | 是 | Handler Port Number | — | — |
| 18 | `2123` | `checkbox` | `(6,112,65,10)` | 是 | Use 4 cameras | (unnamed group) | — |
| 19 | `-1` | `groupbox` | `(0,113,186,58)` | 是 | — | — | — |
| 20 | `1020` | `edit` | `(77,130,19,14)` | 是 | — | (unnamed group) / Buddy IP | — |
| 21 | `1027` | `edit` | `(97,130,6,14)` | 是 | — | (unnamed group) / Buddy IP | — |
| 22 | `1021` | `edit` | `(104,130,19,14)` | 是 | — | (unnamed group) / Buddy IP | — |
| 23 | `1026` | `edit` | `(124,130,6,14)` | 是 | — | (unnamed group) | — |
| 24 | `1023` | `edit` | `(131,130,19,14)` | 是 | — | (unnamed group) | — |
| 25 | `1025` | `edit` | `(150,130,6,14)` | 是 | — | (unnamed group) | — |
| 26 | `1024` | `edit` | `(158,130,19,14)` | 是 | — | (unnamed group) | — |
| 27 | `-1` | `static` | `(7,133,31,8)` | 是 | Buddy IP | (unnamed group) | — |
| 28 | `1002` | `edit` | `(77,148,46,14)` | 是 | — | (unnamed group) / Buddy Port Number | — |
| 29 | `-1` | `static` | `(7,151,65,8)` | 是 | Buddy Port Number | (unnamed group) | — |
| 30 | `1` | `button` | `(36,177,50,15)` | 是 | Save && close | — | — |
| 31 | `2` | `button` | `(97,178,50,14)` | 是 | Close | — | — |

#### DLG `134` — 高频子对话框：`TCP log dialog`

- **原始标题**：`TCP log dialog` | **尺寸**：`215×259 DLU` | **控件数**：总 `6` / 可见 `6` / 隐藏 `0` | 接收日志、`Enabled`、`Check network`、`Clear`、`Close`

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `-1` | `static` | `(14,14,93,12)` | 是 | Received messages | — | — |
| 2 | `1022` | `checkbox` | `(158,14,43,10)` | 是 | Enabled | — | — |
| 3 | `1035` | `edit` | `(14,31,187,198)` | 是 | — | — | — |
| 4 | `1042` | `button` | `(7,236,54,15)` | 是 | Check network | — | — |
| 5 | `1036` | `button` | `(84,236,50,15)` | 是 | Clear | — | — |
| 6 | `1` | `button` | `(157,236,50,15)` | 是 | Close | — | — |

#### DLG `262` — 高频子对话框：`RS-232 Comm window`

- **原始标题**：`RS-232 Comm window` | **尺寸**：`243×322 DLU` | **控件数**：总 `15` / 可见 `15` / 隐藏 `0` | 光源串口启动/抓拍命令、保存/下发端口与命令延时

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `-1` | `groupbox` | `(7,7,229,84)` | 是 | Commands on snap image | — | — |
| 2 | `-1` | `static` | `(15,20,39,8)` | 是 | Pad imaging | Commands on snap image | — |
| 3 | `-1` | `static` | `(130,20,40,8)` | 是 | PSR imaging | Commands on snap image | — |
| 4 | `1697` | `edit` | `(11,34,107,53)` | 是 | — | Commands on snap image | — |
| 5 | `1698` | `edit` | `(125,34,107,53)` | 是 | — | Commands on snap image | — |
| 6 | `-1` | `static` | `(7,98,71,8)` | 是 | Commands on startup | — | — |
| 7 | `1695` | `edit` | `(7,111,229,99)` | 是 | — | — | — |
| 8 | `1007` | `button` | `(7,214,229,18)` | 是 | Save contents | — | — |
| 9 | `1008` | `button` | `(7,233,229,18)` | 是 | Write contents to port | — | — |
| 10 | `1696` | `edit` | `(48,261,149,14)` | 是 | — | Command : | — |
| 11 | `1042` | `button` | `(201,261,35,14)` | 是 | Write | — | — |
| 12 | `-1` | `static` | `(7,264,38,8)` | 是 | Command : | — | — |
| 13 | `2172` | `edit` | `(122,281,40,12)` | 是 | — | Command delay | — |
| 14 | `-1` | `static` | `(57,284,52,8)` | 是 | Command delay | — | — |
| 15 | `1002` | `button` | `(97,301,50,14)` | 是 | Close | — | — |

#### DLG `243` — 高频子对话框：`Parameter sync. window`

- **原始标题**：`Parameter sync. window` | **尺寸**：`219×76 DLU` | **控件数**：总 `5` / 可见 `5` / 隐藏 `0` | 示例路径已脱敏为 `\\ST01\Workspace\Data`

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `1545` | `edit` | `(65,7,147,12)` | 是 | — | Path of buddy | — |
| 2 | `-1` | `static` | `(7,9,46,8)` | 是 | Path of buddy | — | — |
| 3 | `-1` | `static` | `(16,33,94,8)` | 是 | Ex) \\ST01\Workspace\Data | — | — |
| 4 | `1042` | `button` | `(55,55,50,14)` | 是 | Synchronize | — | — |
| 5 | `1` | `button` | `(115,55,50,14)` | 是 | Close | — | — |

#### DLG `173` — 高频子对话框：`Defect priority window`

- **原始标题**：`Defect priority window` | **尺寸**：`230×190 DLU` | **控件数**：总 `46` / 可见 `46` / 隐藏 `0` | 14 级缺陷优先级代码表 `1/a..14/n`

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `-1` | `static` | `(10,5,25,8)` | 是 | Priority | — | — |
| 2 | `-1` | `static` | `(45,5,18,8)` | 是 | Code | — | — |
| 3 | `-1` | `static` | `(75,5,42,8)` | 是 | Defect name | — | — |
| 4 | `-1` | `static` | `(10,20,8,8)` | 是 | 1 | — | — |
| 5 | `-1` | `static` | `(45,20,8,8)` | 是 | a | — | — |
| 6 | `-1` | `static` | `(75,20,18,8)` | 是 | Short | — | — |
| 7 | `-1` | `static` | `(10,30,8,8)` | 是 | 2 | — | — |
| 8 | `-1` | `static` | `(45,30,8,8)` | 是 | b | — | — |
| 9 | `-1` | `static` | `(75,30,67,8)` | 是 | Pit, discolor, scratch | — | — |
| 10 | `-1` | `static` | `(10,40,8,8)` | 是 | 3 | — | — |
| 11 | `-1` | `static` | `(45,40,8,8)` | 是 | c | — | — |
| 12 | `-1` | `static` | `(75,40,78,8)` | 是 | Missing metal on finger | — | — |
| 13 | `-1` | `static` | `(10,50,8,8)` | 是 | 4 | — | — |
| 14 | `-1` | `static` | `(45,50,8,8)` | 是 | d | — | — |
| 15 | `-1` | `static` | `(75,50,78,8)` | 是 | Shrinkage(over etching) | — | — |
| 16 | `-1` | `static` | `(10,60,8,8)` | 是 | 5 | — | — |
| 17 | `-1` | `static` | `(45,60,8,8)` | 是 | e | — | — |
| 18 | `-1` | `static` | `(75,60,34,8)` | 是 | No plating | — | — |
| 19 | `-1` | `static` | `(10,70,8,8)` | 是 | 6 | — | — |
| 20 | `-1` | `static` | `(45,70,8,8)` | 是 | f | — | — |
| 21 | `-1` | `static` | `(75,70,144,8)` | 是 | Missing SR, SR foreign material, SR scratch | — | — |
| 22 | `-1` | `static` | `(10,80,8,8)` | 是 | 7 | — | — |
| 23 | `-1` | `static` | `(45,80,8,8)` | 是 | g | — | — |
| 24 | `-1` | `static` | `(75,80,42,8)` | 是 | Pattern open | — | — |
| 25 | `-1` | `static` | `(10,90,8,8)` | 是 | 8 | — | — |
| 26 | `-1` | `static` | `(45,90,8,8)` | 是 | h | — | — |
| 27 | `-1` | `static` | `(75,90,126,8)` | 是 | Missing or excessive metal on pattern | — | — |
| 28 | `-1` | `static` | `(10,100,8,8)` | 是 | 9 | — | — |
| 29 | `-1` | `static` | `(45,100,8,8)` | 是 | i | — | — |
| 30 | `-1` | `static` | `(75,100,70,8)` | 是 | Missing through hole | — | — |
| 31 | `-1` | `static` | `(10,110,9,8)` | 是 | 10 | — | — |
| 32 | `-1` | `static` | `(45,110,8,8)` | 是 | j | — | — |
| 33 | `-1` | `static` | `(75,110,60,8)` | 是 | Through hole shift | — | — |
| 34 | `-1` | `static` | `(10,120,9,8)` | 是 | 11 | — | — |
| 35 | `-1` | `static` | `(45,120,8,8)` | 是 | k | — | — |
| 36 | `-1` | `static` | `(75,120,79,8)` | 是 | Pin hole on wide pattern | — | — |
| 37 | `-1` | `static` | `(10,130,9,8)` | 是 | 12 | — | — |
| 38 | `-1` | `static` | `(45,130,8,8)` | 是 | l | — | — |
| 39 | `-1` | `static` | `(75,130,30,8)` | 是 | SR crack | — | — |
| 40 | `-1` | `static` | `(10,140,9,8)` | 是 | 13 | — | — |
| 41 | `-1` | `static` | `(45,140,8,8)` | 是 | m | — | — |
| 42 | `-1` | `static` | `(75,140,52,8)` | 是 | Solder ball shift | — | — |
| 43 | `-1` | `static` | `(10,150,9,8)` | 是 | 14 | — | — |
| 44 | `-1` | `static` | `(45,150,8,8)` | 是 | n | — | — |
| 45 | `-1` | `static` | `(75,150,62,8)` | 是 | SPM position error | — | — |
| 46 | `1` | `button` | `(91,169,50,15)` | 是 | Close | — | — |

#### DLG `216` — 高频子对话框：`SPC dlg`

- **原始标题**：`SPC dlg` | **尺寸**：`226×243 DLU` | **控件数**：总 `2` / 可见 `2` / 隐藏 `0` | 统计过程控制列表视图（`List1`, ID `1226`）

| 序号 | ctrl_id | 类型 | DLU `(x,y,w,h)` | 可见 | 原标签/文本（已脱敏） | 所属分组 / 语义提示 | 单位 |
|---:|---:|---|---|:---:|---|---|---|
| 1 | `1226` | `listview` | `(7,7,212,207)` | 是 | List1 | — | — |
| 2 | `1` | `button` | `(88,222,50,15)` | 是 | Close | — | — |

## 附录 F：全量 `82` 菜单项 + `33` 工具栏按钮 + 附加命令处理器净室行为矩阵

> **数据来源**：`menu.json`（7 顶层 / 82 叶）、`toolbars.json`（`128`/`190`/`193`/`194`/`195`）、`strings.json`（108 项）、`korean_ui_strings.json`（原生 `.rdata` 韩文基线）与 #34/#37 动态实测记录。  
> **语言诚实声明**：仅 `8` 项动作存在基线 `.rdata` 原生韩文标签（已优先标注并附英文 RC ID）；其余 `.rc` 项原生均为英文 ASCII，绝不编造韩文。**证据分级**：`实测验证` / `资源核验+静态映射` / `资源核验+语义推断` / `仅资源核验`（未核验细节不杜撰）。

#### 第一部分：全部 `82` 个菜单叶命令（`RT_MENU 128`）

| ID | 菜单路径 | 工具栏复用 | 标签（原生韩文基线 / 英文 RC） | 前置条件 | 精确动作 / 目标 DLG / 状态变更 | 读写文件 | 异常 / 取消行为 | 证据来源 |
|---:|---|---|---|---|---|---|---|---|
| `57600` | File(F) | TB-190#1 | **`새로만들기(&N)`** (`&New	Ctrl+N`) | 无 | 新建空工程，清空图像视图、缺陷列表与当前模型状态 | 无（内存重置） | 未保存提示（视修改标志） | 资源核验+行为推断 |
| `57601` | File(F) | TB-190#2 | **`열기(&O)`** (`&Open	Ctrl+O`) | 无 | 弹出 `Vision PC Selector (150)` 选工位/正反面，再浏览打开 `.rcp` 配方（保持空三栏） | 读取 `.rcp`/`.sin`/`.ipd`/`.vsd`/`.histo`/`.avd`/`.tol*`/`.par`/`.prm*`/`.opt` | 取消不切换当前模型 | 实测验证 |
| `57603` | File(F) | TB-190#3 | **`저장하기(&S)`** (`Save all	Ctrl+S`) | 已打开模型 | 保存全部配方变更至当前模型目录（离线重构强制沙盒保护） | 写 `.avd`/`.tol*`/`.par`/`.prm*`/`.sin`/`.igd`/`.opt`/`.ThreadSetting` 等 | 拒绝写原始配方或提示失败 | 资源核验+架构规范 |
| `32771` | File(F) > Save | — | `&Teach data` | 已打开模型 | 仅保存示教数据（子菜单 `File > Save > Teach data`） | 写 `.avd` / `.sin` / `.pos` / `.Unitorg` 等示教文件 | 未修改或取消无写入 | 资源核验+语义推断 |
| `32773` | File(F) > Save | — | `&Option` | 已打开模型 | 仅保存选项配置（子菜单 `File > Save > Option`） | 写 `.opt` / `.ThreadSetting` 等选项文件 | 取消无写入 | 资源核验+语义推断 |
| `32774` | File(F) > Save | — | `&Tolerance` | 已打开模型 | 仅保存公差文件（子菜单 `File > Save > Tolerance`） | 写 `.tol`/`.tol_bot`/`.tol_PSR`/`.Open_Tol`/`.tol_exp` | 取消无写入 | 资源核验+语义推断 |
| `32775` | File(F) > Save | — | `&Parameter` | 已打开模型 | 仅保存检测参数（子菜单 `File > Save > Parameter`） | 写 `.par`/`.par_bot`/`.prm_PSR`/`.prm_PSR1`/`.bump` | 取消无写入 | 资源核验+语义推断 |
| `57604` | File(F) | — | **`다른이름으로 저장하기(&A)`** (`Save &as`) | 已打开模型 | 另存当前配方至新模型名称/目录 | 复制/写出全套配方文件至目标目录 | 取消不新建目录 | 资源核验+语义推断 |
| `32872` | File(F) | — | **`윈도우위치 저장`** (`Set &window positions`) | 主窗口已打开 | 保存当前各浮动工具窗与主窗口布局位置 | 写窗口位置配置（INI/注册表或本地配置） | 无异常弹框 | 资源核验+原生韩文核验 |
| `32947` | File(F) > Save default parameter and tolerances | — | `Normal` | 已打开模型 | 保存当前参数/公差为 `Normal` 预设 | 写 `Normal` 默认参数/公差模板 | 目标不可写则报错 | 资源核验 |
| `32948` | File(F) > Save default parameter and tolerances | — | `LCD` | 已打开模型 | 保存当前参数/公差为 `LCD` 预设 | 写 `LCD` 默认模板 | 同上 | 资源核验 |
| `32949` | File(F) > Save default parameter and tolerances | — | `HP` | 已打开模型 | 保存当前参数/公差为 `HP` 预设 | 写 `HP` 默认模板 | 同上 | 资源核验 |
| `32950` | File(F) > Save default parameter and tolerances | — | `Flux` | 已打开模型 | 保存当前参数/公差为 `Flux` 预设 | 写 `Flux` 默认模板 | 同上 | 资源核验 |
| `32974` | File(F) > Save default parameter and tolerances | — | `CSP` | 已打开模型 | 保存当前参数/公差为 `CSP` 预设 | 写 `CSP` 默认模板 | 同上 | 资源核验 |
| `32975` | File(F) > Save default parameter and tolerances | — | `BGA` | 已打开模型 | 保存当前参数/公差为 `BGA` 预设 | 写 `BGA` 默认模板 | 同上 | 资源核验 |
| `32951` | File(F) > Load default parameter and tolerances | — | `Normal` | 已打开模型 | 加载 `Normal` 默认参数与公差覆盖内存值 | 读 `Normal` 默认模板 | 文件缺失则告警 | 资源核验 |
| `32952` | File(F) > Load default parameter and tolerances | — | `LCD` | 已打开模型 | 加载 `LCD` 默认参数与公差 | 读 `LCD` 默认模板 | 文件缺失则告警 | 资源核验 |
| `32953` | File(F) > Load default parameter and tolerances | — | `HP` | 已打开模型 | 加载 `HP` 默认参数与公差 | 读 `HP` 默认模板 | 文件缺失则告警 | 资源核验 |
| `32954` | File(F) > Load default parameter and tolerances | — | `Flux` | 已打开模型 | 加载 `Flux` 默认参数与公差 | 读 `Flux` 默认模板 | 文件缺失则告警 | 资源核验 |
| `32976` | File(F) > Load default parameter and tolerances | — | `CSP` | 已打开模型 | 加载 `CSP` 默认参数与公差 | 读 `CSP` 默认模板 | 文件缺失则告警 | 资源核验 |
| `32977` | File(F) > Load default parameter and tolerances | — | `BGA` | 已打开模型 | 加载 `BGA` 默认参数与公差 | 读 `BGA` 默认模板 | 文件缺失则告警 | 资源核验 |
| `57607` | File(F) | — | `Print(&P)...	Ctrl+P` | 文档已打开 | 打印当前视图/文档 | 输出至打印队列 | 取消中止 | 标准框架命令 |
| `57609` | File(F) | — | `Print preview(&V)` | 文档已打开 | 打开打印预览窗口 | 无 | 关闭返回主视图 | 标准框架命令 |
| `57606` | File(F) | — | `Print setup(&R)...` | 无 | 打开打印机设置对话框 | 保存打印配置 | 取消不变更 | 标准框架命令 |
| `57616` | File(F) | — | `Recent model` | 存在历史记录 | 打开最近使用模型槽位 1（MRU 范围 `57616–57631` 共 16 槽） | 读取对应 `.rcp` 配方 | 文件缺失提示错误 | 资源核验 |
| `57665` | File(F) | — | `Exit(&X)` | 无 | 关闭全部窗口并退出应用 | 提示未保存变更（如有） | 取消留存进程 | 标准框架命令 |
| `32782` | View(V) | — | `&History` | 无 | 打开/聚焦 `Operation history (DLG 107)` | 读/清空 `History/` 运行记录 | 关闭不丢日志 | 资源核验+静态映射 |
| `32784` | View(V) | — | `&Message box` | 无 | 打开/聚焦 `Message dialog (DLG 106)` | 显示 `Reject item`/`Reject data` 内存文本 | 关闭保留内容 | 资源核验+静态映射 |
| `32938` | View(V) | — | `SPC` | 无 | 打开/聚焦 `SPC dlg (DLG 216)` | 显示 SPC 统计列表（`List1 1226`） | 关闭返回 | 资源核验+静态映射 |
| `32962` | View(V) | — | `Histogram viewer` | 无 | 聚焦/切换右侧 `HISTOGRAM` 面板（模板 `DLG 236`） | 读取 `.histo` 初值并实时统计 | 无图显示 `0` 基线 | 实测验证 |
| `32967` | View(V) | — | `RS-232 Comm dlg` | 无 | 打开/聚焦 `RS-232 Comm window (DLG 262)` | 读写光源启动/抓拍命令配置 | 串口断开提示错误 | 资源核验+静态映射 |
| `32970` | View(V) | — | `Teach status dlg` | 无 | 打开/聚焦 `Teach status (DLG 272)`（`52` 原生 `Static` 着色） | 读取当前配方示教完成状态 | `Close 1962 -> 0x318CA0` | 实测验证 |
| `32971` | View(V) | — | `Inspection area viewer` | 无 | 打开/聚焦 `Inspection area viewer (DLG 275)`（17 图例层） | 读取 `.avd` 掩膜多边形绘制 | 无模型/掩膜空画布 | 实测验证 |
| `32871` | View(V) | — | `Control window` | 无 | 打开/聚焦 `Control window (DLG 179)`（10 选项卡：`Cov 256..Setting 195`） | 联动 `.tol*`/`.par`/`.prm*`/`.opt`/`.ThreadSetting` | `Close 1042` 隐藏 | 实测验证 |
| `32999` | View(V) | — | `Thread setting` | 无 | 打开/聚焦 `Thread setting window (DLG 292)` | 读写 `.ThreadSetting`（`80 B = 20×i32`） | 单通道时仅作配置保留 | 实测验证 |
| `33002` | View(V) | — | `Illumination Calibration` | 无 | 打开/聚焦 `Illumination Calibration Setting (DLG 296)` | 读写 `Pad`/`PSR` 5 阶标定参数 | 关闭返回 | 资源核验+静态映射 |
| `33016` | View(V) | — | `View Gray Value` | 主视图有图像 | 切换/显示灰度值检查视图（配合顶部 `x,y,GV` 拾取） | 只读当前缓冲像素 | 无图显示 `0` | 资源核验+语义推断 |
| `33017` | View(V) | — | `Image Processing Dlg` | 无 | 打开/聚焦 `Image Processing Dlg (DLG 360)`（Shift/Mirror/Flip/Median/Rotation） | 作用于当前图像内存缓冲 | `Cancel` 不应用 | 资源核验+静态映射 |
| `32785` | View(V) | — | `T&CP log` | 无 | 打开/聚焦 `TCP log dialog (DLG 134)` | 显示接收消息缓冲；支持 `Check network`/`Clear` | 关闭继续后台收包 | 资源核验+静态映射 |
| `32963` | View(V) | — | `Parameter sync.` | 已打开模型 | 打开/聚焦 `Parameter sync. window (DLG 243)` | 同步参数至目标共享目录（脱敏示例 `\\ST01\Workspace\Data`） | 路径不可达失败提示 | 资源核验+静态映射 |
| `33003` | View(V) | — | `System info dlg` | 无 | 打开/聚焦 `System infomation window (DLG 255)` | 只读显示系统运行状态文本 | 关闭返回 | 资源核验+静态映射 |
| `32816` | View(V) | — | `Defect priority` | 无 | 打开/聚焦 `Defect priority window (DLG 173)`（`1/a..14/n`） | 只读展示优先级规则表 | 关闭返回 | 资源核验+静态映射 |
| `33000` | View(V) | — | `TCP connect window` | 无 | 打开/聚焦 `TCP connect data (DLG 116)` | 读写 `PCs/Cam ID/PC ID/Handler IP·Port/Buddy IP·Port` | `Close` 不保存 | 资源核验+静态映射 |
| `32944` | Teach(T) | — | `Teach &image` | 已打开模型+已载图 | 打开 `Teach window (DLG 111)`（`0x35D950`；多通道下旁路 `Option+0x28`） | 读当前帧缓冲与 `.avd` 覆盖层；保存写配方 | 忙碌确认/低内存陷阱见 `teach_runtime_delta.md` | 实测验证 |
| `32797` | Teach(T) | — | `&Unit pitch` | 已载图 | 打开 `Unit pitch teach (DLG 147)` 交互拉框示教 | 更新 `.sin` `unit_col_pitch`/`unit_row_pitch` | 取消不改写 | 资源核验+静态映射 |
| `32945` | Teach(T) | — | `Strip position` | 已载图 | 打开 `Strip position teach (DLG 154)` 交互示教定位边 | 更新 `.sin`/定位数据 | 取消不改写 | 资源核验+静态映射 |
| `32787` | Teach(T) | — | `Strip &information` | 已打开模型 | 打开 `Strip information (DLG 146)` 编辑行列与 `Image 0–11` 分配 | 读写 `.sin`（`308 B`） | 关闭保存/校验和 | 资源核验+静态映射 |
| `32840` | Teach(T) | — | `Image guide` | 已打开模型 | 打开 `Image guide data dialog (DLG 178)` 编辑 `Left`/`Right` 引导边界 | 读写 `.igd`（`96 B`） | 确认更新 | 资源核验+静态映射 |
| `32788` | Teach(T) | — | `Save &image` | 主视图有图像 | 保存当前示教条带图像至当前模型图像路径 | 写 `Workspace/Image/STxx/MODEL/*` 切片 | 文件已存在确认覆盖（原生韩文提示） | 资源核验+语义推断 |
| `32789` | Teach(T) | — | `Save image &as` | 主视图有图像 | 弹出文件保存框将当前视图另存为灰度图（BMP/JPEG/PNG） | 写目标图像文件 | 取消无写入 | 资源核验+语义推断 |
| `32796` | Teach(T) | — | `Load image` | 已打开模型 | 弹出 `Select image side (DLG 227)`（或 `Select image 192`）载入图像 | 读 `pad0-0/1`/`PSR0-0`/`pad2-0` 及 `001..029` 分片 | 取消不改变当前视图 | 实测验证 |
| `33011` | Teach(T) | — | `Save ROI` | 已载图 | 保存当前选定 ROI 区域图像 | 写 ROI 图像文件 | ROI 非法提示 `ROI가 올바르지 않습니다.` | 资源核验+原生韩文核验 |
| `33012` | Teach(T) | — | `Save ROI_X` | 已载图 | 保存扩展/水平裁切 `ROI_X` 图像 | 写 ROI_X 图像文件 | ROI 非法中止 | 资源核验+语义推断 |
| `32956` | Teach(T) | — | `Clear image window` | 主视图 | 清空三栏图像窗口显示缓冲 | 无磁盘写入 | 无 | 资源核验+语义推断 |
| `32993` | Teach(T) | — | `Snap and Save(PAD)` | 在线采集硬件 | 抓拍并保存 `PAD` 侧图像 | 写 `TeachImage_pad*` 切片 | 离线空桩无硬件数据 | 资源核验 |
| `32995` | Teach(T) | — | `Snap and Save(PSR)` | 在线采集硬件 | 抓拍并保存 `PSR` 侧图像 | 写 `TeachImage_PSR*` 切片 | 离线空桩无硬件数据 | 资源核验 |
| `32996` | Teach(T) | TB-193#6 | `Snap One Image` | 在线采集硬件 | 单帧抓拍当前通道图像 | 更新单帧缓冲 | 离线空桩无硬件数据 | 资源核验 |
| `33010` | Teach(T) | TB-190#20 | `&Mask Modifier` | 已载图 | 打开 `Mask Modifier (DLG 334)`（Bright/Dark Mask + Paint Hole） | 读写当前内存掩膜层（保存随 `.avd`） | 关闭返回 | 资源核验+静态映射 |
| `32874` | VS(S) | — | **`동일점(IP) 설정`** (`IP Setting`) | 无 | 打开 `Vision PC Selector (DLG 150)` / 工位 IP 切换 | 选定 `M1–M20` 与 `Top/Bot` | 取消不变更 | 实测验证 |
| `32818` | VS(S) | — | **`VS 기준 설정`** (`Set Origin Point`) | 已载图 | 打开 `Set strip origin (DLG 175)` 标定条带原点 | 更新 `.sin` `orig_x0/y0/x1/y1` | 取消不改写 | 资源核验+静态映射 |
| `33004` | VS(S) | — | `IP Setting - Convert` | 已打开模型 | 转换模式下的 IP / 工位设置 | 更新转换源/目标映射（待反编译细化） | 未核验细节 | 仅资源核验 |
| `33018` | VS(S) | — | `Set Unit Origin` | 已载图 | 打开 `Unit Origin teach (DLG 372)` 标定单元原点 | 更新 `.Unitorg`（`32 B`） | 取消不改写 | 资源核验+静态映射 |
| `33022` | VS(S) | — | `IP Setting - Cam Image` | 已打开模型 | CAM 图像配准模式下的 IP 设置 | 待反编译细化 | 未核验细节 | 仅资源核验 |
| `32801` | TCP | — | **`TCP 통신 다시 연결`** (`Reconnect`) | TCP 启用 | 断开并重新连接上位机/Buddy TCP 套接字 | 网络套接字重连；写 `TCP log` | 失败提示/记录日志 | 资源核验+原生韩文核验 |
| `32965` | Administration | — | `Log in` | 无 | 打开 `LOGIN (DLG 327)` 输入管理员口令提升编辑权限 | 校验口令（已脱敏为 `관리자 비밀번호`） | 口令错误保持低权限 | 资源核验+静态映射 |
| `32966` | Administration | — | `Log out` | 已登录 | 注销当前管理员权限恢复受限状态 | 无磁盘写入 | 无 | 资源核验 |
| `33007` | Administration | — | `SEM Log In` | 无 | SEM（电子显微镜/复判角色）登录入口 | 待反编译细化权限位 | 未核验细节 | 仅资源核验 |
| `33008` | Administration | — | `SEM Log Out` | 已登录 | SEM 角色注销入口 | 待反编译细化权限位 | 未核验细节 | 仅资源核验 |
| `57664` | Help(H) | — | `About AOIStudio(&A)...` | 无 | 打开 `System Information (DLG 100)`（已脱敏标题与 `2.0.0-Baseline`） | 只读模块列表 | 关闭返回 | 实测验证 |
| `32937` | Help(H) | — | `Splash window` | 无 | 显示启动闪屏窗口 | 无 | 自动/点击关闭 | 资源核验 |
| `32941` | Help(H) | — | `Snap` | 在线调试 | 单次调试抓拍 | 抓图至缓冲 | 离线空桩 | 资源核验 |
| `32955` | Help(H) | — | `X1` | 调试 | 切换 `X1`（1:1 缩放/单倍显示）调试模式 | 更新主视图缩放倍率 | 未核验细节 | 仅资源核验 |
| `32957` | Help(H) | — | `Validate strip data` | 已打开模型 | 校验条带几何数据一致性（`.sin`/`.ipd`） | 只读检验并弹出结果日志 | 异常报错提示 | 资源核验 |
| `32958` | Help(H) | — | `Save VS data` | 已打开模型 | 保存视觉站（VS）交换数据至 `Workspace/VSData/` | 写 VSData 交换文件 | 超限报原生韩文告警 | 资源核验+原生韩文核验 |
| `32969` | Help(H) | — | `Find edges` | 已载图 | 执行边缘查找测试（`Find edges`） | 只读当前缓冲并绘边缘 | 未核验细节 | 仅资源核验 |
| `32978` | Help(H) | — | `DUAL` | 调试 | 切换双通道/双模式（`DUAL`）调试视图 | 待反编译细化 | 未核验细节 | 仅资源核验 |
| `32979` | Help(H) | — | `P1` | 调试 | 切换/测试 `P1`（Pass 1 或参数位 1） | 待反编译细化 | 未核验细节 | 仅资源核验 |
| `32980` | Help(H) | — | `P2` | 调试 | 切换/测试 `P2`（Pass 2 或参数位 2） | 待反编译细化 | 未核验细节 | 仅资源核验 |
| `32981` | Help(H) | — | `Start live` | 在线采集硬件 | 开启实时抓拍预览（`Start live`） | 循环采图刷新视图 | 离线空桩 | 资源核验 |
| `32982` | Help(H) | — | `End live` | 实时预览中 | 停止实时抓拍预览（`End live`） | 停止采图线程 | 无 | 资源核验 |
| `33019` | Help(H) | — | `Send Reuslt to Handler` | TCP 连接 | 将当前检测结果回传给分选/下料机（原资源拼写 `Send Reuslt to Handler`） | 发 TCP 结果报文 | 断连失败记录日志 | 资源核验 |
| `33025` | Help(H) | — | `TEST` | 调试 | 内部 `TEST` 调试命令入口 | 待反编译细化 | 未核验细节 | 仅资源核验 |

#### 第二部分：全部 `33` 个主/副工具栏按钮（`TB-190`: 20 按钮/6 分隔符，`TB-193`: 13 按钮/3 分隔符）

> 另注变体工具栏：`TB-128` = `[57600, 57601, 57603]`（3/0）；`TB-194` = `TB-190` 去除末尾 `33010`（19/6）；`TB-195` = `TB-193` 在 `32928`/`32929` 间多 1 分隔符（13/4）。

| ID | 工具栏/序号 | `strings.json` 提示文案 | 对应菜单项 | 前置条件 | 精确动作 / 目标 DLG / 状态变更 | 读写文件 | 异常 / 取消行为 | 证据来源 |
|---:|---|---|---|---|---|---|---|---|
| `57600` | `TB-190` #1 | `Create new file / New file` | 同第一部分 | 无 | 新建空工程，清空图像视图、缺陷列表与当前模型状态 | 无（内存重置） | 未保存提示（视修改标志） | 资源核验+行为推断 |
| `57601` | `TB-190` #2 | `Open file / Open` | 同第一部分 | 无 | 弹出 `Vision PC Selector (150)` 选工位/正反面，再浏览打开 `.rcp` 配方（保持空三栏） | 读取 `.rcp`/`.sin`/`.ipd`/`.vsd`/`.histo`/`.avd`/`.tol*`/`.par`/`.prm*`/`.opt` | 取消不切换当前模型 | 实测验证 |
| `57603` | `TB-190` #3 | `Save opened file / Save` | 同第一部分 | 已打开模型 | 保存全部配方变更至当前模型目录（离线重构强制沙盒保护） | 写 `.avd`/`.tol*`/`.par`/`.prm*`/`.sin`/`.igd`/`.opt`/`.ThreadSetting` 等 | 拒绝写原始配方或提示失败 | 资源核验+架构规范 |
| `32913` | `TB-190` #4 | `Teach image / Teach image` | 仅工具栏入口 | 已打开模型+已载图 | 同 `32944`：打开 `Teach window (DLG 111)`（`TB-190` 快捷按钮） | 同 `32944` | 同 `32944` | 实测验证 |
| `32915` | `TB-190` #5 | `Strip information / Strip information` | 仅工具栏入口 | 已打开模型 | 同 `32787`：打开 `Strip information (DLG 146)` | 读/写 `.sin` | 同 `32787` | 资源核验+静态映射 |
| `32918` | `TB-190` #6 | `Unit pitch / Unit pitch` | 仅工具栏入口 | 已载图 | 同 `32797`：打开 `Unit pitch teach (DLG 147)` | 读/写 `.sin` | 同 `32797` | 资源核验+静态映射 |
| `32917` | `TB-190` #7 | `Strip position / Strip position` | 仅工具栏入口 | 已载图 | 同 `32945`：打开 `Strip position teach (DLG 154)` | 读/写 `.sin` | 同 `32945` | 资源核验+静态映射 |
| `32916` | `TB-190` #8 | `Image guide / Image guide` | 仅工具栏入口 | 已打开模型 | 同 `32840`：打开 `Image guide data dialog (DLG 178)` | 读/写 `.igd` | 同 `32840` | 资源核验+静态映射 |
| `32968` | `TB-190` #9 | `Load A Image / Load A Image` | 仅工具栏入口 | 已打开模型 | 工具栏 `Load A Image`：弹出 `Select image side (DLG 227)` 载入全通道图像 | 读目标侧别全通道分片 | 取消不变更 | 实测验证 |
| `32909` | `TB-190` #10 | `Load teach image / Load teach image` | 仅工具栏入口 | 已打开模型 | 工具栏 `Load Image`：弹出 `Select image side (DLG 227)` / `Select image (192)` 载图 | 读指定侧别与通道分片 | 取消不变更 | 实测验证 |
| `32912` | `TB-190` #11 | `Save teach image / Save teach image` | 仅工具栏入口 | 主视图有图像 | 同 `32788`：保存当前示教图 | 写灰度图像切片 | 取消/拒绝覆盖 | 资源核验+语义推断 |
| `32914` | `TB-190` #12 | `Save image as / Save image as` | 仅工具栏入口 | 主视图有图像 | 同 `32789`：另存当前示教图 | 写目标灰度图 | 取消无写入 | 资源核验+语义推断 |
| `33005` | `TB-190` #13 | `Save Rar image / Save Rar image` | 仅工具栏入口 | 已载图/已检测 | 导出压缩归档/报告（`Save Rar image`，实测白盒端可导出 CSV/报告） | 写归档文件 | 非压缩包/路径失败告警 | 资源核验 |
| `33006` | `TB-190` #14 | `Load Rar image / Load Rar image` | 仅工具栏入口 | 无 | 加载归档图像/缺陷报告（`Load Rar image`） | 读归档文件 | 非法格式报原生韩文 `압축파일이 아닙니다.` | 资源核验+原生韩文核验 |
| `32933` | `TB-190` #15 | `Test inspection / Test inspection` | 仅工具栏入口 | 已打开模型+已载图 | 触发 `Pad` 面检测（`RVA 0x378310` → `0x373C50` → `0x0F4B10`） | 只读图像与配方，填充 `REJECT VIEWER` 与 `Defects` | 门禁缺失报 `Strip position`/`IP setting` 错误 | 实测验证 |
| `32943` | `TB-190` #16 | `Test PSR inspection / Test PSR inspection` | 仅工具栏入口 | 已打开模型+已载图 | 触发 `PSR` 面检测（`RVA 0x378310` / `0x354810`） | 只读图像与配方，更新不良列表 | 门禁缺失中止 | 实测验证 |
| `32991` | `TB-190` #17 | `Test Open inspection / Test Open inspection` | 仅工具栏入口 | 已打开模型+已载图 | 触发 `ReInsp` / `Open` 复检（`RVA 0x389920`） | 只读图像与配方，更新不良列表 | 索引越界记日志返回 | 实测验证 |
| `32961` | `TB-190` #18 | `Copy image / CopyImage` | 仅工具栏入口 | 已载图 | 打开 `Copy image dialog (DLG 235)` / 复制图像区域信息 | 内存剪贴板/跨通道复制 | 取消不修改 | 资源核验+静态映射 |
| `32964` | `TB-190` #19 | `Data Convert  / Data Convert` | 仅工具栏入口 | 已打开模型 | 打开 `Inspection data converter (DLG 143)` | 批量转换配方/图像数据 | 关闭不写入 | 资源核验+静态映射 |
| `33010` | `TB-190` #20 | `(无字符串表条目，沿用菜单)` | 同第一部分 | 已载图 | 打开 `Mask Modifier (DLG 334)`（Bright/Dark Mask + Paint Hole） | 读写当前内存掩膜层（保存随 `.avd`） | 关闭返回 | 资源核验+静态映射 |
| `32928` | `TB-193` #1 | `Show TCP log dialog / TCP log dialog` | 仅工具栏入口 | 无 | 同 `32785`：打开 `TCP log dialog (DLG 134)` | 无 | 关闭保留收包 | 资源核验+静态映射 |
| `32929` | `TB-193` #2 | `Show message dialog / Message dialog` | 仅工具栏入口 | 无 | 同 `32784`：打开 `Message dialog (DLG 106)` | 无 | 关闭保留消息 | 资源核验+静态映射 |
| `32930` | `TB-193` #3 | `Snap image / Snap image` | 仅工具栏入口 | 在线采集硬件 | 抓拍 `Pad` 图像（`Snap image`） | 更新帧缓冲 | 离线空桩 | 资源核验 |
| `32942` | `TB-193` #4 | `Snap PSR image / Snap PSR image` | 仅工具栏入口 | 在线采集硬件 | 抓拍 `PSR` 图像（`Snap PSR image`） | 更新帧缓冲 | 离线空桩 | 资源核验 |
| `32987` | `TB-193` #5 | `Snap Open image / Snap Open image` | 仅工具栏入口 | 在线采集硬件 | 抓拍 `Open/ReInsp` 图像（`Snap Open image`） | 更新帧缓冲 | 离线空桩 | 资源核验 |
| `32996` | `TB-193` #6 | `Snap One image / Snap One image` | 同第一部分 | 在线采集硬件 | 单帧抓拍当前通道图像 | 更新单帧缓冲 | 离线空桩无硬件数据 | 资源核验 |
| `32931` | `TB-193` #7 | `Start auto run / Auto run` | 仅工具栏入口 | 在线+已打开模型 | 启动自动连续检测循环（`Auto run`） | 连续运行检测并经 TCP 回传结果 | 未对位/断连停止 | 资源核验 |
| `32932` | `TB-193` #8 | `Stop auto run / Stop auto run` | 仅工具栏入口 | 自动运行中 | 停止自动连续检测（`Stop auto run`） | 置停止标志退出循环 | 无 | 资源核验 |
| `32959` | `TB-193` #9 | `One cycle inspection / OneCycle` | 仅工具栏入口 | 已打开模型 | 执行单周期检测（`OneCycle`） | 单板检测流水线 | 门禁失败中止 | 资源核验 |
| `32972` | `TB-193` #10 | `Arrange window to teach mode / TUI` | 仅工具栏入口 | 主窗口 | 切换/重排窗口至示教模式布局（`TUI`） | 调整主/子窗口位置 | 无 | 资源核验 |
| `32973` | `TB-193` #11 | `Arrange window to running mode / Inspection Item` | 仅工具栏入口 | 主窗口 | 切换/重排窗口至运行监控布局（`Inspection Item`） | 调整主/子窗口位置 | 无 | 资源核验 |
| `32983` | `TB-193` #12 | `Start auto focus / Auto Focus` | 仅工具栏入口 | 在线采集硬件 | 启动自动对焦流程（`Auto Focus`） | 运动/采集闭环调节焦点 | 离线空桩 | 资源核验 |
| `32984` | `TB-193` #13 | `Auto Illumination / Auto Illumination` | 仅工具栏入口 | 无 | 同 `33002`：打开 `Illumination Calibration Setting (DLG 296)` | 读写照明标定表 | 关闭返回 | 资源核验+静态映射 |

#### 第三部分：附加命令、右键上下文与状态栏字符串（来自 `strings.json`，非菜单/工具栏直出）

| ID / 范围 | 来源类型 | 脱敏文案 / 符号名 | 关联界面/函数 / 行为说明 | 证据来源 |
|---|---|---|---|---|
| `104` | 错误提示 | `Initialization failure of TCP socket` | 网络套接字初始化失败告警 | 资源核验（已脱敏） |
| `105` | 提示 | `Communication data receive` | TCP 通信接收提示 | 资源核验 |
| `128` / `57344` / `57345` | 框架标题/状态 | `AOIStudio` / `Ready` | 文档模板串、应用短标题、默认就绪态 | 资源核验（已脱敏） |
| `32927` | 快捷键命令 | `Show control dialog` | 等价 `32871` 打开 `Control window (DLG 179)` | 资源核验 |
| `32934` | Teach 右键菜单 | `ID_PU_VH_DRAW_TRIGGERBOX` | `Teach (111)` 消息映射 `RVA 0x315460`：绘制过孔触发框 | 静态映射（`teach_msgmap.txt`） |
| `57602` / `57605` | 框架文件命令 | `Close` / `Printer setup` | 关闭文档 / 保存打印设置 | 资源核验 |
| `57610` | Teach 右键菜单 | `Popup select mode` | `Teach (111)` `RVA 0x315090`：切换选择模式 | 静态映射（`teach_msgmap.txt`） |
| `57611` | Teach 右键菜单 | `Popup change direction mode` | `Teach (111)` `RVA 0x315130`：切换方向模式 | 静态映射（`teach_msgmap.txt`） |
| `57612` | Teach 右键菜单 | `Popup set on/off mode` | `Teach (111)` `RVA 0x3151A0`：切换启停模式 | 静态映射（`teach_msgmap.txt`） |
| `57613` | Teach 右键菜单 | `Popup modify mode` | `Teach (111)` `RVA 0x315210`：切换修改模式 | 静态映射（`teach_msgmap.txt`） |
| `57614` | Teach 右键菜单 | `Popup draw mode` | `Teach (111)` `RVA 0x315020`（#34 实测由 `Merge SR Cutter 1720` 二次调用 `caller=0x140317534`！） | 实测验证 |
| `57615` | Teach 右键菜单 | `Popup irregular mask check mode` | `Teach (111)` `RVA 0x315280`：不规则掩膜检查模式 | 静态映射（`teach_msgmap.txt`） |
| `57616–57631` | MRU 文件槽 | `ID_FILE_MRU_FILE1..16` | 最近打开的 16 个 `.rcp` 配方记录 | 资源核验 |
| `57632–57637`, `57640–57644` | 标准编辑命令 | `CLEAR/CLEAR_ALL/COPY/CUT/FIND/PASTE/REPEAT/REPLACE/SELECT_ALL/UNDO/REDO` | 标准编辑命令 ID | 资源核验 |
| `57638` | Teach 右键菜单 | `Select pattern trigger pair` | `Teach (111)` `RVA 0x3152F0` | 静态映射（`teach_msgmap.txt`） |
| `57639` | Teach 右键菜单 | `Check strip level fence` | `Teach (111)` `RVA 0x315360` | 静态映射（`teach_msgmap.txt`） |
| `57645` | Teach 右键菜单 | `ID_PU_VH_SELECT_TRIGGERBOX` | `Teach (111)` `RVA 0x3154E0`：选择过孔触发框 | 静态映射（`teach_msgmap.txt`） |
| `57646` / `57647` | 模式命令 | `Set origin mode` / `Set fiducial mark mode` | 设置原点/定位点交互模式 | 资源核验 |
| `57653` / `57680` / `57681` | 窗格导航 | `SPLIT` / `NEXT_PANE` / `PREV_PANE` | 窗口拆分与窗格焦点切换 | 资源核验 |
| `57654` | Teach 右键菜单 | `Set individual trigger box` | `Teach (111)` `RVA 0x3153E0` | 静态映射（`teach_msgmap.txt`） |
| `59136–59141` | 状态栏指示 | `EXT` / `CAP` / `NUM` / `SCRL` / `OVR` / `REC` | 状态栏右侧锁定键状态格 | 资源核验 |
| `59392` / `59393` | 界面开关 | `ID_VIEW_TOOLBAR` / `ID_VIEW_STATUS_BAR` | 显隐工具栏/状态栏 | 资源核验 |
| `61184–61190`, `61202–61203`, `61445` | 系统菜单命令 | `SCSIZE/SCMOVE/SCMINIMIZE/SCMAXIMIZE/SCNEXT/SCPREV/SCCLOSE/SCRESTORE/SCTASKLIST/PREVIEW_CLOSE` | 标准窗口系统指令 | 资源核验 |
| `61446` | 内部网络消息 | `ID_TCP_RECEIVE` | 内部 TCP 报文到达派发 ID | 资源核验 |

> **计数核验**：第一部分 **`82`** 项菜单叶命令（唯一 ID `82`），第二部分 **`33`** 个主/副工具栏按钮（`TB-190` 20 + `TB-193` 13），第三部分涵盖剩余全部 `strings.json` 条目。
