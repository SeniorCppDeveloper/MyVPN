import Foundation
import PhotosUI
import SwiftUI

private let bgColor = Color(red: 0x0E / 255, green: 0x12 / 255, blue: 0x20 / 255)
private let cardColor = Color(red: 0x1A / 255, green: 0x20 / 255, blue: 0x33 / 255)
private let inkColor = Color(red: 0xEE / 255, green: 0xF0 / 255, blue: 0xF6 / 255)
private let mutedColor = Color(red: 0x8A / 255, green: 0x93 / 255, blue: 0xAD / 255)
private let mintColor = Color(red: 0x5E / 255, green: 0xE6 / 255, blue: 0xB5 / 255)
private let amberColor = Color(red: 0xFF / 255, green: 0xC1 / 255, blue: 0x66 / 255)
private let redColor = Color(red: 0xFF / 255, green: 0x7A / 255, blue: 0x85 / 255)
private let violetColor = Color(red: 0x7C / 255, green: 0x6C / 255, blue: 0xFF / 255)
private let blueColor = Color(red: 0x3F / 255, green: 0xA9 / 255, blue: 0xF5 / 255)
private let crownColor = Color(red: 0xFF / 255, green: 0xD7 / 255, blue: 0x7A / 255)
private let discColor1 = Color(red: 0xE5 / 255, green: 0x56 / 255, blue: 0x6D / 255)
private let discColor2 = Color(red: 0xB8 / 255, green: 0x3E / 255, blue: 0x7A / 255)

private enum FieldID: Hashable {
    case user, pass, key
}

private struct FlakeSpec {
    let x: CGFloat
    let y0: CGFloat
    let r: CGFloat
    let speed: CGFloat
    let phase: CGFloat
}

private let flakes: [FlakeSpec] = (0..<44).map { i in
    FlakeSpec(
        x: CGFloat((i * 37 + 11) % 100) / 100,
        y0: CGFloat((i * 53 + 7) % 100) / 100,
        r: 2.5 + CGFloat(i % 5) * 0.7,
        speed: 14 + CGFloat(i % 7) * 4,
        phase: CGFloat(i % 13) * 0.5
    )
}

private struct BtnStyle: ButtonStyle {
    var primary: Bool = true
    var colors: [Color] = [violetColor, blueColor]

    func makeBody(configuration: Configuration) -> some View {
        configuration.label
            .frame(maxWidth: .infinity)
            .frame(height: 60)
            .background(
                LinearGradient(
                    colors: primary ? colors : [cardColor, cardColor],
                    startPoint: .leading,
                    endPoint: .trailing
                )
            )
            .clipShape(RoundedRectangle(cornerRadius: 20))
            .overlay(
                RoundedRectangle(cornerRadius: 20)
                    .stroke(Color.white.opacity(primary ? 0.25 : 0.08), lineWidth: 1)
            )
            .shadow(color: primary ? colors[0].opacity(0.45) : .clear, radius: 14, x: 0, y: 6)
            .scaleEffect(configuration.isPressed ? 0.96 : 1)
            .animation(.easeOut(duration: 0.12), value: configuration.isPressed)
    }
}

private func txt(_ s: String, _ size: CGFloat = 16, _ color: Color = inkColor, _ bold: Bool = false, center: Bool = false) -> some View {
    Text(s)
        .font(.system(size: size, weight: bold ? .semibold : .regular))
        .foregroundColor(color)
        .multilineTextAlignment(center ? .center : .leading)
        .lineLimit(2)
}

struct ContentView: View {
    @StateObject private var model = AppModel()
    @ObservedObject private var tunnel = TunnelManager.shared
    @State private var confirmLogout = false
    @State private var pickerItem: PhotosPickerItem?
    @State private var startDate = Date()
    @FocusState private var focusedField: FieldID?

