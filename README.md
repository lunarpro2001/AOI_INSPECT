# AOI Inspection Studio

Windows x64 原生离线示教与检测工具。主程序采用 **C17 + SDL2 + Clay + 分层多 DLL 增量编译架构**（`aoi_core.dll` / `aoi_algo.dll` / `aoi_io.dll` / `aoi_ui.dll` + 精简 `AOIStudio.exe`）、Win32 公共控件与 Windows Imaging Component。原型资源表在编译时转成 C 数据。程序运行时不读取网页、不运行脚本，也不需要浏览器、Python 或本地网页服务。

## 关键特性

- **分层多 DLL 增量编译**：核心数据层（`aoi_core.dll`）、检测与拼缝算法层（`aoi_algo.dll`）、IPC/TCP/串口通信层（`aoi_io.dll`）、界面与对话框层（`aoi_ui.dll`）与薄宿主（`AOIStudio.exe`）严格无环分层；改动 UI 或算法时可秒级单 DLL 增量重编（`.\build.ps1 ui` / `algo` / `core` / `io` / `app`）。
- **单窗格独立滚轮缩放与平移**：主窗口与示教窗口中，滚轮缩放、`Shift+左/右击` 缩放及中/右键拖拽平移仅作用于鼠标所在通道窗格（如放大 `TG-0` 不影响 `TG-1`），并在角标上实时显示各自倍率。
- **1:1 同一点设定（`동일점(IP) 설정`, `DLG 180`）**：`VS -> 동일점(IP) 설정 (32874)` / `IP Setting - Convert (33004)` / `IP Setting - Cam Image (33022)` 打开双通道独立缩放标定对话框（`IP` 为相邻扫描通道重叠区的 **Identical Point**，写入 `.ipd`，非网络 IP），提供青/红双十字准星、实时 `ΔX / ΔY / Overlap / NCC / MAE`、红青叠加放大镜、`Auto Refine (NCC)` 自动精配及 `Apply && Save IP`。
- **High-DPI 与分辨率自适应缩放**：声明 Per-Monitor V2 DPI 感知，按 `GetDpiForWindow` 与窗口分辨率自动缩放 `Malgun Gothic` / `Consolas` 字体、工具栏、坐标栏、状态栏与对话框控件尺寸，并响应 `WM_DPICHANGED`。

**使用范围**　可用于离线试教、样图复判和流程验证。随附的电路板由程序生成，原始材料没有生产配方、现场图片或原机对拍结果。请保留机台原件，未经设备方验证，勿将沙盒文件或判定结果直接用于生产放行。

## 快速上手

1. 将整个 `AOIStudio-win64.zip` 解压到可写目录。让 `SDL2.dll` 与 `AOIStudio.exe` 保持同级，然后运行程序。开发目录可直接运行 `dist\AOIStudio\AOIStudio.exe`。
2. 初次启动按原型预选 Mode-A、M1、Top、MODEL-A01，画布空白且有校准线。按 `Ctrl+L`，选 Pad side 并确认即可看到两路图。按 `F5` 检测。点击右上 5×5 缩略图，可跳到缺陷所在通道。
3. 要看三路图，按 `Ctrl+O`，选择 M1 至 M20、Top 或 Bot，确认并双击 `MODEL-C03`。按 `Ctrl+L` 加载 Pad、PSR 或 ReInsp。四个示例中的 `MODEL-D04` 有意不带图像，可用来检查缺图提示。
4. 按 `Ctrl+T`，在右上角选择 `Surface` 和掩膜层，左键拖出矩形，按 `Ok` 提交。可点 `Paint mask` 编辑不规则图形，或用 `T. table` 编排阈值与形态学步骤。退出示教后重新检测。
5. 按 `Ctrl+S` 保存配方副本。窗口标题和状态栏显示保存位置。可从 File 菜单的最近文件重开，也能拖入 `.rcp`。`Image Processing` 在后台处理，可用 `Esc` 取消。图像处理只改内存，保存图像请另外使用 `Save Image`、`Save As` 或归档功能。

