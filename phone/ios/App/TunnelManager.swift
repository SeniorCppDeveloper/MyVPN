import Foundation
import NetworkExtension

final class TunnelManager: NSObject, ObservableObject {
    static let shared = TunnelManager()

    @Published var status: NEVPNStatus = .invalid
    private var manager: NETunnelProviderManager?

    override init() {
        super.init()
        NotificationCenter.default.addObserver(
            self,
            selector: #selector(statusChanged),
            name: .NEVPNStatusDidChange,
            object: nil
        )
        reload()
    }

    @objc private func statusChanged() {
        let current = manager?.connection.status ?? .invalid
        DispatchQueue.main.async { self.status = current }
    }

    private func reload() {
        NETunnelProviderManager.loadAllFromPreferences { [weak self] managers, _ in
            let found = managers?.first {
                ($0.protocolConfiguration as? NETunnelProviderProtocol)?.providerBundleIdentifier == Cfg.tunnelBundleId
            } ?? NETunnelProviderManager()
            found.localizedDescription = "Gloam VPN"
            let proto = (found.protocolConfiguration as? NETunnelProviderProtocol) ?? NETunnelProviderProtocol()
            proto.providerBundleIdentifier = Cfg.tunnelBundleId
            proto.serverAddress = Cfg.serverAddress
            found.protocolConfiguration = proto
            found.isEnabled = true
            self?.manager = found
            self?.statusChanged()
        }
    }

    func start(configJson: String, completion: @escaping (Error?) -> Void) {
        NETunnelProviderManager.loadAllFromPreferences { [weak self] managers, error in
            if let error = error {
                completion(error)
                return
            }
            let manager = managers?.first {
                ($0.protocolConfiguration as? NETunnelProviderProtocol)?.providerBundleIdentifier == Cfg.tunnelBundleId
            } ?? NETunnelProviderManager()
            manager.localizedDescription = "Gloam VPN"
            let proto = (manager.protocolConfiguration as? NETunnelProviderProtocol) ?? NETunnelProviderProtocol()
            proto.providerBundleIdentifier = Cfg.tunnelBundleId
            proto.serverAddress = Cfg.serverAddress
            var pc = proto.providerConfiguration ?? [:]
            pc["config"] = configJson
            proto.providerConfiguration = pc
            manager.protocolConfiguration = proto
            manager.isEnabled = true
            self?.manager = manager
            manager.saveToPreferences { error in
                if let error = error {
                    completion(error)
                    return
                }
                manager.loadFromPreferences { error in
                    if let error = error {
                        completion(error)
                        return
                    }
                    guard let session = manager.connection as? NETunnelProviderSession else {
                        completion(NSError(domain: "GloamVPN", code: 2,
                                           userInfo: [NSLocalizedDescriptionKey: "Нет сессии VPN"]))
                        return
                    }
                    do {
                        try session.startTunnel(options: nil)
                        completion(nil)
                    } catch {
                        completion(error)
                    }
                }
            }
        }
    }

    func stop() {
        manager?.connection.stopTunnel()
    }
}
