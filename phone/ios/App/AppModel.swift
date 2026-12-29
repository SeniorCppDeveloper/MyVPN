import Combine
import Darwin
import Foundation
import NetworkExtension
import UIKit

enum AppScreen {
    case login, register, main, sub, settings
}

enum VState {
    case off, connecting, on
}

struct PlanItem {
    let months: Int
    let days: Int
    let price: Int
    let code: String
}

let plans = [
    PlanItem(months: 1, days: 30, price: 179, code: "1m"),
    PlanItem(months: 3, days: 90, price: 449, code: "3m"),
    PlanItem(months: 12, days: 365, price: 1520, code: "12m")
]
let basePrice = 199
let periodSec: TimeInterval = 30 * 86400
let gbSize: Double = 1073741824

private func keyAllowed(_ c: Character) -> Bool {
    (c >= "A" && c <= "Z") || (c >= "2" && c <= "7")
}

func filterKey(_ s: String) -> String {
    String(s.uppercased().filter(keyAllowed).prefix(20))
}

func fmtKey(_ raw: String) -> String {
    var out = ""
    for (i, ch) in raw.enumerated() {
        if i > 0 && i % 5 == 0 { out.append("-") }
        out.append(ch)
    }
    return out
}

private func numVal(_ v: Any?) -> TimeInterval {
    if let i = v as? Int { return TimeInterval(i) }
    if let d = v as? Double { return d }
    if let n = v as? NSNumber { return n.doubleValue }
    if let s = v as? String { return TimeInterval(s) ?? 0 }
    return 0
}

private func ap(_ v: Float, _ target: Float, _ rate: Float, _ dt: Float) -> Float {
    v + (target - v) * min(1, rate * dt)
}

private func tcpPing(host: String, port: Int32, timeoutMs: Int32) -> Int {
    let fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)
    if fd < 0 { return -1 }
    defer { close(fd) }

    var flags = fcntl(fd, F_GETFL, 0)
    if flags < 0 { flags = 0 }
    _ = fcntl(fd, F_SETFL, flags | O_NONBLOCK)

    var addr = sockaddr_in()
    addr.sin_len = UInt8(MemoryLayout<sockaddr_in>.size)
    addr.sin_family = sa_family_t(AF_INET)
    addr.sin_port = in_port_t(UInt16(port).bigEndian)
    addr.sin_addr = in_addr(s_addr: inet_addr(host))

    let t0 = Date().timeIntervalSince1970
    let rc = withUnsafePointer(to: &addr) { ptr in
        ptr.withMemoryRebound(to: sockaddr.self, capacity: 1) { sa in
            connect(fd, sa, socklen_t(MemoryLayout<sockaddr_in>.size))
        }
    }
    if rc != 0 {
        if errno != EINPROGRESS { return -1 }
        var wf = fd_set()
        fdZero(&wf)
        fdSet(fd, &wf)
        var tv = timeval(tv_sec: Int(timeoutMs / 1000), tv_usec: Int32((timeoutMs % 1000) * 1000))
        let sr = select(fd + 1, nil, &wf, nil, &tv)
        if sr <= 0 { return -1 }
        var soerr: Int32 = 0
        var slen = socklen_t(MemoryLayout<Int32>.size)
        if getsockopt(fd, SOL_SOCKET, SO_ERROR, &soerr, &slen) != 0 || soerr != 0 { return -1 }
    }
    let ms = Int((Date().timeIntervalSince1970 - t0) * 1000)
    return max(1, ms)
}

private func fdZero(_ set: inout fd_set) {
    set.fds_bits = (0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)
}

private func fdSet(_ fd: Int32, _ set: inout fd_set) {
    let idx = Int(fd) / (MemoryLayout<Int32>.size * 8)
    let bit = Int32(1 << (Int(fd) % (MemoryLayout<Int32>.size * 8)))
    withUnsafeMutablePointer(to: &set.fds_bits) { ptr in
        ptr.withMemoryRebound(to: Int32.self, capacity: 32) { arr in
            if idx >= 0 && idx < 32 { arr[idx] |= bit }
        }
    }
}

