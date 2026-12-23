import Foundation

struct TunedConfig {
    let json: String
    let socksPort: Int
}

enum XrayConfig {
    static func prepare(_ text: String) -> TunedConfig? {
        guard let data = text.data(using: .utf8),
              var cfg = (try? JSONSerialization.jsonObject(with: data)) as? [String: Any] else {
            return nil
        }
        var inbounds = cfg["inbounds"] as? [[String: Any]] ?? []
        var index = inbounds.firstIndex { ($0["protocol"] as? String) == "socks" }
        if index == nil {
            inbounds.append([
                "tag": "socks",
                "port": 10808,
                "listen": "127.0.0.1",
                "protocol": "socks",
                "settings": ["auth": "noauth", "udp": true]
            ])
            index = inbounds.count - 1
        }
        guard let idx = index else { return nil }
        var socks = inbounds[idx]
        if ((socks["listen"] as? String)?.isEmpty ?? true) {
            socks["listen"] = "127.0.0.1"
        }
        let port = (socks["port"] as? Int) ?? 10808
        inbounds[idx] = socks
        cfg["inbounds"] = inbounds
        if var outbounds = cfg["outbounds"] as? [[String: Any]] {
            for i in 0..<outbounds.count {
                let proto = outbounds[i]["protocol"] as? String ?? ""
                guard proto == "vless" || proto == "vmess" || proto == "trojan" else { continue }
                var ss = outbounds[i]["streamSettings"] as? [String: Any] ?? [:]
                var sock = ss["sockopt"] as? [String: Any] ?? [:]
                if sock["tcpKeepAliveIdle"] == nil { sock["tcpKeepAliveIdle"] = 30 }
                if sock["tcpKeepAliveInterval"] == nil { sock["tcpKeepAliveInterval"] = 30 }
                if sock["tcpNoDelay"] == nil { sock["tcpNoDelay"] = true }
                ss["sockopt"] = sock
                outbounds[i]["streamSettings"] = ss
            }
            cfg["outbounds"] = outbounds
        }
        guard JSONSerialization.isValidJSONObject(cfg),
              let out = try? JSONSerialization.data(withJSONObject: cfg) else { return nil }
        return TunedConfig(json: String(data: out, encoding: .utf8) ?? "", socksPort: port)
    }
}
