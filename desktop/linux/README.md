# Linux

Нужны Python 3, root и `/dev/net/tun`.

```
sh install.sh
```

`install.sh` соберёт `hev-socks5-tunnel` в `~/.local/bin`. Скачайте `xray` с https://github.com/XTLS/Xray-core/releases и положите рядом. Другую папку можно задать через `GLOAMVPN_BIN`.

```
python3 gloam.py register логин пароль
python3 gloam.py login логин пароль
python3 gloam.py me
python3 gloam.py redeem КЛЮЧ
sudo python3 gloam.py connect
python3 gloam.py logout
```

`Ctrl+C` отключает туннель и восстанавливает маршруты.
