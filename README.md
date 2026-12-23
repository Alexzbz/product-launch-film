# Product Launch Film · 发布会概念片导演

把产品资料、Demo 或已有工程转成一支发布短片。这个 Skill 从一个能看见的变化出发，安排镜头、转场和声音，再检查导出的 MP4。也可以只生成脚本或分镜。

## 在 Codex 中使用

下载并解压仓库，将包含 `SKILL.md` 的目录命名为 `product-launch-film`，放入 `~/.codex/skills/`。重启 Codex 后，附上产品资料并试试下面的提示词。

> 使用 $product-launch-film，为这段软件录屏设计一支 25 秒的发布短片。用同一个任务展示操作前后的差别。先给我逐镜头分镜，标明时长、画面和声音落点。

## 本地预览

[示例工程](assets/studio/) 使用 Python 3、Pillow、NumPy 和 C++17 编译器。导出视频还需要 FFmpeg。建议在 Linux 或 macOS 下从仓库根目录运行。输出文件名必须尚未使用。

```sh
python3 -m pip install pillow numpy
python3 assets/studio/render.py preview.png --still 2
python3 assets/studio/render.py preview.mp4 --width 960 --fps 25
```

修改 [scene.py](assets/studio/scene.py) 可调整场景。正式制作前，先用单帧检查构图和材质。

## 制作参考

- [Skill 说明](SKILL.md) 介绍从需求到交付的流程。
- [导演手册](references/direction.md) 讲解叙事、镜头和转场。
- [制作手册](references/production.md) 说明渲染和复核方法。
- [复核脚本](scripts/review.py) 用于检查视频，运行 `python3 scripts/review.py --help` 查看参数。