    var body: some View {
        ZStack {
            bgColor.ignoresSafeArea()
            if model.snowEnabled {
                snowLayer
                    .ignoresSafeArea()
                    .allowsHitTesting(false)
            }
            Group {
                switch model.screen {
                case .login, .register: authScreen
                case .main: mainScreen
                case .sub: subScreen
                case .settings: settingsScreen
                }
            }
            .frame(maxWidth: .infinity, maxHeight: .infinity, alignment: .top)

            if !model.errMsg.isEmpty && Date().timeIntervalSince1970 < model.errUntil {
                VStack {
                    Spacer()
                    Text(model.errMsg)
                        .font(.system(size: 14))
                        .foregroundColor(inkColor)
                        .multilineTextAlignment(.center)
                        .padding(.horizontal, 18)
                        .padding(.vertical, 13)
                        .background(cardColor.opacity(0.96))
                        .clipShape(RoundedRectangle(cornerRadius: 16))
                        .overlay(
                            RoundedRectangle(cornerRadius: 16)
                                .stroke(redColor.opacity(0.45), lineWidth: 1)
                        )
                        .padding(.horizontal, 20)
                        .padding(.bottom, 18)
                }
                .allowsHitTesting(false)
                .transition(.opacity)
            }
        }
        .preferredColorScheme(.dark)
        .tint(mintColor)
        .onChange(of: model.screen) { _ in
            confirmLogout = false
            focusedField = nil
        }
    }

    private var snowLayer: some View {
        TimelineView(.animation) { tl in
            Canvas { ctx, size in
                let t = tl.date.timeIntervalSince(startDate)
                for f in flakes {
                    let span = max(1, size.height)
                    let raw = f.y0 * span + CGFloat(t) * f.speed
                    let y = raw.truncatingRemainder(dividingBy: span)
                    let x = f.x * size.width + sin(CGFloat(t) * 0.6 + f.phase) * 12
                    let r = f.r * 0.6
                    let rect = CGRect(x: x - r, y: y - r, width: r * 2, height: r * 2)
                    ctx.fill(Path(ellipseIn: rect), with: .color(inkColor.opacity(0.18)))
                }
            }
        }
    }