private func readUtunBytes() -> (UInt64, UInt64)? {
    var head: UnsafeMutablePointer<ifaddrs>?
    guard getifaddrs(&head) == 0, let first = head else { return nil }
    defer { freeifaddrs(head) }

    var names = Set<String>()
    var cur: UnsafeMutablePointer<ifaddrs>? = first
    while let p = cur {
        let name = String(cString: p.pointee.ifa_name)
        if name.hasPrefix("utun"), let addr = p.pointee.ifa_addr, addr.pointee.sa_family == UInt8(AF_INET) {
            var host = [CChar](repeating: 0, count: Int(NI_MAXHOST))
            if getnameinfo(addr, socklen_t(MemoryLayout<sockaddr_in>.size), &host, socklen_t(host.count), nil, 0, NI_NUMERICHOST) == 0 {
                if String(cString: host) == "10.10.0.2" { names.insert(name) }
            }
        }
        cur = p.pointee.ifa_next
    }
    if names.isEmpty { return nil }

    var rx: UInt64 = 0
    var tx: UInt64 = 0
    var found = false
    cur = first
    while let p = cur {
        let name = String(cString: p.pointee.ifa_name)
        if names.contains(name), let addr = p.pointee.ifa_addr, addr.pointee.sa_family == UInt8(AF_LINK), let data = p.pointee.ifa_data {
            let d = data.assumingMemoryBound(to: if_data.self).pointee
            rx &+= UInt64(d.ifi_ibytes)
            tx &+= UInt64(d.ifi_obytes)
            found = true
        }
        cur = p.pointee.ifa_next
    }
    return found ? (rx, tx) : nil
}

final class AppModel: ObservableObject {
    @Published var screen: AppScreen = .login
    @Published var inputUser = ""
    @Published var inputPass = ""
    @Published var loginError = ""
    @Published var inputKey = ""
    @Published var keyMsg = ""
    @Published var keyMsgOk = false
    @Published var keyMsgT: Float = 0
    @Published var selPlan = 1
    @Published var snowEnabled: Bool
    @Published var busy = false
    @Published var authBusy = false
    @Published var keyBusy = false
    @Published var errMsg = ""
    @Published var errUntil: TimeInterval = 0
    @Published var trafficShown: Float = 0
    @Published var periodBar: Float = 0
    @Published var connectedAt: TimeInterval = 0
    @Published var account: [String: Any]? = nil
    @Published var avatarImage: UIImage?
    @Published var clock: TimeInterval = Date().timeIntervalSince1970
    @Published var ping: Int = -1
    @Published var pings: [Int] = []
    @Published var downSpeed: Float = 0
    @Published var upSpeed: Float = 0

    private var refreshing = false
    private var lastRefresh: TimeInterval = 0
    private var wasOn = false
    private var lastSample: TimeInterval = 0
    private var lastKick: TimeInterval = 0
    private var lastRx: UInt64 = 0
    private var lastTx: UInt64 = 0
    private var haveBase = false
    private var failStreak = 0
    private var sampling = false
    private var stopRequested = false
    private var autoStopping = false
    private var timer: Timer?

    init() {
        snowEnabled = UserDefaults.standard.object(forKey: "snowEnabled") as? Bool ?? true
        let t = Timer(timeInterval: 0.1, repeats: true) { [weak self] _ in
            self?.tick(dt: 0.1)
        }
        timer = t
        RunLoop.main.add(t, forMode: .common)
        if TunnelManager.shared.status == .connected {
            connectedAt = Date().timeIntervalSince1970
            wasOn = true
        }
        restore()
    }

    deinit {
        timer?.invalidate()
    }

    var vstate: VState {
        if busy { return .connecting }
        if stopRequested { return .off }
        switch TunnelManager.shared.status {
        case .connected: return .on
        case .connecting, .reasserting: return .connecting
        default: return .off
        }
    }

