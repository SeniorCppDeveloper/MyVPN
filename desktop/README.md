# Gloam VPN для Linux и macOS

Нужны root, `xray` и `hev-socks5-tunnel`.

Установка: `sh install.sh` (если попросит, скачать `xray` с https://github.com/XTLS/Xray-core/releases в `~/.local/bin`).

```
python3 gloam.py register логин пароль
python3 gloam.py login логин пароль
python3 gloam.py me
python3 gloam.py redeem КЛЮЧ
sudo python3 gloam.py connect
python3 gloam.py status
python3 gloam.py logout
```

Папку с `xray` и `hev-socks5-tunnel` можно задать через `GLOAMVPN_BIN`.