    private func page<C: View>(@ViewBuilder content: () -> C) -> some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 14, content: content)
                .padding(20)
                .frame(maxWidth: .infinity, alignment: .topLeading)
        }
        .scrollDismissesKeyboard(.interactively)
        .background(Color.clear)
    }

    private func btn(_ label: String, primary: Bool = true, colors: [Color] = [violetColor, blueColor], action: @escaping () -> Void) -> some View {
        Button {
            focusedField = nil
            action()
        } label: {
            Text(label)
                .font(.system(size: 17, weight: .semibold))
                .foregroundColor(.white)
        }
        .buttonStyle(BtnStyle(primary: primary, colors: colors))
    }

    private func fieldBox<I: View>(hint: String, value: String, @ViewBuilder input: () -> I) -> some View {
        ZStack(alignment: .leading) {
            if value.isEmpty {
                Text(hint)
                    .font(.system(size: 16))
                    .foregroundColor(mutedColor)
                    .allowsHitTesting(false)
            }
            input()
                .font(.system(size: 16))
                .foregroundColor(inkColor)
                .tint(mintColor)
        }
        .padding(.horizontal, 18)
        .frame(maxWidth: .infinity)
        .frame(height: 54)
        .background(cardColor)
        .clipShape(RoundedRectangle(cornerRadius: 16))
    }

    private func panel<C: View>(@ViewBuilder content: () -> C) -> some View {
        VStack(alignment: .leading, spacing: 0, content: content)
            .padding(18)
            .frame(maxWidth: .infinity, alignment: .leading)
            .background(cardColor)
            .clipShape(RoundedRectangle(cornerRadius: 20))
    }

    private func lineRow(title: String, sub: String, end: String, action: @escaping () -> Void) -> some View {
        Button(action: action) {
            HStack(spacing: 0) {
                VStack(alignment: .leading, spacing: 0) {
                    txt(title, 16, inkColor, true)
                    txt(sub, 13, mutedColor)
                }
                .frame(maxWidth: .infinity, alignment: .leading)
                txt(end, 22, mutedColor)
            }
            .padding(18)
            .frame(maxWidth: .infinity)
            .background(cardColor)
            .clipShape(RoundedRectangle(cornerRadius: 20))
        }
        .buttonStyle(.plain)
    }

    private func header(_ title: String) -> some View {
        HStack(spacing: 0) {
            Button {
                focusedField = nil
                model.goTo(.main)
            } label: {
                ZStack {
                    Circle().fill(cardColor)
                    txt("‹", 26, inkColor)
                }
                .frame(width: 48, height: 48)
            }
            .buttonStyle(.plain)

            txt(title, 22, inkColor, true)
                .padding(.leading, 14)
        }
        .frame(maxWidth: .infinity, alignment: .leading)
    }

    private func subCard(clickable: Bool) -> some View {
        let active = model.isPremium()
        let card = VStack(alignment: .leading, spacing: 0) {
            HStack(spacing: 0) {
                ZStack {
                    RoundedRectangle(cornerRadius: 14)
                        .fill(Color.white.opacity(0.14))
                    txt("♛", 24, crownColor)
                }
                .frame(width: 44, height: 44)

                VStack(alignment: .leading, spacing: 0) {
                    txt(active ? "Premium" : "Подписка не активна", 19, inkColor, true)
                    txt(
                        active ? "до \(model.fmtDate(model.subExpire))" : "Оформите от \(plans[0].price) ₽",
                        13,
                        Color.white.opacity(0.7)
                    )
                }
                .padding(.leading, 14)
                .frame(maxWidth: .infinity, alignment: .leading)

                if active {
                    txt("\(model.daysLeftSub()) дн.", 24, inkColor, true)
                } else if clickable {
                    txt("›", 28, inkColor)
                }
            }

            if active {
                GeometryReader { geo in
                    ZStack(alignment: .leading) {
                        Capsule().fill(Color.white.opacity(0.18))
                        Capsule()
                            .fill(Color.white)
                            .frame(width: max(0, geo.size.width * CGFloat(min(1, max(0, model.periodBar)))))
                    }
                }
                .frame(height: 6)
                .padding(.top, 18)

                HStack(spacing: 0) {
                    txt(String(format: "Трафик %.1f ГБ, безлимит", Double(model.trafficShown)), 13, inkColor)
                        .frame(maxWidth: .infinity, alignment: .leading)
                    if model.periodStart > 0 {
                        let left = Int(ceil(Double(1 - model.periodFrac()) * 30))
                        txt("Сброс через \(left) дн.", 13, Color.white.opacity(0.7))
                    }
                }
                .padding(.top, 10)
            }
        }
        .padding(20)
        .frame(maxWidth: .infinity, alignment: .leading)
        .background(
            LinearGradient(
                colors: active
                    ? [Color(red: 0x4B / 255, green: 0x3F / 255, blue: 0xC4 / 255), Color(red: 0x1F / 255, green: 0x6F / 255, blue: 0xB2 / 255)]
                    : [Color(red: 0x2A / 255, green: 0x31 / 255, blue: 0x50 / 255), cardColor],
                startPoint: .topLeading,
                endPoint: .bottomTrailing
            )
        )
        .clipShape(RoundedRectangle(cornerRadius: 24))
        .overlay(
            RoundedRectangle(cornerRadius: 24)
                .stroke(Color.white.opacity(0.16), lineWidth: 1)
        )

        return Group {
            if clickable {
                Button {
                    focusedField = nil
                    model.goTo(.sub)
                } label: {
                    card
                }
                .buttonStyle(.plain)
            } else {
                card
            }
        }
    }

    private var authScreen: some View {
        let reg = model.screen == .register
        let userBinding = Binding<String>(
            get: { model.inputUser },
            set: { v in
                model.inputUser = String(v.replacingOccurrences(of: "\n", with: "").replacingOccurrences(of: "\t", with: "").prefix(20))
                model.loginError = ""
            }
        )
        let passBinding = Binding<String>(
            get: { model.inputPass },
            set: { v in
                model.inputPass = String(v.replacingOccurrences(of: "\n", with: "").prefix(32))
                model.loginError = ""
            }
        )

        return page {
            Color.clear.frame(height: 48)
            txt("NullVPN", 40, inkColor, true)
            txt(reg ? "Создайте аккаунт" : "Войдите, чтобы подключиться", 16, mutedColor)
            Color.clear.frame(height: 16)

            fieldBox(hint: "Логин", value: model.inputUser) {
                TextField("", text: userBinding)
                    .textFieldStyle(.plain)
                    .textInputAutocapitalization(.never)
                    .autocorrectionDisabled()
                    .focused($focusedField, equals: FieldID.user)
                    .submitLabel(.next)
                    .onSubmit { focusedField = .pass }
            }

            fieldBox(hint: "Пароль", value: model.inputPass) {
                SecureField("", text: passBinding)
                    .textFieldStyle(.plain)
                    .focused($focusedField, equals: FieldID.pass)
                    .submitLabel(.done)
                    .onSubmit {
                        focusedField = nil
                        model.submitAuth()
                    }
            }

            if !model.loginError.isEmpty {
                txt(model.loginError, 14, redColor)
                    .frame(maxWidth: .infinity, alignment: .leading)
            }

            btn(model.authBusy ? "Подождите…" : (reg ? "Создать аккаунт" : "Войти")) {
                model.submitAuth()
            }
            btn(reg ? "У меня есть аккаунт" : "Зарегистрироваться", primary: false) {
                model.switchAuth()
            }
        }
    }

    private var heroColor: Color {
        switch model.vstate {
        case .on: return mintColor
        case .connecting: return amberColor
        case .off: return mutedColor
        }
    }

    private var mainScreen: some View {
        let on = model.vstate == .on
        let stateColor = heroColor

        return page {
            HStack(spacing: 0) {
                PhotosPicker(selection: $pickerItem, matching: .images, photoLibrary: .shared()) {
                    ZStack {
                        Circle().fill(cardColor)
                        if let img = model.avatarImage {
                            Image(uiImage: img)
                                .resizable()
                                .scaledToFill()
                                .frame(width: 48, height: 48)
                                .clipShape(Circle())
                        } else {
                            txt(String(model.userName.prefix(1)).uppercased(), 20, inkColor, true)
                        }
                    }
                    .frame(width: 48, height: 48)
                    .clipShape(Circle())
                }
                .buttonStyle(.plain)
                .onChange(of: pickerItem) { item in
                    guard let item = item else { return }
                    Task {
                        let data = try? await item.loadData()
                        await MainActor.run {
                            if let data = data { model.setAvatar(data: data) }
                            pickerItem = nil
                        }
                    }
                }

                VStack(alignment: .leading, spacing: 0) {
                    txt(model.userName, 16, inkColor, true)
                    txt(model.isPremium() ? "Подписка: \(model.daysLeftSub()) дн." : "Нет подписки", 13, mutedColor)
                }
                .frame(maxWidth: .infinity, alignment: .leading)
                .padding(.horizontal, 12)

                Button {
                    focusedField = nil
                    model.goTo(.settings)
                } label: {
                    txt("⚙\u{FE0E}", 24, mutedColor)
                        .padding(10)
                }
                .buttonStyle(.plain)
            }

            VStack(spacing: 0) {
                Canvas { ctx, size in
                    let w = size.width, h = size.height
                    var shield = Path()
                    shield.move(to: CGPoint(x: w * 0.5, y: 0))
                    shield.addLine(to: CGPoint(x: w, y: h * 0.17))
                    shield.addLine(to: CGPoint(x: w, y: h * 0.5))
                    shield.addCurve(
                        to: CGPoint(x: w * 0.5, y: h),
                        control1: CGPoint(x: w, y: h * 0.76),
                        control2: CGPoint(x: w * 0.76, y: h * 0.92)
                    )
                    shield.addCurve(
                        to: CGPoint(x: 0, y: h * 0.5),
                        control1: CGPoint(x: w * 0.24, y: h * 0.92),
                        control2: CGPoint(x: 0, y: h * 0.76)
                    )
                    shield.addLine(to: CGPoint(x: 0, y: h * 0.17))
                    shield.closeSubpath()

                    ctx.fill(
                        shield,
                        with: .linearGradient(
                            Gradient(colors: [stateColor, stateColor.opacity(0.45)]),
                            startPoint: CGPoint(x: w * 0.5, y: 0),
                            endPoint: CGPoint(x: w * 0.5, y: h)
                        )
                    )

                    let line: CGFloat = 7
                    if on {
                        var p = Path()
                        p.move(to: CGPoint(x: w * 0.29, y: h * 0.49))
                        p.addLine(to: CGPoint(x: w * 0.44, y: h * 0.63))
                        p.addLine(to: CGPoint(x: w * 0.72, y: h * 0.36))
                        ctx.stroke(p, with: .color(bgColor), style: StrokeStyle(lineWidth: line, lineCap: .round, lineJoin: .round))
                    } else {
                        var p = Path()
                        p.move(to: CGPoint(x: w * 0.5, y: h * 0.29))
                        p.addLine(to: CGPoint(x: w * 0.5, y: h * 0.55))
                        ctx.stroke(p, with: .color(bgColor), style: StrokeStyle(lineWidth: line, lineCap: .round, lineJoin: .round))
                        let dr = line * 0.6
                        ctx.fill(
                            Path(ellipseIn: CGRect(x: w * 0.5 - dr, y: h * 0.69 - dr, width: dr * 2, height: dr * 2)),
                            with: .color(bgColor)
                        )
                    }
                }
                .frame(width: 96, height: 108)

                txt(
                    model.vstate == .on ? "Вы защищены" : (model.vstate == .connecting ? "Подключаемся…" : "Не защищено"),
                    26,
                    inkColor,
                    true,
                    center: true
                )
                .padding(.top, 16)

                if on {
                    let sec = max(0, Int(model.clock - model.connectedAt))
                    txt(String(format: "%02d:%02d:%02d", sec / 3600, sec / 60 % 60, sec % 60), 14, mutedColor, center: true)
                } else {
                    txt("Ваш трафик идёт напрямую", 14, mutedColor, center: true)
                }

                Color.clear.frame(height: 22)

                btn(
                    model.vstate == .on ? "Отключить" : (model.vstate == .connecting ? "Подождите…" : "Подключить"),
                    colors: on ? [discColor1, discColor2] : [violetColor, blueColor]
                ) {
                    model.toggle()
                }
            }
            .padding(24)
            .frame(maxWidth: .infinity)
            .background(
                LinearGradient(
                    colors: [stateColor.opacity(0.22), cardColor],
                    startPoint: .top,
                    endPoint: .bottom
                )
            )
            .clipShape(RoundedRectangle(cornerRadius: 32))
            .overlay(
                RoundedRectangle(cornerRadius: 32)
                    .stroke(stateColor.opacity(0.35), lineWidth: 1)
            )
            .animation(.easeInOut(duration: 0.25), value: model.vstate == .on)

            subCard(clickable: true)

            if on {
                panel {
                    HStack(spacing: 0) {
                        statCol("Загрузка", String(format: "%.1f МБ/с", Double(model.downSpeed) / 1048576.0))
                        statCol("Отдача", String(format: "%.1f МБ/с", Double(model.upSpeed) / 1048576.0))
                        statCol("Пинг", model.ping > 0 ? "\(model.ping) мс" : "—")
                    }
                    if model.pings.count > 1 {
                        Canvas { ctx, size in
                            let p = model.pings
                            let mx = CGFloat(max(1, p.max() ?? 1))
                            var path = Path()
                            for (i, v) in p.enumerated() {
                                let x = size.width * CGFloat(i) / CGFloat(p.count - 1)
                                let y = size.height * (1 - CGFloat(v) / mx * 0.9)
                                if i == 0 {
                                    path.move(to: CGPoint(x: x, y: y))
                                } else {
                                    path.addLine(to: CGPoint(x: x, y: y))
                                }
                            }
                            ctx.stroke(path, with: .color(mintColor), lineWidth: 2)
                        }
                        .frame(maxWidth: .infinity)
                        .frame(height: 40)
                        .padding(.top, 14)
                    }
                }
            }
        }
    }

    private func statCol(_ k: String, _ v: String) -> some View {
        VStack(alignment: .leading, spacing: 0) {
            txt(k, 12, mutedColor)
            txt(v, 17, inkColor, true)
        }
        .frame(maxWidth: .infinity, alignment: .leading)
    }

    private var subScreen: some View {
        let keyBinding = Binding<String>(
            get: { fmtKey(model.inputKey) },
            set: { v in model.inputKey = filterKey(v) }
        )

        return page {
            header("Подписка")
            subCard(clickable: false)
            txt("Выберите тариф", 18, inkColor, true)
                .padding(.top, 8)
                .frame(maxWidth: .infinity, alignment: .leading)

            ForEach(0..<plans.count, id: \.self) { i in
                let p = plans[i]
                let sel = model.selPlan == i
                let pct = 100 - p.price * 100 / (basePrice * p.months)

                Button {
                    focusedField = nil
                    model.selPlan = i
                } label: {
                    HStack(spacing: 0) {
                        VStack(alignment: .leading, spacing: 0) {
                            HStack(alignment: .center, spacing: 0) {
                                txt("\(p.months) мес.", 18, inkColor, true)
                                txt("−\(pct)%", 12, bgColor, true)
                                    .padding(.horizontal, 8)
                                    .padding(.vertical, 2)
                                    .background(mintColor)
                                    .clipShape(Capsule())
                                    .padding(.leading, 10)
                            }
                            txt("\(p.price / p.months) ₽ в месяц", 13, mutedColor)
                        }
                        .frame(maxWidth: .infinity, alignment: .leading)

                        txt("\(p.price) ₽", 22, inkColor, true)
                    }
                    .padding(18)
                    .frame(maxWidth: .infinity)
                    .background(
                        LinearGradient(
                            colors: sel ? [violetColor.opacity(0.35), blueColor.opacity(0.18)] : [cardColor, cardColor],
                            startPoint: .leading,
                            endPoint: .trailing
                        )
                    )
                    .clipShape(RoundedRectangle(cornerRadius: 20))
                    .overlay(
                        RoundedRectangle(cornerRadius: 20)
                            .stroke(sel ? violetColor : Color.white.opacity(0.07), lineWidth: sel ? 2 : 1)
                    )
                }
                .buttonStyle(.plain)
            }

            btn("Купить за \(plans[model.selPlan].price) ₽") {
                model.openBuy()
            }

            txt("Или введите ключ активации", 14, mutedColor)
                .frame(maxWidth: .infinity, alignment: .leading)

            fieldBox(hint: "XXXXX-XXXXX-XXXXX-XXXXX", value: model.inputKey) {
                TextField("", text: keyBinding)
                    .textFieldStyle(.plain)
                    .textInputAutocapitalization(.characters)
                    .autocorrectionDisabled()
                    .keyboardType(.asciiCapable)
                    .focused($focusedField, equals: FieldID.key)
                    .submitLabel(.done)
                    .onSubmit {
                        focusedField = nil
                        model.redeem()
                    }
            }

            btn("Активировать ключ", primary: false) {
                model.redeem()
            }

            if model.keyMsgT > 0 {
                txt(model.keyMsg, 14, model.keyMsgOk ? mintColor : redColor)
                    .frame(maxWidth: .infinity, alignment: .leading)
            }
        }
    }

    private var settingsScreen: some View {
        page {
            header("Настройки")
            lineRow(
                title: "Снег",
                sub: model.snowEnabled ? "Включён" : "Выключен",
                end: model.snowEnabled ? "●" : "○"
            ) {
                model.toggleSnow()
            }
            btn(confirmLogout ? "Да, выйти из аккаунта" : "Выйти", primary: false) {
                if confirmLogout {
                    confirmLogout = false
                    model.logout()
                } else {
                    confirmLogout = true
                }
            }
            if confirmLogout {
                btn("Остаться", primary: false) {
                    confirmLogout = false
                }
            }
        }
    }
}
