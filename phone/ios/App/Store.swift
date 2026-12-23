import Foundation
import Security

enum Store {
    private static let service = "com.nullvpn.app"
    private static let defaults = UserDefaults(suiteName: Cfg.appGroup) ?? .standard

    static var token: String? {
        get {
            let query: [String: Any] = [
                kSecClass as String: kSecClassGenericPassword,
                kSecAttrService as String: service,
                kSecAttrAccount as String: "token",
                kSecReturnData as String: true,
                kSecMatchLimit as String: kSecMatchLimitOne
            ]
            var item: CFTypeRef?
            guard SecItemCopyMatching(query as CFDictionary, &item) == errSecSuccess,
                  let data = item as? Data,
                  let text = String(data: data, encoding: .utf8) else { return nil }
            return text
        }
        set {
            let base: [String: Any] = [
                kSecClass as String: kSecClassGenericPassword,
                kSecAttrService as String: service,
                kSecAttrAccount as String: "token"
            ]
            SecItemDelete(base as CFDictionary)
            if let newValue = newValue, let data = newValue.data(using: .utf8) {
                var add = base
                add[kSecValueData as String] = data
                add[kSecAttrAccessible as String] = kSecAttrAccessibleAfterFirstUnlock
                SecItemAdd(add as CFDictionary, nil)
            }
        }
    }

    static var deviceId: String {
        if let id = defaults.string(forKey: "device"), !id.isEmpty { return id }
        let id = UUID().uuidString.replacingOccurrences(of: "-", with: "").lowercased()
        defaults.set(id, forKey: "device")
        return id
    }

    static var account: [String: Any]? {
        get { defaults.dictionary(forKey: "account") }
        set { defaults.set(newValue, forKey: "account") }
    }
}
