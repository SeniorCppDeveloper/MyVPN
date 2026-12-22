import Foundation
import NetworkExtension
import Tun2SocksKit

final class PacketTunnelProvider: NEPacketTunnelProvider {
    private var xrayRunning = false

    override func startTunnel(options: [String: Any]? = nil, completionHandler: @escaping (Error?) -> Void) {
        guard let raw = (protocolConfiguration as? NETunnelProviderProtocol)?.providerConfiguration?["config"] as? String,
              let tuned = XrayConfig.prepare(raw) else {
            completionHandler(makeError(1, "Нет конфига"))
            return
        }
        let started = XrayBridge.start(tuned.json)
        guard started.ok else {
            completionHandler(makeError(2, started.error ?? "Ошибка Xray"))
            return
        }
        xrayRunning = true
        guard socksReady(tuned.socksPort, timeout: 8.0) else {
            XrayBridge.stop()
            xrayRunning = false
            completionHandler(makeError(3, "SOCKS не ответил"))
            return
        }
        let settings = NEPacketTunnelNetworkSettings(tunnelRemoteAddress: Cfg.serverAddress)
        let ipv4 = NEIPv4Settings(addresses: ["10.10.0.2"], subnetMasks: ["255.255.255.0"])
        ipv4.includedRoutes = [NEIPv4Route.default()]
        settings.ipv4Settings = ipv4
        settings.dnsSettings = NEDNSSettings(servers: ["1.1.1.1", "8.8.8.8"])
        settings.mtu = 1400
        setTunnelNetworkSettings(settings) { error in
            if let error = error {
                XrayBridge.stop()
                self.xrayRunning = false
                completionHandler(error)
                return
            }
            let yaml = HevConfig.yaml(socksPort: tuned.socksPort)
            DispatchQueue.global(qos: .userInitiated).async {
                let code = Socks5Tunnel.run(withConfig: .string(content: yaml))
                if code != 0 {
                    NSLog("hev-socks5-tunnel: %d", code)
                }
            }
            completionHandler(nil)
        }
    }

    override func stopTunnel(with reason: NEProviderStopReason, completionHandler: @escaping () -> Void) {
        Socks5Tunnel.quit()
        if xrayRunning {
            XrayBridge.stop()
            xrayRunning = false
        }
        completionHandler()
    }

    private func socksReady(_ port: Int, timeout: TimeInterval) -> Bool {
        let deadline = Date().timeIntervalSinceNow + timeout
        while Date() < deadline {
            let fd = socket(AF_INET, SOCK_STREAM, 0)
            if fd >= 0 {
                var addr = sockaddr_in()
                addr.sin_family = sa_family_t(AF_INET)
                addr.sin_port = in_port_t(UInt16(port).bigEndian)
                addr.sin_addr = in_addr(s_addr: inet_addr("127.0.0.1"))
                let result = withUnsafePointer(to: &addr) { ptr in
                    ptr.withMemoryRebound(to: sockaddr.self, capacity: 1) { sa in
                        connect(fd, sa, socklen_t(MemoryLayout<sockaddr>.size))
                    }
                }
                close(fd)
                if result == 0 { return true }
            }
            Thread.sleep(forTimeInterval: 0.1)
        }
        return false
    }

    private func makeError(_ code: Int, _ text: String) -> Error {
        NSError(domain: "GloamVPN", code: code, userInfo: [NSLocalizedDescriptionKey: text])
    }
}
