#!/usr/bin/env bash
set -euo pipefail

if [[ "$(uname -s)" != "Darwin" ]]; then
    echo "error: this packaging script targets macOS only" >&2
    exit 1
fi

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT/build-release}"
DIST_DIR="${DIST_DIR:-$ROOT/dist}"
ARCHS="${ARCHS:-arm64;x86_64}"

# Reuse already-fetched GLFW/GLM sources when GitHub is unreachable.
CMAKE_DEPS=()
for dep in glfw glm; do
    src="$ROOT/build/_deps/${dep}-src"
    if [[ -d "$src" ]]; then
        upper="$(echo "$dep" | tr '[:lower:]' '[:upper:]')"
        CMAKE_DEPS+=("-DFETCHCONTENT_SOURCE_DIR_${upper}=$src")
    fi
done

cmake -S "$ROOT" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_ARCHITECTURES="$ARCHS" "${CMAKE_DEPS[@]}"
cmake --build "$BUILD_DIR" -j"$(sysctl -n hw.ncpu)"

APP="$BUILD_DIR/CS3D.app"
if [[ ! -d "$APP" ]]; then
    echo "error: $APP was not produced" >&2
    exit 1
fi

VERSION="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' \
    "$APP/Contents/Info.plist" 2>/dev/null || echo "1.0")"

mkdir -p "$DIST_DIR"
rm -rf "$DIST_DIR/CS3D.app" "$DIST_DIR/stage"
ditto "$APP" "$DIST_DIR/CS3D.app"
xattr -cr "$DIST_DIR/CS3D.app" 2>/dev/null || true
codesign --force --deep --sign - "$DIST_DIR/CS3D.app" >/dev/null 2>&1 || true

STAGE="$DIST_DIR/stage"
mkdir -p "$STAGE"
ditto "$DIST_DIR/CS3D.app" "$STAGE/CS3D.app"
cat > "$STAGE/README.txt" <<'EOF'
CS3D — Counter-Strike 风格的 3D 单人 FPS（OpenGL / GLFW）

运行环境
- macOS 11 或更新（Apple Silicon / Intel）
- 首次启动若被系统拦截：右键 CS3D.app -> 打开，或到
  系统设置 -> 隐私与安全性 允许打开

安装
1. 解压 zip
2. 把 CS3D.app 拖进「应用程序」
3. 双击启动（默认全屏，F11 切换窗口/全屏）

基本操作
- WASD 移动，Shift 静步，空格跳跃，鼠标左键开火
- 1 手枪 / 2-6 主武器，Q/E 循环切枪，R 换弹
- B 购买菜单（出生点区域），Tab 战绩，Esc 暂停
- G 破片 / H 闪光 / V 烟雾，F 长按安包（A/B 点）
- [ / ] 调灵敏度，- / = 调音量，M 静音，C 换准星颜色

配置保存在 ~/Library/Application Support/CS3D/。
EOF
rm -rf "$DIST_DIR/CS3D.app"

ZIP="$DIST_DIR/CS3D-$VERSION-macOS.zip"
rm -f "$ZIP"
ditto -c -k --sequesterRsrc "$STAGE" "$ZIP"
rm -rf "$STAGE"

echo "Packaged: $ZIP"
echo "Share the zip with your teammates; they unzip it and run CS3D.app."
