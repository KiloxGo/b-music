## B Music

轻量音乐播放器

## 构建

```bash
pip install fonttools

cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

`assets/app.ico` 由 `assets/images/logo.svg` 生成：

```bash
magick -background none -density 384 assets/images/logo.svg -define icon:auto-resize=256,128,96,64,48,40,32,24,20,16 assets/app.ico
```