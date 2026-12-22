# Gloam VPN для iOS

SwiftUI + NetworkExtension (`PacketTunnelProvider`). Ядро Xray берётся из `libXray`, туннель — из `Tun2SocksKit` (`hev-socks5-tunnel`). API, пин сертификата и VLESS + Reality те же, что в Android и Windows.

Сборка на Mac:

1. Получить `LibXray.xcframework`: `python3 build/main.py apple go` из https://github.com/XTLS/libXray и положить в `ios/Vendor/`.
2. Установить XcodeGen: `brew install xcodegen`.
3. В папке `ios`: `xcodegen generate` и открыть `GloamVPN.xcodeproj`.
4. В Xcode выбрать Team с entitlement `packet-tunnel-provider`, собрать на устройство и установить.

App Group и Bundle ID в `project.yml`, `*.entitlements` и `Shared/Cfg.swift` должны совпадать с твоим Apple Developer аккаунтом.
