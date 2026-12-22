import SwiftUI
import UIKit
import NetworkExtension

struct ContentView: View {
    @StateObject private var model = AppModel()
    @ObservedObject private var tunnel = TunnelManager.shared

    var body: some View {
        VStack(spacing: 16) {
            Text("Gloam VPN")
                .font(.largeTitle.bold())
            if model.isLoggedIn {
                accountView
            } else {
                authView
            }
            if !model.message.isEmpty {
                Text(model.message)
                    .font(.footnote)
                    .foregroundColor(.red)
                    .multilineTextAlignment(.center)
            }
            Spacer()
        }
        .padding(24)
        .onAppear { model.refresh() }
    }

    private var authView: some View {
        VStack(spacing: 12) {
            TextField("Логин", text: $model.user)
                .textInputAutocapitalization(.never)
                .autocorrectionDisabled()
                .textFieldStyle(.roundedBorder)
            SecureField("Пароль", text: $model.pass)
                .textFieldStyle(.roundedBorder)
            HStack {
                Button("Войти") { model.login(register: false) }
                    .buttonStyle(.borderedProminent)
                    .disabled(model.busy)
                Button("Регистрация") { model.login(register: true) }
                    .buttonStyle(.bordered)
                    .disabled(model.busy)
            }
        }
    }

    private var accountView: some View {
        VStack(spacing: 14) {
            if let acc = model.account {
                Text(acc["login"] as? String ?? "")
                    .font(.headline)
                Text(subscription(acc))
                    .font(.subheadline)
                    .foregroundColor(.secondary)
            }
            Button(buttonTitle) { model.toggle() }
                .buttonStyle(.borderedProminent)
                .disabled(model.busy)

            HStack {
                TextField("Ключ на 20 символов", text: $model.key)
                    .textInputAutocapitalization(.never)
                    .autocorrectionDisabled()
                    .textFieldStyle(.roundedBorder)
                Button("Активировать") { model.redeem() }
                    .buttonStyle(.bordered)
                    .disabled(model.busy)
            }
            Button("Купить подписку") {
                if let url = URL(string: Cfg.buyURL + "?plan=2") {
                    UIApplication.shared.open(url)
                }
            }
            .font(.footnote)
            HStack {
                Button("Обновить") { model.refresh() }
                Button("Выйти") { model.logout() }
            }
            .font(.footnote)
        }
    }

    private var buttonTitle: String {
        switch tunnel.status {
        case .connected, .connecting: return "Отключить"
        case .disconnecting: return "Отключение..."
        default: return "Подключить"
        }
    }

    private func subscription(_ acc: [String: Any]) -> String {
        let exp = acc["sub_expire"] as? TimeInterval ?? 0
        let date = Date(timeIntervalSince1970: exp)
        let fmt = DateFormatter()
        fmt.dateStyle = .medium
        return "Подписка до " + fmt.string(from: date)
    }
}