    var subExpire: TimeInterval { numVal(account?["sub_expire"]) }
    var periodStart: TimeInterval { numVal(account?["period_start"]) }
    var traffic: TimeInterval { numVal(account?["traffic"]) }
    var userName: String { account?["login"] as? String ?? "" }

    func isPremium() -> Bool {
        subExpire > Date().timeIntervalSince1970
    }

    func daysLeftSub() -> Int {
        let d = subExpire - Date().timeIntervalSince1970
        return d <= 0 ? 0 : Int(ceil(d / 86400))
    }

    func fmtDate(_ t: TimeInterval) -> String {
        let f = DateFormatter()
        f.dateFormat = "dd.MM.yyyy"
        return f.string(from: Date(timeIntervalSince1970: t))
    }

    func periodFrac() -> Float {
        guard periodStart > 0 else { return 0 }
        let f = (Date().timeIntervalSince1970 - periodStart) / periodSec
        return Float(min(1, max(0, f)))
    }

    private func tick(dt: Float) {
        let now = Date().timeIntervalSince1970
        if Int(now * 2) != Int(clock * 2) { clock = now }
        if !errMsg.isEmpty && now >= errUntil { errMsg = "" }
        if keyMsgT > 0 { keyMsgT = max(0, keyMsgT - dt) }
        if account != nil {
            trafficShown = ap(trafficShown, Float(traffic / gbSize), 6, dt)
            periodBar = ap(periodBar, isPremium() ? periodFrac() : 0, 4, dt)
        }
        let st = vstate
        let rawStatus = TunnelManager.shared.status
        if stopRequested && rawStatus != .connected && rawStatus != .connecting && rawStatus != .reasserting {
            stopRequested = false
        }
        if st == .on && !wasOn {
            connectedAt = now
            lastSample = now
            lastKick = now
            haveBase = false
            downSpeed = 0
            upSpeed = 0
            failStreak = 0
            ping = -1
            pings = []
            sample()
        } else if st == .on && now - lastKick >= 0.8 {
            sample()
        }
        wasOn = st == .on
        if st != .on {
            downSpeed *= 0.9
            upSpeed *= 0.9
            autoStopping = false
        }

        if account != nil {
            if st == .on && !busy && !isPremium() && !autoStopping {
                autoStopping = true
                showError("Подписка истекла")
                toggle()
            }
            if now - lastRefresh >= 15 {
                lastRefresh = now
                refresh()
            }
        }
    }

    private func sample() {
        if sampling { return }
        sampling = true
        lastKick = Date().timeIntervalSince1970
        DispatchQueue.global(qos: .utility).async {
            let bytes = readUtunBytes()
            let p = tcpPing(host: "1.1.1.1", port: 443, timeoutMs: 1500)
            DispatchQueue.main.async { [weak self] in
                guard let self = self else { return }
                self.sampling = false
                self.onSample(bytes: bytes, ping: p)
            }
        }
    }

    private func onSample(bytes: (UInt64, UInt64)?, ping p: Int) {
        if vstate != .on { return }
        let now = Date().timeIntervalSince1970
        let secs = Float(now - lastSample)
        lastSample = now
        if p >= 0 {
            failStreak = 0
            ping = p
            pings.append(p)
            if pings.count > 40 { pings.removeFirst() }
        } else {
            failStreak += 1
            ping = -1
        }
        if let (rx, tx) = bytes {
            if haveBase && rx >= lastRx && tx >= lastTx && secs > 0 {
                downSpeed += (Float(rx - lastRx) / secs - downSpeed) * 0.35
                upSpeed += (Float(tx - lastTx) / secs - upSpeed) * 0.35
            }
            lastRx = rx
            lastTx = tx
            haveBase = true
        }
    }

    func goTo(_ sc: AppScreen) {
        if screen != sc {
            screen = sc
            if sc == .sub {
                keyMsg = ""
                keyMsgT = 0
            }
        }
    }

    func switchAuth() {
        goTo(screen == .login ? .register : .login)
        loginError = ""
    }

