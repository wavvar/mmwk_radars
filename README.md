# MMWK TI 6843 radar projects

本仓库保存两个可以在 Code Composer Studio（CCS）中直接导入的 TI xWR6843 工程。

- `ti/people_counting` 用于墙装或侧装的 3D 人体检测、定位和跟踪。
- `ti/people_counting_overhead` 用于顶部安装的 3D 人体检测、定位、跟踪和人数统计。

工程文件、应用源码、ITB 构建闭包、GTRACK 头文件和库、配置文件以及 CCS
`.projectspec` 文件都随仓库提供。工程不需要从另一个仓库复制源码。

## 依赖版本

工程来源和配置基线是 TI Radar Toolbox **4.30.00.06** 中的以下两个示例。

- `Industrial_and_Personal_Electronics/People_Tracking/3D_People_Tracking`
- `Industrial_and_Personal_Electronics/People_Tracking/Overhead_3D_People_Tracking`

需要在 CCS 的 Products 管理页安装项目文件声明的 TI 产品，再导入
`.projectspec`。项目文件声明的产品和工具版本如下。

| 依赖 | 版本或要求 |
| --- | --- |
| TI Radar Toolbox | 4.30.00.06，用于源码、配置和调参资料的对应基线 |
| TI mmWave SDK | 03.05.00.04，项目属性中的 `com.ti.MMWAVE_SDK` |
| TI SYS/BIOS | 6.73.01.01 |
| TI Mathlib C674x | 已安装并由 CCS 注册 |
| TI DSPLIB C64Px / C674x | 已安装并由 CCS 注册 |
| TI C6000 CGT | 8.3.3，用于 DSS |
| TI ARM CGT | 16.9.6.LTS，用于 MSS |

仓库内已经携带两个工程实际需要的源码和 ITB 文件，因此构建时不需要把
`RTB_INSTALL_DIR` 或 `MODIFIED_SDK3_DATAPATH` 指向 Toolbox 安装目录。
`ITB_ROOT` 仍然是外部 CCS 路径变量，用于指定本地 ITB 根目录。

TI Radar Toolbox 下载地址是
[TI Radar Toolbox](https://www.ti.com/tool/RADAR-TOOLBOX)。CCS ProjectSpec 的导入方式见
[TI ProjectSpecs in CCS](https://software-dl.ti.com/ccs/esd/documents/ccs_projectspecs.html)。

## 在 CCS 中导入

1. 安装上表中的 CCS 产品和编译器，并在 CCS 的 `Window > Preferences > Code Composer Studio > Products` 中确认产品已经出现。
2. 启动 CCS，选择一个新的或已有的工作区。
3. 在 `Window > Preferences > Code Composer Studio > Build > Variables` 中新建类型为 **Path** 的变量 `ITB_ROOT`。
4. 将 `ITB_ROOT` 设置为对应工程的 `xwr6843/itb` 目录。两个工程在同一工作区时，分别使用各自工程的 ITB 目录，不要把它指向 Toolbox 的 `custom_sdk_files` 目录。
5. 选择 `Project > Import CCS Projects`，浏览到要导入的工程目录。
   - 侧装工程选择 `ti/people_counting/xwr6843/firmware/side`。
   - 顶装工程选择 `ti/people_counting_overhead/xwr6843/firmware/overhead`。
6. 导入对应的 MSS `.projectspec`。MSS projectspec 会导入并引用同目录中的 DSS 工程。若 CCS 列出两个 projectspec，也可以同时选择 DSS 和 MSS。
7. 导入后，在 DSS 和 MSS 项目的 `Properties > Build > Variables` 中检查 `ITB_ROOT` 已解析为本地目录。若只在项目级设置变量，就要对两个项目分别设置。

CCS 会根据 `.projectspec` 生成工作区项目。仓库中的 projectspec 使用 `action="copy"`
将工程源码复制到 CCS 项目目录，原始仓库文件不会被修改。

## 在 CCS 中构建

1. 在 `Project > Build Configurations > Set Active` 中选择 `Release`。
2. 先右键 DSS 项目选择 `Build Project`，确认 DSS 构建完成。
3. 再右键 MSS 项目选择 `Build Project`。MSS 的后置步骤会把 MSS、RadarSS 和 DSS 镜像合成为完整的 6843 固件。
4. 在 CCS Console 中确认编译器和链接器没有错误，并在 MSS 项目的输出目录中查找完整固件。

生成文件名如下。

- 侧装工程是 `3D_people_track_6843_demo.bin`。
- 顶装工程是 `overhead_3d_people_track_6843_demo.bin`。

`Debug` 配置也保留在工程中。顶装工程还保留低带宽 DSS 配置，使用前需要确认 MSS、DSS 和所选 chirp 配置的配置名称一致。
