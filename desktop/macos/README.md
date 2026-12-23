# macOS

Нужны Python 3 и права root для создания `utun9` и смены маршрута.

```
sh install.sh
```

`install.sh` соберёт `hev-socks5-tunnel` в `~/.local/bin`. Скачайте `xray` с https://github.com/XTLS/Xray-core/releases (вариант для macOS/arm64 или x86_64) и положите рядом. Другую папку можно задать через `GLOAMVPN_BIN`.

```
python3 gloam.py register логин пароль
python3 gloam.py login логин пароль
python3 gloam.py me
python3 gloam.py redeem КЛЮЧ
sudo python3 gloam.py connect
python3 gloam.py logout
```

`Ctrl+C` отключает туннель и возвращает прежний default-маршрут.