    func toggleSnow() {
        snowEnabled.toggle()
        UserDefaults.standard.set(snowEnabled, forKey: "snowEnabled")
    }

    func showError(_ msg: String) {
        errMsg = msg
        errUntil = Date().timeIntervalSince1970 + 12
    }

    private func setError(_ msg: String) {
        loginError = msg
    }

    private func keyResult(ok: Bool, msg: String) {
        keyMsgOk = ok
        keyMsg = msg
        keyMsgT = 6
    }

    func restore() {
        guard let token = Store.token, !token.isEmpty else { return }
        Api.call("GET", "/api/me", token: token) { [weak self] res in
            DispatchQueue.main.async {
                guard let self = self else { return }
                if res.ok, let json = res.json {
                    self.enterAccount(json)
                } else if res.code == 401 {
                    self.logoutLocal()
                } else if let err = res.error {
                    self.setError(err)
                }
            }
        }
    }

    private func enterAccount(_ j: [String: Any]) {
        account = j
        Store.account = j
        inputUser = ""
        inputPass = ""
        loginError = ""
        trafficShown = 0
        periodBar = 0
        selPlan = 1
        lastRefresh = Date().timeIntervalSince1970
        loadAvatar()
        goTo(isPremium() ? .main : .sub)
    }

    private func applyMe(_ j: [String: Any]) {
        var a = account ?? [:]
        a["sub_expire"] = j["sub_expire"] ?? a["sub_expire"]
        a["traffic"] = j["traffic"] ?? a["traffic"]
        a["period_start"] = j["period_start"] ?? a["period_start"]
        if let login = j["login"] { a["login"] = login }
        account = a
        Store.account = a
    }

    func refresh() {
        guard let token = Store.token, account != nil, !refreshing else { return }
        refreshing = true
        Api.call("GET", "/api/me", token: token) { [weak self] res in
            DispatchQueue.main.async {
                guard let self = self else { return }
                self.refreshing = false
                if res.ok, let json = res.json {
                    self.applyMe(json)
                } else if res.code == 401 {
                    self.forceLogout("Сессия истекла, войдите снова")
                }
            }
        }
    }

    func submitAuth() {
        let u = inputUser.trimmingCharacters(in: .whitespacesAndNewlines)
        let p = inputPass
        if u.isEmpty || p.isEmpty || authBusy { return }
        let reg = screen == .register
        if reg && u.count < 3 {
            setError("Логин: минимум 3 символа")
            return
        }
        if reg && p.count < 6 {
            setError("Пароль: минимум 6 символов")
            return
        }
        authBusy = true
        Api.call("POST", reg ? "/api/register" : "/api/login", body: ["login": u, "password": p]) { [weak self] res in
            guard let token = res.json?["token"] as? String, res.ok, !token.isEmpty else {
                DispatchQueue.main.async {
                    self?.authBusy = false
                    self?.setError(res.error ?? "Ошибка")
                }
                return
            }
            Api.call("GET", "/api/me", token: token) { [weak self] me in
                DispatchQueue.main.async {
                    guard let self = self else { return }
                    self.authBusy = false
                    if me.ok, let json = me.json {
                        Store.token = token
                        Store.account = json
                        self.enterAccount(json)
                    } else {
                        self.setError(me.error ?? "Ошибка")
                    }
                }
            }
        }
    }

    func redeem() {
        guard account != nil, !keyBusy, !inputKey.isEmpty else { return }
        if inputKey.count != 20 {
            keyResult(ok: false, msg: "Неверный формат ключа")
            return
        }
        guard let token = Store.token else { return }
        keyBusy = true
        let k = inputKey
        Api.call("POST", "/api/redeem", token: token, body: ["key": k]) { [weak self] res in
            DispatchQueue.main.async {
                guard let self = self else { return }
                self.keyBusy = false
                if res.ok, let j = res.json {
                    var a = self.account ?? [:]
                    if let exp = j["sub_expire"] { a["sub_expire"] = exp }
                    self.account = a
                    Store.account = a
                    self.inputKey = ""
                    let days = numVal(j["days"])
                    self.keyResult(ok: true, msg: "Ключ активирован: +\(Int(days)) дн.")
                    self.refresh()
                } else if res.code == 401 {
                    self.forceLogout("Сессия истекла, войдите снова")
                } else {
                    self.keyResult(ok: false, msg: res.error ?? "Ошибка")
                }
            }
        }
    }