## 常用操作

| 操作 | 功能 |
| --- | --- |
| Ctrl+N / Ctrl+O / Ctrl+S / Ctrl+P | 清空工程、打开配方、保存沙盒版本、打印 |
| Ctrl+L / Ctrl+T / Ctrl+I | 选择图像面、示教、当前面单次检测 |
| F1 / Ctrl+D | 按编号或标题查找对话框 |
| F2 / F3 / F4 | 光学模式、十页控制窗口、拼接预览与接缝对位 |
| F5 / Esc | 单次检测、取消任务或停止循环 |
| F6 / Shift+F6 | 移至下一路或上一路。超过三路时，坐标栏旁的分组按钮可翻页 |
| F12 | 在 Sandbox 下保存含标题和菜单的 PNG 截图 |
| 左键拖动 / Ctrl+C / Ctrl+V | 框选区域，复制后在目标通道的光标位置粘贴 |
| 滚轮 / Shift+滚轮 / Ctrl+滚轮 | 竖向滚动、横向滚动、以光标为中心缩放 |
| 中键拖动 / Home | 平移、复位视口 |
| 缺陷网格滚轮 / PageUp / PageDown | 翻页、前一项、后一项 |
| 右击工具栏 | 切换完整、文件或紧凑工具栏 |
| 右击示教画布 | 选择、修改、绘制和掩膜命中检查等操作 |
| 底栏 KO 或 EN / Dialogs | 切换可用的韩英资源、打开对话框索引 |

右侧灰度框可直接输入 0 至 255，也可点小箭头。输入时 Tab 切换字段，Enter 结束编辑。F3 首页可以打开扩展公差和触发距离编辑器。`Unit position` 会记录有足够反差的定位区域。用 `Option` 中的 `Pos out distance` 调整搜索半径，匹配失败会停止本轮检测。

## 校正、读码与复判

- **定位**　在 `Unit position` 下用多个高对比度小区域示教，分散在同一通道的不同位置。一个定位点可测平移，间距足够的两个或更多定位点可估计旋转。程序要求过半定位点支持同一变换。在 `Setting` 填写 `Resolution`（µm/px）、`Strip translation limit`（mm）和 `Strip rotation limit`（度）。正数才启用相应限制，平移还需要正的分辨率。
- **读码**　按 `Ctrl+T` 选 `2DMatrix Barcode`。框住示例第一路两个定位孔下方的方码，留出四周空白。点 `Read Data Matrix` 可直接试读。勾选 `Check on inspection` 后按 `Ok` 记录区域，再按 F5。启用读码后，当前检测面必须有可读区域。每个区域找一个 ECC200 码，单轮最多 64 个。可在 `Option` 勾选 `Barcode Lot Mix`，按 Internal、Customer 分组比较批号。`LotStart` 从 0 起算，`LotLength` 为 0 时取到末尾。
- **复判**　`View > SPC` 显示定位点数、平移量、角度、匹配相关系数和读码内容。双击类别可逐个跳转到同类缺陷。双击码值可返回对应区域。`Option` 中的 `Reject zoom magnification` 取 0 时按框大小自动缩放。更改检测条件后需重新检测。
- **公差**　`F3` 打开参数表。`PadTol` 的 Ground 控制 Pad 表面检测，`PSRTol` 的 Pit lev 和 Scratch lev 分别控制 PSR 暗点和亮点，`ReInspExt` 的 E1 至 E12 逐组开关生效。勾选 `AbsGV` 时 BPL 和 PL 按绝对灰度输入，取消时按当前参考灰度向白端或黑端的距离百分比计算。BPS 和 PS 是最小异常面积，单位为像素。检测前请确认需要的层已启用。如果整轮既没有扫描到表面像素，也没有执行特征检测或读码，程序会提示 `No active inspection area`，本轮不出具 OK 判定。
- **分块**　默认按条带几何统计。在 `Setting > Reject block display` 中勾选 `Enable`，按整板横向坐标和图像纵坐标归组。宽、高分别对应原型中的 `Cell with` 和 `Cell height`，最小 10 像素。CSV 中的分块编号由上至下、由左至右连续编号。
- **照明测量**　在 `View > Illumination Calibration` 中点 Pad 或 Psr，按所选面的当前通道统计五个等宽分区的平均灰度。勾选 `Bright Pxl` 后只计入达到该面参考灰度的像素，没有符合条件的像素时显示 0。Reset 仅重置本面。程序不会调节光源。
- **示教图保存**　`Setting > JPEG teach image` 默认启用，`Quality` 取 1 至 100，默认 92。取消勾选后保存无损 PNG 数据，文件名继续使用 `.img` 分片命名。

