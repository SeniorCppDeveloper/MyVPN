# MyVPN

Gloam VPN — клиент для Android, Windows, Linux, MacOs, IOS

## Структура

```
desktop/
  windows/   GloamVPN.exe, xray.exe, hev-socks5-tunnel.exe, wintun.dll, main.cpp
  linux/     клиент на Python + install.sh
  macos/     клиент на Python + install.sh
phone/
  android/   Kotlin-исходники, AndroidManifest.xml, res/
  ios/       Swift + NetworkExtension, project.yml
```

## Windows

1. Открыть `desktop/windows/`, запустить `GloamVPN.exe` от имени администратора (нужен `wintun.dll`).
2. Зарегистрироваться или войти, активировать ключ в разделе подписки.
3. Нажать «Подключить». В той же папке должны лежать `xray.exe`, `hev-socks5-tunnel.exe`, `wintun.dll`.

Исходник — `desktop/windows/main.cpp`.

## Linux

1. `cd desktop/linux`
2. `sh install.sh` — соберёт `hev-socks5-tunnel` в `~/.local/bin`; `xray` скачать с https://github.com/XTLS/Xray-core/releases и положить туда же (или задать папку через `GLOAMVPN_BIN`).
3. `python3 gloam.py register логин пароль` (или `login`), затем `python3 gloam.py redeem КЛЮЧ`.
4. `sudo python3 gloam.py connect` — подключение, `Ctrl+C` — отключение и восстановление маршрутов.

Нужны Python 3, root и `/dev/net/tun`.

## macOS

1. `cd desktop/macos`
2. `sh install.sh`, при необходимости положить `xray` в `~/.local/bin`.
3. `python3 gloam.py register логин пароль` / `login` / `redeem КЛЮЧ`.
4. `sudo python3 gloam.py connect`, `Ctrl+C` для отключения.

Используется `utun9`; при выходе маршрут восстанавливается.

## Android

Папка `phone/android/` содержит `AndroidManifest.xml`, исходники Kotlin и `res/` для проекта Android Studio (`app/src/main/`). Нужны `libv2ray` и `hev-socks5-tunnel.aar`, подключённые как зависимости. После сборки APK: разрешить VPN при первом подключении, войти и нажать подключить.

Подробнее: `phone/android/README.md`.

## iOS

Сборка только на Mac с Xcode и Apple Developer (entitlement `packet-tunnel-provider`):

1. Собрать `LibXray.xcframework` командой `python3 build/main.py apple go` из https://github.com/XTLS/libXray и положить в `phone/ios/Vendor/`.
2. `brew install xcodegen`, в папке `phone/ios`: `xcodegen generate`.
3. Открыть `GloamVPN.xcodeproj`, выбрать Team, собрать и установить на iPhone. `Tun2SocksKit` подтянется через SPM.

Подробнее: `phone/ios/README.md`.

## Общие команды (Linux / macOS)

| Команда | Что делает |
| --- | --- |
| `python3 gloam.py register логин пароль` | регистрация |
| `python3 gloam.py login логин пароль` | вход |
| `python3 gloam.py me` | подписка и трафик |
| `python3 gloam.py redeem КЛЮЧ` | активация ключа (20 символов) |
| `sudo python3 gloam.py connect` | подключить туннель |
| `python3 gloam.py status` | состояние сохранённой сессии |
| `python3 gloam.py logout` | выход |