    func openBuy() {
        guard let url = URL(string: Cfg.buyURL + "?plan=" + plans[selPlan].code) else { return }
        UIApplication.shared.open(url, options: [:], completionHandler: nil)
    }

    func toggle() {
        guard account != nil, !busy else { return }
        let tunnel = TunnelManager.shared
        if tunnel.status == .connected || tunnel.status == .connecting {
            stopRequested = true
            errMsg = ""
            tunnel.stop()
            return
        }
        if tunnel.status == .disconnecting { return }
        if !isPremium() {
            goTo(.sub)
            return
        }
        guard let token = Store.token else { return }
        busy = true
        errMsg = ""
        Api.call("POST", "/api/config", token: token, body: ["device": Store.deviceId]) { [weak self] res in
            DispatchQueue.main.async {
                guard let self = self else { return }
                self.busy = false
                if res.code == 401 {
                    self.forceLogout("Сессия истекла, войдите снова")
                    return
                }
                guard res.ok, let cfg = res.json?["config"] as? String else {
                    self.showError(res.error ?? "Не удалось получить конфиг")
                    return
                }
                tunnel.start(configJson: cfg) { [weak self] error in
                    DispatchQueue.main.async {
                        if let error = error {
                            self?.showError(error.localizedDescription)
                            self?.refresh()
                        }
                    }
                }
            }
        }
    }

    func logout() {
        if busy { return }
        let tunnel = TunnelManager.shared
        if tunnel.status == .connected || tunnel.status == .connecting {
            stopRequested = true
            tunnel.stop()
        }
        let token = Store.token
        logoutLocal()
        if let token = token {
            Api.call("POST", "/api/logout", token: token, completion: { _ in })
        }
    }

    private func forceLogout(_ msg: String) {
        let tunnel = TunnelManager.shared
        if tunnel.status == .connected || tunnel.status == .connecting {
            stopRequested = true
            tunnel.stop()
        }
        logoutLocal()
        setError(msg)
    }

    private func logoutLocal() {
        Store.token = nil
        Store.account = nil
        account = nil
        avatarImage = nil
        inputPass = ""
        inputKey = ""
        keyMsg = ""
        keyMsgT = 0
        loginError = ""
        goTo(.login)
    }

    private func avatarURL() -> URL? {
        let safe = userName.map { $0.isLetter || $0.isNumber ? $0 : "_" }
        let name = String(safe).isEmpty ? "me" : String(safe)
        return FileManager.default.urls(for: .cachesDirectory, in: .userDomainMask).first?
            .appendingPathComponent("avatar_\(name).jpg")
    }

    func loadAvatar() {
        guard let url = avatarURL(), let data = try? Data(contentsOf: url) else {
            avatarImage = nil
            return
        }
        avatarImage = UIImage(data: data)
    }

    func setAvatar(data: Data) {
        guard let img = UIImage(data: data) else { return }
        let side = min(img.size.width, img.size.height)
        guard side > 0 else { return }
        let scale = 256 / side
        let origin = CGPoint(x: (img.size.width - side) / 2, y: (img.size.height - side) / 2)
        let renderer = UIGraphicsImageRenderer(size: CGSize(width: 256, height: 256))
        let out = renderer.image { _ in
            img.draw(in: CGRect(
                x: -origin.x * scale,
                y: -origin.y * scale,
                width: img.size.width * scale,
                height: img.size.height * scale
            ))
        }
        avatarImage = out
        if let jpg = out.jpegData(compressionQuality: 0.88), let url = avatarURL() {
            try? jpg.write(to: url, options: .atomic)
        }
    }
}
