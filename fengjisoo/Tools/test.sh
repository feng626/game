#!/bin/zsh
set -eu
cd "${0:A:h:h}"
mkdir -p .work
clang++ -std=c++20 -O1 -g -Wall -Wno-unused-variable Game/*.cpp Tests/TestPlay.cpp -o .work/gameTests
.work/gameTests
