#!/bin/sh
set -e
BIN="${GLOAMVPN_BIN:-$HOME/.local/bin}"
mkdir -p "$BIN"
if ! command -v xray >/dev/null 2>&1 && [ ! -x "$BIN/xray" ]; then
  echo "Скачайте xray с https://github.com/XTLS/Xray-core/releases и положите в $BIN"
fi
if [ ! -x "$BIN/hev-socks5-tunnel" ]; then
  tmp=$(mktemp -d)
  git clone --recursive https://github.com/heiher/hev-socks5-tunnel "$tmp/hev"
  make -C "$tmp/hev"
  cp "$tmp/hev/bin/hev-socks5-tunnel" "$BIN/"
  rm -rf "$tmp"
fi
echo "Готово. Папка бинарников: $BIN"
