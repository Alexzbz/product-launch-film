# 制作与验收

## 选择最能呈现证据的工程

已有工程先复制到工作区，核对当前版本、素材路径、字库、帧率和上一版修改。只重做需要变化的层。新工程按下面的范围选择，沿用本地已有工具即可。

- 工业产品的轮廓、切槽、装配或阵列可从随附的 C++ 与 Python 示例起步。它是正交投影的程序化渲染器，适合硬表面，含近似阴影与高光。需要透视穿越、玻璃折射、软体、流体或复杂网格时，选用具备相应能力的引擎，如 Blender。不要靠重复拉伸位图冒充三维视差。
- 软件选用真实录屏、可复现的页面状态或基于现有组件的合成。先固定浏览器画幅、字体、样例数据与加载完成条件。去掉账号、通知和隐私内容。在同一帧坐标系里登记目标中心与大小，再从全局切到局部，避免无关页面连续整屏移动。
- 已有 Remotion 工程使用帧号与合成帧率求时间。局部片段的时钟从零起算，全局音轨保留合成时间。HTML 或 Canvas 时间轴需能跳到任一时间直接绘制相同状态，预加载字体和资源。不要把墙钟时间、实时录屏掉帧或异步加载顺序带进成片。
- 混合片先统一色彩、帧率、像素比例和时基，最后合成文字与标志。横竖屏分别布局，重新计算主体和字幕安全区。

## 运行随附的实体产品试镜

在项目工作目录执行。将 K 设为本技能所在的绝对目录。优先复用可用的 Python 3、NumPy、Pillow、C++17 编译器和带 libx264、AAC 的 FFmpeg。可把 FFMPEG 设为现有二进制的绝对路径，CXX 设为编译器路径。示例在 macOS 上验证，其他环境先做试镜。

```sh
# 使用新的工作目录名，避免混入之前的片子
mkdir film-v01 && cp -R "$K/assets/studio" film-v01/studio
cd film-v01
python3 studio/render.py contact.png --still 2.42 --fps 50 --width 960 --scale 2
python3 studio/render.py test.mp4 --width 960 --fps 50
python3 "$K/scripts/review.py" test.mp4 qa-test --seconds 4 --fps 50 --size 960x540 --cuts 2.42 2.76
```

先验证旋钮从悬浮到落座再旋转的四秒测试片。复制后的 scene.py 是替换入口。将 SECONDS、配色、相机、几何体、字幕和 soundtrack 全部适配新产品。用同一组时间常量控制关键动作和拟音。选择合适的最终时长后运行以下命令，文件名每版递增。

```sh
python3 studio/render.py master-v01.mp4 --width 1920 --fps 50 --scale 2
```

- render(t) 每帧调用 init 重置画面。span 为可见世界宽度，tilt 和 rot 用弧度，x、y 为 1920×1080 设计坐标。pose 设置后续零件的绝对位置和绕 Z 轴角度。零件位置以统一的模型单位计量。
- geometry.py 提供 box、disc、rim、rod、screw 及可带孔的 ext。ext 的外轮廓和孔用同一局部坐标，floor 为底面绝对高度，负值代表通孔。避免自相交和小于倒角的薄壁。先查零件真实尺度，再加结构细节。
- snap 返回 RGB 图。文字与真实标志可在其上合成，project 返回设计坐标，乘 U 才是渲染像素。所有字体先查字形覆盖，避免缺字。示例仅支持 16:9，输出宽度取 64 的倍数。scale 2 为双倍宽高渲染后缩回，资源有限时先用 1。
- 每帧用 t = 帧号 / fps，区间左闭右开。声音以 48 kHz 合成，用 round(t × 48000) 确定采样点。更改片长要同步最后一帧、片尾文字停留和音频淡出。大工程分段渲染时用全局帧号、稳定随机种子和统一编码参数，最后再合并整条音轨。

## 看导出的文件

```sh
# 下列数字仅示范 28 秒项目，改为当前片子的目标值和真实切点
python3 "$K/scripts/review.py" master-v01.mp4 qa-v01 --seconds 28 --fps 50 --size 1920x1080 --cuts 4 6 12 18.5 21.5
```

脚本仅需 Python、Pillow 和 FFmpeg。输出目录须为新目录。默认检查第一视频和音频流，允许无声时加 --silent。恒定帧率下按实际解码帧数与标称帧率计算时长，容差一帧。变帧率原片先核对时间戳，不用此估值判定时长。黑场、长静帧、峰值等是复核线索。脚本不会判断文案是否真实、声画是否有感染力或实测响度是否符合场地方规范。

打开 overview.jpg 看首尾与整体，cuts.jpg 每行对应一次切点前约 0.1 秒、前一帧、切点、后一帧和后约 0.1 秒。对照 report.json，再按原速查看高速段，按最终显示尺寸复核字幕和标志。必要时用 FFmpeg 抽全尺寸图。

打包只从明确的源文件清单创建新目录，附运行命令与版本信息。不要把编译后的 engine.so、.env、绝对路径软链接、素材库或无关项目放进包。解压到新位置重新编译抽帧，检查没有隐式依赖原工作区。

## 可选深入参考

- [Remotion 的帧驱动动画和组件组织](https://github.com/remotion-dev/remotion/blob/main/packages/skills/skills/remotion-markup/SKILL.md)
- [HyperFrames 的产品发布片方法](https://github.com/heygen-com/hyperframes/blob/main/skills/hyperframes/references/types/launch.md)
- [HyperFrames 的视觉复核方法](https://github.com/heygen-com/hyperframes/blob/main/skills/hyperframes/references/review.md)

这些是创作方法参考，随附试镜和检查程序可独立运行。