## 掩膜与标定

- 在示教画布右击，选 `Set on/off` 后点击对象可暂停或恢复检测。灰框标记为 OFF。返回 `Select` 后点击已有对象可查看该对象的参数。选择 `Modify` 后拖动对象可平移。更改方向会反转引线、图形、连续线段或列映射的检查方向。
- `Irregular mask check` 和 `Check strip level fence` 按实际像素判断命中。`Select pattern trigger pair` 同时选中图形与同面同通道内中心最近的触发目标。这三种检查模式只查看对象。再次右击选择 `Draw` 可继续绘制。
- `View > Inspection area viewer` 的 17 个图层可分别开关。选择 Pad、PSR 和通道查看掩膜，点 `Load` 载入配方对应的图像。滚轮缩放，左键拖动画布，`Fit` 回到全图。宽度足够的框会显示用于检测的灰度阈值。预览另一面会保留主窗口的结果。
- 在条带和单元节距窗口中拖出矩形并确认，分别记录 8 个和 6 个标定点。复查时用橙色十字显示。用 `Column Mapping` 设列数并框选区域，在主窗口点缺陷可查看列号。列号从 1 开始。
- 选择 `CAM data`，用 `Load ptn data` 打开位图，或用 `Threshold` 和 `Create ptn data` 从当前图像生成。全局缩放作用于整图，`Set ROI` 裁剪选区，`Local scaling` 将选区缩放为 W×H。点 `Set` 应用。使用 `Save Cor. data` 可保存选区和 R#、C# 网格，用 `Match image` 重载。`.cor` 采用本工具的 `AOI-COR 1` 文本格式。用 `Create bmp` 单独导出图像。

## 导入已有资料

默认工作区是程序同目录下的 `Workspace`。在启动前设置环境变量 `AOI_WORKSPACE` 可指定另一个绝对路径。也可以用文件选择器或拖放打开工作区外的配方。推荐目录结构如下。

```text
Workspace/
  Data/ST01/MODEL/MODEL.rcp
  Data/ST01/MODEL/MODEL.sin
  Data/ST01/MODEL/MODEL.ipd
  Data/ST01/MODEL/MODEL.vsd
  Data/ST01/MODEL/MODEL.avd
  Image/ST01/MODEL/MODEL-TeachImage_pad0-0.img
  Image/ST01/MODEL/MODEL-TeachImage_pad0-0.img001
  Image/ST01/MODEL/MODEL-TeachImage_pad0-1.img
  History/
  Sandbox/
  VSData/
```

