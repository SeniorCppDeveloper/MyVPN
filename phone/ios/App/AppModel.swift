import Foundation
import NetworkExtension

final class AppModel: ObservableObject {
    @Published var user = ""
    @Published var pass = ""
    @Published var key = ""
    @Published var message = ""
    @Published var busy = false
    @Published var account: [String: Any]? = Store.account

    var isLoggedIn: Bool { Store.token != nil }

    var isPremium: Bool {
        guard let exp = account?["sub_expire"] as? TimeInterval else { return false }
        return exp > Date().timeIntervalSince1970
    }

    init() {
        restore()
    }

    func restore() {
        guard let token = Store.token else { return }
        Api.call("GET", "/api/me", token: token) { res in
            DispatchQueue.main.async {
                if res.ok, let json = res.json {
                    self.account = json
                    Store.account = json
                } else if res.code == 401 {
                    self.logoutLocal()
                }
            }
        }
    }

    func login(register: Bool) {
        let u = user.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !u.isEmpty, !pass.isEmpty, !busy else { return }
        if register && (u.count < 3 || pass.count < 6) {
            message = "Логин от 3 символов, пароль от 6"
            return
        }
        busy = true
        message = ""
        Api.call("POST", register ? "/api/register" : "/api/login",
                 body: ["login": u, "password": pass]) { res in
            guard res.ok, let token = res.json?["token"] as? String else {
                DispatchQueue.main.async {
                    self.busy = false
                    self.message = res.error ?? "Ошибка"
                }
                return
            }
            Api.call("GET", "/api/me", token: token) { me in
                DispatchQueue.main.async {
                    self.busy = false
                    if me.ok, let json = me.json {
                        Store.token = token
                        Store.account = json
                        self.account = json
                        self.user = ""
                        self.pass = ""
                        self.message = ""
                    } else {
                        self.message = me.error ?? "Ошибка"
                    }
                }
            }
        }
    }

    func refresh() {
        guard let token = Store.token, !busy else { return }
        busy = true
        Api.call("GET", "/api/me", token: token) { res in
            DispatchQueue.main.async {
                self.busy = false
                if res.ok, let json = res.json {
                    self.account = json
                    Store.account = json
                } else if res.code == 401 {
                    self.logoutLocal()
                } else {
                    self.message = res.error ?? "Ошибка"
                }
            }
        }
    }

    func redeem() {
        let k = key.trimmingCharacters(in: .whitespacesAndNewlines)
        guard k.count == 20, let token = Store.token, !busy else {
            message = "Неверный формат ключа"
            return
        }
        busy = true
        message = ""
        Api.call("POST", "/api/redeem", token: token, body: ["key": k]) { res in
            DispatchQueue.main.async {
                self.busy = false
                if res.ok {
                    let days = res.json?["days"] as? Int ?? 0
                    self.key = ""
                    self.message = "Ключ активирован: +\(days) дн."
                    self.refresh()
                } else if res.code == 401 {
                    self.logoutLocal()
                } else {
                    self.message = res.error ?? "Ошибка"
                }
            }
        }
    }

    func toggle() {
        let tunnel = TunnelManager.shared
        if tunnel.status == .connected || tunnel.status == .connecting {
            tunnel.stop()
            return
        }
        guard let token = Store.token else { return }
        if !isPremium {
            message = "Нужна подписка"
            return
        }
        busy = true
        message = ""
        Api.call("POST", "/api/config", token: token,
                 body: ["device": Store.deviceId]) { res in
            DispatchQueue.main.async {
                self.busy = false
                if res.code == 401 {
                    self.logoutLocal()
                    return
                }
                guard res.ok, let cfg = res.json?["config"] as? String else {
                    self.message = res.error ?? "Не удалось получить конфиг"
                    return
                }
                tunnel.start(configJson: cfg) { error in
                    DispatchQueue.main.async {
                        if let error = error {
                            self.message = error.localizedDescription
                        }
                    }
                }
            }
        }
    }

    func logout() {
        if TunnelManager.shared.status == .connected {
            TunnelManager.shared.stop()
        }
        let token = Store.token
        logoutLocal()
        if let token = token {
            Api.call("POST", "/api/logout", token: token, completion: { _ in })
        }
    }

    private func logoutLocal() {
        Store.token = nil
        Store.account = nil
        account = nil
        message = ""
    }
}
