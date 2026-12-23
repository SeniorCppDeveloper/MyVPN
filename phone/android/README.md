# Android

Здесь лежат `AndroidManifest.xml`, Kotlin-исходники (`com.nullvpn.app`) и `res/`.

Установка:

1. Создать проект в Android Studio с пакетом `com.nullvpn.app` (minSdk 26+).
2. Скопировать содержимое этой папки в `app/src/main/`.
3. Подключить `libv2ray` (ядро Xray для Android) и `hev-socks5-tunnel.aar` (`hev.htproxy.TProxyService`) в `app/build.gradle.kts` и `app/libs/`.
4. Собрать APK и установить на телефон.

При первом подключении Android запросит разрешение VPN. Войти, активировать ключ, нажать подключить.
