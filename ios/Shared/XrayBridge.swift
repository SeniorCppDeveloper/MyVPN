import Foundation

enum XrayBridge {
    static func invoke(_ method: String, payload: [String: Any] = [:]) -> (ok: Bool, error: String?) {
        let request: [String: Any] = [
            "apiVersion": 3,
            "method": method,
            "payload": payload
        ]
        guard let data = try? JSONSerialization.data(withJSONObject: request),
              let text = String(data: data, encoding: .utf8),
              let cRequest = strdup(text) else {
            return (false, "json")
        }
        defer { free(cRequest) }
        guard let cResponse = CGoInvoke(cRequest) else {
            return (false, "libXray")
        }
        let response = String(cString: cResponse)
        CGoFree(cResponse)
        guard let rdata = response.data(using: .utf8),
              let obj = (try? JSONSerialization.jsonObject(with: rdata)) as? [String: Any] else {
            return (false, "response")
        }
        let ok = obj["success"] as? Bool ?? false
        return (ok, ok ? nil : (obj["error"] as? String ?? "libXray"))
    }

    static func start(_ configJson: String) -> (ok: Bool, error: String?) {
        invoke("runXray", payload: ["xrayJson": configJson])
    }

    static func stop() {
        _ = invoke("stopXray")
    }
}