- 可把一张或多张图拖到通道上。多张图按 Windows 交付的顺序从该通道依次填入，数量与通道总数相同则从第 0 路开始。分片图只选每路首片，程序会自动读取后续编号。整组成功后统一替换，按 Esc 取消会保留旧图。手动替换只影响当前会话，要保留整组像素和检测结果可另存 ZIP。
- 启动时也能指定配方和图像。例如 `AOIStudio.exe "D:\Board\A.rcp" "D:\Board\left.img" "D:\Board\right.img"`。默认从 Pad 第 0 路开始，可用绝对路径或相对当前目录的路径。
- 还支持在 `ST01` 与型号之间加入 `Top` 或 `Bot` 子目录。程序先找平行的 Image 目录，再查配方所在文件夹。工位编号使用两位数。
- `.rcp` 作为入口，要求同名前缀的 `.sin` 为 308 字节。可选文件包括 `.ipd`、`.vsd`、`.igd`、`.Unitorg`、`.ThreadSetting`、`.histo`、`.avd` 和文本扩展。文件大小、图像解码、列数或原点异常会在打开或检测时提示。
- 三面的标签分别为 `pad0`、`PSR0`、`pad2`。通道从 0 开始，首片不加数字，此后从 001 连续编号。可读取灰度或彩色的 BMP、JPEG、PNG 和 TIFF，按图像流解码为 8 位灰度。没有标准图像头的私有相机裸流需要先转换。
- 支持 1 至 12 路，每次显示三栏。每路最多 200 片，总像素上限 1 GiB 灰度数据，每批至多三个解码任务。大图占用系统提交内存，更新时旧图会保留到新图全部加载成功。
- 完整保存会在 `Sandbox\STxx\Top或Bot\型号\日期时间-序号\` 生成新版本，原配方目录保持只读。`.studio` 是配套数据，重开工程时应与同名前缀文件放在一起。`File > Save` 子菜单仅保存该类数据，不能替代完整工程。
- `Save RAR` 与 `Load RAR` 沿用原型按钮名称。实际可选 ZIP 快照或 CSV 结果表。ZIP 内含无损 PNG、缺陷清单、读码结果、定位变换及检测耗时。CSV 只含缺陷记录。不支持 RAR、ALZ 或 CAB 编解码。

## 从源码构建

需要 Windows x64、MinGW-w64 GCC 和 windres、Ninja、CMake 3.20 以上、Python 3.9 以上，均放入 PATH。第三方运行库、头文件及静态源码已在 `third_party` 中。可在项目根目录打开 PowerShell 执行以下命令。

```powershell
.\build.ps1          # 全量构建 + CTest + 打包
.\build.ps1 ui       # 仅增量重编 aoi_ui.dll
.\build.ps1 algo     # 仅增量重编 aoi_algo.dll
.\build.ps1 core     # 仅增量重编 aoi_core.dll
.\build.ps1 io       # 仅增量重编 aoi_io.dll
.\build.ps1 app      # 仅增量重编 AOIStudio.exe
.\build.ps1 ui -Test # 增量重编 aoi_ui.dll 并运行 CTest
```

脚本会配置 Release，运行离线自检、独立桌面端到端测试及管道测试，检查导入表并在解压后的包上重跑端到端测试。输出位于 `dist`，其中有可运行目录、便携版 `AOIStudio-win64.zip`、含设计输入及编译依赖的 `AOIStudio-source.zip`、SHA-256 校验文件、依赖清单和实测截图。仅编译测试可用 `.\build.ps1 -SkipPackage`。也可手动运行下列命令。

```powershell
cmake -S . -B build -G Ninja -DCMAKE_C_COMPILER=gcc -DCMAKE_RC_COMPILER=windres -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 8
ctest --test-dir build --output-on-failure
cmake --install build --prefix dist/AOIStudio
```

自检数据和日志位于 `build\self-test`。独立桌面测试使用 CreateDesktopW，不切换用户当前桌面。IPC 测试独占指定的本机管道和共享内存，运行时请避免同时启动其他带 `--ipc` 的实例。

## 更多说明

- [功能覆盖、数据边界和验收方法](docs/coverage.md)
- [本机 IPC 与外设接口](docs/ipc.md)
- 发布包的 `licenses` 目录收录 SDL2、Clay、miniz 和 [libdmtx](https://github.com/dmtx/libdmtx/tree/500d7af6106713610a0f8b2d96aefa81912b96bc) 的许可文本。源码中的 `sanitized/GDD.md` 与 `sanitized/prototype.html` 是设计输入，不随便携版分发。

