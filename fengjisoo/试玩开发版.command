#!/bin/zsh
# Local development player only. No recording, bundle, installer or copy step.
set -eu
cd -- "${0:A:h}"
echo '一口老街 · 从当前源码启动'
echo '初次启动需要编译。编译完成后会自动打开游戏窗口。'
/usr/bin/make -s -j 2 player
exec ./.work/OldStreet "$@"
