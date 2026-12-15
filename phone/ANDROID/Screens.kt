package com.nullvpn.app

import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Rect
import androidx.compose.ui.geometry.RoundRect
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.StrokeJoin
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.drawscope.clipPath
import androidx.compose.ui.graphics.drawscope.withTransform
import kotlin.math.cos
import kotlin.math.max
import kotlin.math.min
import kotlin.math.roundToInt
import kotlin.math.sin

fun DrawScope.paintAll(a: AppState) {
    drawRect(vGrad(A(255, 8, 8, 10), A(255, 3, 3, 4), 0f, size.height))
    withTransform({
        translate(a.ox, a.oy)
        scale(a.s, a.s, Offset.Zero)
    }) { paintBackdrop(a) }
    if (a.snowEnabled) {
        for (f in a.snow) {
            val x = (f.baseX + sin(a.time * 0.22f + f.phase) * 0.014f) * size.width
            drawCircle(A(f.alpha, 210, 210, 220), f.r * a.s, Offset(x, f.y * size.height))
        }
    }
    withTransform({
        translate(a.ox, a.oy)
        scale(a.s, a.s, Offset.Zero)
    }) {
        when (a.screen) {
            Screen.LOGIN, Screen.REGISTER -> paintAuth(a)
            Screen.MAIN -> paintMain(a)
            Screen.SUB -> paintSub(a)
            Screen.SETTINGS -> paintSettings(a)
            Screen.APPS -> paintApps(a)
        }
    }
}

fun DrawScope.paintBackdrop(a: AppState) {
    val y = a.areaH * 0.46f + sin(a.time * 0.11f) * 7f
    val p = Path().apply {
        moveTo(-40f, y + 30f)
        cubicTo(W * 0.24f, y - 12f, W * 0.72f, y + 34f, W + 40f, y - 16f)
    }
    drawPath(p, A(7, 210, 210, 220), style = Stroke(7f))
    drawPath(p, A(16, 210, 210, 220), style = Stroke(1f))
}

fun DrawScope.gradButton(rc: Rc, r: Float, hv: Float, pressed: Boolean, ready: Boolean, label: String, size: Float, t: Float) {
    val pr = if (pressed) 1f else 0f
    val x = rc.l + pr * 2f
    val y = rc.t + pr * 1f
    val w = rc.w - pr * 4f
    val h = rc.h - pr * 2f
    rr(x, y, w, h, r, mix(A(255, 17, 17, 20), A(255, 28, 28, 32), hv))
    rrS(
        x, y, w, h, r,
        if (ready) A((150f + 80f * hv).toInt().coerceIn(0, 255), 210, 210, 220) else A(255, 45, 45, 52),
        1f
    )
    if (ready) {
        drawLine(A((70f + 70f * hv).toInt().coerceIn(0, 255), 210, 210, 220), Offset(x + r, y + 1f), Offset(x + w - r, y + 1f), 1f)
    }
    txt(label, x, y, w, h, size, if (ready) WHITE else A(255, 130, 108, 140))
}

fun DrawScope.fieldBox(r: Rc, f: Float, isErr: Boolean, shakeX: Float, icon: Int, placeholder: String, empty: Boolean) {
    withTransform({ translate(shakeX, 0f) }) {
        val rad = 20f
        rr(r.l, r.t, r.w, r.h, rad, mix(A(255, 14, 14, 17), A(255, 24, 24, 28), f))
        rrS(
            r.l, r.t, r.w, r.h, rad,
            if (isErr) A(255, 204, 122, 128) else mix(A(255, 45, 45, 52), A(255, 206, 206, 216), f),
            1.2f + 0.5f * f
        )
        val icc = mix(A(255, 116, 116, 124), A(255, 210, 210, 220), f)
        scaled(r.l + 30f, r.t + r.h / 2f, 1.3f) {
            when (icon) {
                0 -> iconUser(0f, 0f, icc)
                1 -> iconLock(0f, 0f, icc)
                else -> iconKey(0f, 0f, icc)
            }
        }
        if (empty) txt(placeholder, r.l + FIELD_PAD + 4f * f, r.t, r.w - FIELD_PAD, r.h, 18f, A(255, 100, 80, 140), 0, false)
    }
}

fun DrawScope.paintAuth(a: AppState) {
    val t = a.time
    val L = a.L
    val isReg = a.screen == Screen.REGISTER

    reveal(a, 0, L.logo.l, L.logo.t, L.logo.w, L.logo.h) {
        val ls = 76f
        val lx = (W - ls) / 2f
        val ly = L.logo.t + 16f
        val ccx = lx + ls / 2f
        val ccy = ly + ls / 2f
        val cr = ls * 0.73f
        drawCircle(A(14, 210, 210, 220), cr, Offset(ccx, ccy), style = Stroke(1f))
        drawArc(
            A(56, 210, 210, 220), (t * 22f) % 360f, 130f, false,
            Offset(ccx - cr, ccy - cr), Size(cr * 2f, cr * 2f),
            style = Stroke(1.5f, cap = StrokeCap.Round)
        )
        drawLogo(lx, ly, ls)
    }

    reveal(a, 1, L.titleBlock.l, L.titleBlock.t, L.titleBlock.w, L.titleBlock.h) {
        val b = L.titleBlock
        txt(if (isReg) "СОЗДАТЬ АККАУНТ" else "ВХОД В АККАУНТ", b.l, b.t, b.w, 40f, 28f, WHITE)
        txt(
            if (isReg) "Логин от 3 символов, пароль от 6" else "Войдите, чтобы подключиться",
            b.l, b.t + 42f, b.w, 24f, 15f, A(255, 130, 108, 175), 1, false
        )
    }

    val err = a.loginError.isNotEmpty() && a.shake > 0.01f
    val shakeX = a.shakeX(1)
    reveal(a, 2, L.fieldUser.l, L.fieldUser.t, L.fieldUser.w, L.fieldUser.h) { fieldBox(L.fieldUser, a.focus[0], err, shakeX, 0, "Логин", a.inputUser.isEmpty()) }
    reveal(a, 3, L.fieldPass.l, L.fieldPass.t, L.fieldPass.w, L.fieldPass.h) { fieldBox(L.fieldPass, a.focus[1], err, shakeX, 1, "Пароль", a.inputPass.isEmpty()) }

    reveal(a, 4, L.errLine.l, L.errLine.t, L.loginBtn.r - L.errLine.l, L.loginBtn.b - L.errLine.t) {
        if (a.loginError.isNotEmpty()) txt(a.loginError, L.errLine.l, L.errLine.t, L.errLine.w, L.errLine.h, 13f, A(255, 255, 110, 130))
        val ready = a.inputUser.isNotEmpty() && a.inputPass.isNotEmpty()
        gradButton(
            L.loginBtn, 24f, a.hvOf(Hit.LOGIN), a.down == Hit.LOGIN && a.hit == Hit.LOGIN, ready,
            if (isReg) "ЗАРЕГИСТРИРОВАТЬСЯ" else "ВОЙТИ", 19f, t
        )
    }

    reveal(a, 5, L.switchBtn.l, L.switchBtn.t, L.switchBtn.w, L.switchBtn.h) {
        val b = L.switchBtn
        txt(
            if (isReg) "Уже есть аккаунт? Войти" else "Нет аккаунта? Создать",
            b.l, b.t, b.w, b.h, 17f, mix(A(255, 160, 130, 215), WHITE, a.hvOf(Hit.SWITCH)), 1, false
        )
    }
}

fun fmtSpeed(bps: Float): Pair<String, String> =
    if (bps >= 1048576f) Pair(String.format("%.1f", bps / 1048576f), "МБ/с") else Pair(String.format("%.0f", bps / 1024f), "КБ/с")

fun DrawScope.statCard(rc: Rc, label: String, value: String, unit: String, valueColor: Color, arrow: Int) {
    card(rc.l, rc.t, rc.w, rc.h, 18f, A(255, 20, 14, 36), A(255, 9, 7, 16), A(255, 52, 38, 84))
    var lx = rc.l + 14f
    if (arrow >= 0) {
        iconArrow(rc.l + 19f, rc.t + 19f, arrow == 1, if (arrow == 1) A(255, 200, 140, 255) else A(255, 120, 230, 160))
        lx = rc.l + 32f
    }
    txt(label, lx, rc.t + 10f, rc.w - 18f, 18f, 11f, A(255, 150, 120, 200), 0)
    txt(value, rc.l, rc.t + 32f, rc.w, 30f, 25f, valueColor)
    txt(unit, rc.l, rc.t + 65f, rc.w, 16f, 11f, A(255, 130, 108, 175), 1, false)
}

fun DrawScope.paintMain(a: AppState) {
    val t = a.time
    val conn = a.conn
    val prem = a.isPremium()
    val L = a.L
    val acc = a.acc
    val now = System.currentTimeMillis()

    reveal(a, 0, L.topBar.l, L.topBar.t, L.topBar.w, L.topBar.h) {
        val tb = L.topBar
        drawLogo(tb.l, tb.t + 15f, 34f)
        txt("GLOAM VPN", tb.l + 44f, tb.t, 130f, tb.h, 18f, A(255, 210, 210, 220), 0)
        val ab = L.avatarBtn
        val acx = (ab.l + ab.r) / 2f
        val acy = (ab.t + ab.b) / 2f
        val hv = a.hvOf(Hit.AVATAR)
        val sb = L.settingsBtn
        val shv = a.hvOf(Hit.SETTINGS)
        val scx = (sb.l + sb.r) / 2f
        val scy = sb.t + 22f
        val sbase = mix(A(255, 150, 150, 170), WHITE, shv)
        drawCircle(A((30f + 26f * shv).toInt(), 190, 190, 200), 22f, Offset(scx, scy))
        scaled(scx, scy, 1.05f) { iconSettings(0f, 0f, sbase) }
        txt("Настройки", sb.l - 16f, sb.t + 42f, 92f, 18f, 11f, sbase)
        if (a.avatar != null) {
            avatarDisc(a, acx, acy, 24f)
        } else {
            drawCircle(dGrad(A(255, 190, 120, 255), A(255, 100, 45, 205), acx - 24f, acy - 24f, 48f, 48f), 24f, Offset(acx, acy))
            txt((acc?.user?.take(1) ?: "?").uppercase(), acx - 24f, acy - 24f, 48f, 48f, 20f, WHITE)
        }
        drawCircle(
            if (prem) A(255, 235, 190, 255) else mix(A(255, 90, 68, 140), A(255, 190, 130, 255), hv),
            27f, Offset(acx, acy), style = Stroke(2.4f)
        )
        val nx = tb.l + 170f
        val nw = ab.l - 10f - nx
        txt(ell(acc?.user ?: "", 16f, nw), nx, tb.t + 10f, nw, 22f, 16f, WHITE, 2)
        txt(
            if (prem) "PREMIUM • " + a.daysLeftSub() + " дн." else "Нет подписки",
            nx, tb.t + 34f, nw, 18f, 12f, if (prem) A(255, 235, 190, 255) else A(255, 150, 120, 200), 2
        )
    }

    val cx = L.pcx
    val cy = L.pcy
    val r0 = L.pr
    val hover = a.hvOf(Hit.CONNECT)
    val r = r0 * (1f + hover * 0.03f - a.press * 0.05f)

    reveal(a, 1, cx - r0 - 14f, cy - r0 - 14f, (r0 + 14f) * 2f, (r0 + 14f) * 2f) {
        val ring = r + 12f
        val head = ((t * 15f).toInt() % 36 + 36) % 36
        for (i in 0 until 36) {
            val ang = (i * 10f - 90f) * 0.01745329f
            val active = when (a.vstate) {
                VState.ON -> i < 27
                VState.CONNECTING -> (i - head + 36) % 36 < 9
                else -> i % 9 == 0
            }
            val len = if (i % 9 == 0) 7f else 3f
            val r1 = ring + 7f
            val r2 = r1 + len
            val ca = cos(ang)
            val sa = sin(ang)
            drawLine(
                A(if (active) 190 else 38, 210, 210, 220),
                Offset(cx + ca * r1, cy + sa * r1),
                Offset(cx + ca * r2, cy + sa * r2),
                if (i % 9 == 0) 1.6f else 1f
            )
        }
        if (a.rip > 0f) {
            drawCircle(A(((1f - a.rip) * 120f).toInt(), 210, 210, 220), r + 8f + ease(a.rip) * 42f, Offset(cx, cy), style = Stroke(1f))
        }
        val breathe = if (a.vstate == VState.CONNECTING) 0.5f + 0.5f * sin(t * 2.6f) else 0f
        drawCircle(mix(A(255, 18, 18, 22), A(255, 32, 32, 36), breathe), r, Offset(cx, cy))
        drawCircle(
            A((148f + 46f * a.conn + 40f * breathe).toInt().coerceIn(0, 255), 210, 210, 220),
            r, Offset(cx, cy), style = Stroke(1.4f)
        )
        if (a.vstate != VState.OFF) {
            drawArc(
                A((90 + 65 * a.conn).toInt().coerceIn(0, 255), 210, 210, 220),
                (t * 26f) % 360f, 58f, false,
                Offset(cx - ring - 8f, cy - ring - 8f), Size((ring + 8f) * 2f, (ring + 8f) * 2f),
                style = Stroke(2f, cap = StrokeCap.Round)
            )
        }
        val icy = cy - r * 0.14f
        val ir = r * 0.26f
        val sw = max(4f, r * 0.06f)
        when {
            a.vstate == VState.CONNECTING ->
                drawArc(WHITE, (t * 150f) % 360f, 300f, false, Offset(cx - ir, icy - ir), Size(ir * 2f, ir * 2f), style = Stroke(sw, cap = StrokeCap.Round))
            a.vstate == VState.ON -> {
                drawArc(WHITE, 300f, 300f, false, Offset(cx - ir, icy - ir), Size(ir * 2f, ir * 2f), style = Stroke(sw, cap = StrokeCap.Round))
                line(WHITE, cx, icy - ir * 1.12f, cx, icy - ir * 0.05f, sw)
            }
            !prem && a.vstate == VState.OFF ->
                withTransform({ translate(cx, icy); scale(r / 22f, r / 22f, Offset.Zero) }) { iconCrown(0f, 0f, WHITE) }
            else ->
                withTransform({ translate(cx, icy); scale(r / 22f, r / 22f, Offset.Zero) }) { iconLock(0f, 0f, A(255, 206, 206, 216)) }
        }
        val ty = cy + r * 0.52f
        if (!prem && a.vstate == VState.OFF) {
            txt("ОФОРМИТЬ", cx - r, ty - 10f, r * 2f, 18f, 14f, WHITE)
            txt("ПОДПИСКУ", cx - r, ty + 9f, r * 2f, 18f, 14f, WHITE)
        } else if (a.vstate == VState.ON) {
            val secs = ((now - a.connectedAt) / 1000L).toInt()
            txt(String.format("%02d:%02d:%02d", secs / 3600, (secs / 60) % 60, secs % 60), cx - r, ty - 11f, r * 2f, 26f, 22f, WHITE)
        } else if (a.vstate == VState.CONNECTING) {
            txt("ПОДКЛЮЧЕНИЕ" + ".".repeat(((t * 2f).toInt()) % 4), cx - r, ty - 9f, r * 2f, 18f, 15f, WHITE)
        } else {
            txt("ПОДКЛЮЧИТЬ", cx - r, ty - 9f, r * 2f, 18f, 17f, WHITE)
        }
    }

    val showErr = a.errMsg != null && now < a.errUntil
    val noReply = a.vstate == VState.ON && a.failStreak >= 3
    val st = if (showErr) a.errMsg!!
    else when (a.vstate) {
        VState.ON -> if (noReply) "НЕТ ОТВЕТА" else "ЗАЩИЩЕНО"
        VState.CONNECTING -> "ПОДКЛЮЧЕНИЕ"
        else -> if (prem) "НЕ ПОДКЛЮЧЕНО" else "НУЖНА ПОДПИСКА"
    }
    val tc = if (showErr) A(255, 255, 120, 145)
    else when (a.vstate) {
        VState.ON -> if (noReply) A(255, 240, 200, 90) else A(255, 200, 255, 220)
        VState.CONNECTING -> A(255, 170, 140, 215)
        else -> if (prem) A(255, 170, 140, 215) else A(255, 240, 200, 110)
    }
    reveal(a, 2, L.statusPill.l, L.statusPill.t, L.statusPill.w, L.statusPill.h) {
        val sp = L.statusPill
        val shown = ell(st, 15f, sp.w - 60f)
        val pw = min(sp.w, textW(shown, 15f) + 54f)
        val px = (W - pw) / 2f
        rr(px, sp.t, pw, sp.h, sp.h / 2f, tc.copy(alpha = 0.13f))
        rrS(px, sp.t, pw, sp.h, sp.h / 2f, tc.copy(alpha = 0.35f))
        val dotA = when (a.vstate) {
            VState.CONNECTING -> 0.5f + 0.5f * sin(t * 8f)
            VState.ON -> 0.75f + 0.25f * sin(t * 2.5f)
            else -> 1f
        }
        drawCircle(tc.copy(alpha = dotA), 4.5f, Offset(px + 20f, sp.t + sp.h / 2f))
        txt(shown, px + 30f, sp.t, pw - 30f, sp.h, 15f, tc)
    }

    val pNum = a.ping
    if (a.vstate == VState.ON && pNum > 0) {
        txt(
            "ПИНГ  $pNum мс", W / 2f - 100f, L.graph.t - 20f, 200f, 20f, 14f,
            mix(A(255, 140, 140, 160), A(255, 210, 210, 220), a.pingFade), 1
        )
    } else {
        txt("ПИНГ  —", W / 2f - 100f, L.graph.t - 20f, 200f, 20f, 14f, A(255, 110, 90, 150), 1)
    }

    reveal(a, 4, L.graph.l, L.graph.t, L.graph.w, L.graph.h) {
        val g = L.graph
        card(g.l, g.t, g.w, g.h, 18f, A(255, 20, 14, 36), A(255, 9, 7, 16), A(255, 52, 38, 84))
        val p = a.ping
        txt("ПИНГ", g.l + 14f, g.t + 8f, 120f, 18f, 11f, A(255, 150, 120, 200), 0)
        if (a.vstate == VState.ON && p > 0) {
            txt("$p мс", g.r - 14f, g.t + 4f, 120f, 24f, 18f, mix(A(255, 150, 120, 200), A(255, 210, 210, 220), a.pingFade), 2)
        } else {
            txt("—", g.r - 14f, g.t + 4f, 120f, 24f, 18f, A(255, 110, 90, 150), 2)
        }
        val gl = g.l + 14f
        val gr = g.r - 14f
        val gt = g.t + 38f
        val gb = g.b - 14f
        for (i in 0 until 3) {
            val y = gt + (gb - gt) * i / 2f
            drawLine(A(255, 24, 16, 38), Offset(gl, y), Offset(gr, y), 1f)
        }
        val n = a.pings.size
        if (a.vstate == VState.ON && n >= 2) {
            val step = (gr - gl) / 39f
            val pts = ArrayList<Offset>()
            for (i in 0 until n) pts.add(Offset(gr - (n - 1 - i) * step, gb - cl(a.pings[i] / 220f) * (gb - gt)))
            val lp = curvePath(pts, 0.4f)
            val fp = Path()
            fp.addPath(lp)
            fp.lineTo(pts[n - 1].x, gb)
            fp.lineTo(pts[0].x, gb)
            fp.close()
            drawPath(fp, vGrad(A(70, 190, 190, 200), A(0, 190, 190, 200), gt, gb))
            drawPath(lp, A(255, 210, 210, 220), style = Stroke(2.2f, join = StrokeJoin.Round))
            val last = pts[n - 1]
            drawCircle(A(60, 210, 210, 220), 5f, last)
            drawCircle(WHITE, 2.6f, last)
        } else {
            txt("Подключитесь, чтобы увидеть график", g.l, gt, g.w, gb - gt, 13f, A(255, 100, 80, 140), 1, false)
        }
    }

    reveal(a, 5, L.appsBtn.l, L.appsBtn.t, L.appsBtn.w, L.appsBtn.h) {
        val b = L.appsBtn
        val hv = a.hvOf(Hit.APPS)
        val pr = if (a.down == Hit.APPS && a.hit == Hit.APPS) 1f else 0f
        val x = b.l + pr * 2f
        val y = b.t + pr * 1.5f
        val w = b.w - pr * 4f
        val h = b.h - pr * 3f
        val active = a.splitEnabled && a.splitSel.isNotEmpty()
        card(
            x, y, w, h, 24f,
            mix(A(255, 24, 17, 44), A(255, 42, 28, 76), hv),
            mix(A(255, 11, 8, 20), A(255, 22, 14, 42), hv),
            mix(if (active) A(255, 150, 100, 230) else A(255, 62, 46, 102), A(255, 195, 125, 255), hv),
            if (active) 1.6f else 1.2f
        )
        val bs = 48f
        val bx = x + 14f
        val by = y + (h - bs) / 2f
        val ba = if (active) 255 else 160
        rrB(bx, by, bs, bs, 16f, dGrad(A(ba, 18, 18, 22), A(ba, 32, 32, 38), bx, by, bs, bs))
        rrS(bx, by, bs, bs, 16f, A(ba, 206, 206, 216), 1f)
        scaled(bx + bs / 2f, by + bs / 2f, 1.25f) { iconApps(0f, 0f, WHITE) }
        val tw = w - 128f
        txt("Приложения", x + 76f, y + 11f, tw, 26f, 18f, WHITE, 0)
        txt(
            ell(a.splitSummary(), 13f, tw), x + 76f, y + 38f, tw, 22f, 13f,
            if (active) A(255, 235, 190, 255) else A(255, 130, 108, 175), 0, false
        )
        scaled(x + w - 26f, y + h / 2f, 1.1f) { iconChevron(0f, 0f, mix(A(255, 130, 108, 175), WHITE, hv)) }
    }

    reveal(a, 6, L.subBtn.l, L.subBtn.t, L.subBtn.w, L.subBtn.h) {
        gradButton(L.subBtn, 26f, a.hvOf(Hit.GO_SUB), a.down == Hit.GO_SUB && a.hit == Hit.GO_SUB, true, "Подписка", 20f, t)
        scaled(L.subBtn.l + 38f, L.subBtn.t + L.subBtn.h / 2f, 1.4f) { iconCrown(0f, 0f, WHITE) }
    }

}

fun DrawScope.paintSettings(a: AppState) {
    val L = a.L
    val now = System.currentTimeMillis()

    reveal(a, 0, L.header.l, L.header.t, L.header.w, L.header.h) {
        val b = L.back
        val hv = a.hvOf(Hit.BACK)
        drawCircle(A((40f * hv).toInt(), 190, 190, 200), 28f, Offset(b.l + 28f, b.t + 28f))
        drawCircle(mix(A(255, 80, 80, 130), A(255, 190, 190, 200), hv), 28f, Offset(b.l + 28f, b.t + 28f), style = Stroke(1.4f))
        val cx = b.l + 28f - hv * 1.5f
        val cy = b.t + 28f
        poly(mix(A(255, 170, 170, 225), WHITE, hv), 2.8f, false, cx + 4.5f, cy - 9f, cx - 4.5f, cy, cx + 4.5f, cy + 9f)
        txt("НАСТРОЙКИ", L.header.l, L.header.t, L.header.w, L.header.h, 24f, WHITE)
    }

    reveal(a, 1, L.snowToggle.l, L.snowToggle.t, L.snowToggle.w, L.snowToggle.h) {
        val r = L.snowToggle
        val hv = a.hvOf(Hit.SNOW_TOGGLE)
        val on = a.snowEnabled
        card(r.l, r.t, r.w, r.h, 20f, A(255, 20, 14, 36), A(255, 9, 7, 16), mix(A(255, 52, 38, 84), A(255, 190, 190, 200), maxOf(hv, if (on) 0.4f else 0f)))
        scaled(r.l + 42f, r.t + r.h / 2f, 1.25f) { iconSnow(0f, 0f, if (on) WHITE else A(255, 130, 130, 150)) }
        txt("Снег", r.l + 72f, r.t + 20f, r.w - 190f, 28f, 19f, WHITE)
        txt(if (on) "Включён" else "Выключен", r.l + 72f, r.t + 52f, r.w - 190f, 22f, 13f, if (on) A(255, 210, 210, 220) else A(255, 120, 100, 150))
        val tw = 54f
        val th = 30f
        val tx = r.r - 20f - tw
        val ty = r.t + (r.h - th) / 2f
        rr(tx, ty, tw, th, th / 2f, if (on) A(255, 210, 210, 220) else A(255, 45, 45, 52))
        val knobX = if (on) tx + tw - th / 2f else tx + th / 2f
        drawCircle(A(255, 10, 10, 14), th / 2f - 3f, Offset(knobX, ty + th / 2f))
    }

    reveal(a, 2, L.logoutBtn.l, L.logoutBtn.t, L.logoutBtn.w, L.logoutBtn.h) {
        val o = L.logoutBtn
        val armed = now < a.logoutArmedUntil
        val hv = a.hvOf(Hit.DO_LOGOUT)
        val base = A((160f + 70f * hv).toInt().coerceIn(0, 255), 206, 206, 216)
        if (armed) {
            txt("ТОЧНО ВЫЙТИ?", o.l, o.t - 26f, o.w, 22f, 13f, A(255, 204, 122, 128), 1)
            val gap = 10f
            val bw = (o.w - gap) / 2f
            val noHv = a.hvOf(Hit.LOGOUT_NO)
            val noBase = A((150f + 60f * noHv).toInt().coerceIn(0, 255), 206, 206, 216)
            rr(o.l, o.t, bw, o.h, 26f, noBase.copy(alpha = 0.10f + 0.10f * noHv))
            rrS(o.l, o.t, bw, o.h, 26f, noBase.copy(alpha = 0.8f), 1.4f)
            txt("Нет", o.l, o.t, bw, o.h, 19f, noBase)
            val x2 = o.l + bw + gap
            val yesHv = a.hvOf(Hit.DO_LOGOUT)
            val yesBase = A((160f + 70f * yesHv).toInt().coerceIn(0, 255), 204, 122, 128)
            rr(x2, o.t, bw, o.h, 26f, yesBase.copy(alpha = 0.18f + 0.12f * yesHv))
            rrS(x2, o.t, bw, o.h, 26f, yesBase.copy(alpha = 0.9f), 1.6f)
            txt("Выйти", x2, o.t, bw, o.h, 19f, yesBase)
        } else {
            val pr = if (a.down == Hit.DO_LOGOUT && a.hit == Hit.DO_LOGOUT) 1f else 0f
            val ox = o.l + pr * 2f
            val oy = o.t + pr * 1.5f
            val ow = o.w - pr * 4f
            val oh = o.h - pr * 3f
            rr(ox, oy, ow, oh, 26f, base.copy(alpha = 0.10f + 0.10f * hv))
            rrS(ox, oy, ow, oh, 26f, base.copy(alpha = 0.8f), 1.8f)
            scaled(ox + 38f, oy + oh / 2f, 1.3f) { iconLogout(0f, 0f, base) }
            txt("Выйти", ox + 58f, oy, ow - 58f, oh, 20f, base)
        }
    }

}

fun DrawScope.paintSub(a: AppState) {
    val t = a.time
    val prem = a.isPremium()
    val acc = a.acc
    val L = a.L

    reveal(a, 0, L.header.l, L.header.t, L.header.w, L.header.h) {
        val b = L.back
        val hv = a.hvOf(Hit.BACK)
        drawCircle(A((40f * hv).toInt(), 190, 140, 255), 28f, Offset(b.l + 28f, b.t + 28f))
        drawCircle(mix(A(255, 80, 58, 130), A(255, 190, 130, 255), hv), 28f, Offset(b.l + 28f, b.t + 28f), style = Stroke(1.4f))
        val cx = b.l + 28f - hv * 1.5f
        val cy = b.t + 28f
        poly(mix(A(255, 170, 140, 225), WHITE, hv), 2.8f, false, cx + 4.5f, cy - 9f, cx - 4.5f, cy, cx + 4.5f, cy + 9f)
        txt("ПОДПИСКА", L.header.l, L.header.t, L.header.w, L.header.h, 24f, WHITE)
    }

    reveal(a, 1, L.statusCard.l, L.statusCard.t, L.statusCard.w, L.statusCard.h) {
        val c = L.statusCard
        val breathe = 0.5f + 0.5f * sin(t * 1.8f)
        val border = if (prem) mix(A(255, 120, 70, 210), A(255, 225, 160, 255), breathe)
        else mix(A(255, 52, 38, 84), A(255, 92, 66, 150), breathe)
        card(
            c.l, c.t, c.w, c.h, 20f,
            if (prem) A(255, 36, 24, 66) else A(255, 20, 14, 36),
            if (prem) A(255, 16, 10, 32) else A(255, 9, 7, 16),
            border, if (prem) 1.6f else 1f
        )
        val icx = c.l + 46f
        val icy = c.t + c.h / 2f + sin(t * 2f) * 1.5f
        val ir = 28f
        drawCircle(
            dGrad(
                if (prem) A(255, 190, 120, 255) else A(255, 40, 32, 60),
                if (prem) A(255, 100, 45, 205) else A(255, 24, 18, 40),
                icx - ir, icy - ir, ir * 2f, ir * 2f
            ),
            ir, Offset(icx, icy)
        )
        drawCircle(if (prem) A(255, 235, 190, 255) else A(255, 70, 54, 110), ir, Offset(icx, icy), style = Stroke(1.5f))
        withTransform({
            translate(icx, icy)
            scale(1.7f, 1.7f, Offset.Zero)
        }) {
            if (prem) iconCrown(0f, 0f, WHITE) else iconLock(0f, 0f, A(255, 130, 108, 180))
        }

        val tx = c.l + 90f
        txt("ТЕКУЩИЙ ПЛАН", tx, c.t + 16f, 150f, 16f, 10f, A(255, 150, 120, 200), 0)
        txt(
            if (prem) "PREMIUM" else "НЕТ ПОДПИСКИ", tx, c.t + 34f, 160f, 32f, 22f,
            if (prem) A(255, 235, 190, 255) else A(255, 200, 180, 235), 0
        )
        val line = if (prem && acc != null) "до " + a.fmtDate(acc.subExpire) else "Выберите тариф или введите ключ"
        txt(line, tx, c.t + 74f, c.r - tx - 10f, 22f, 13f, if (prem) A(255, 215, 200, 245) else A(255, 130, 108, 175), 0, false)

        if (prem) {
            txt(a.daysLeftSub().toString(), c.r - 84f, c.t + 20f, 70f, 36f, 26f, A(255, 235, 190, 255), 2)
            txt("ДНЕЙ ОСТАЛОСЬ", c.r - 120f, c.t + 56f, 106f, 14f, 9f, A(255, 130, 108, 175), 2)
        } else {
            val pw = 84f
            val px = c.r - 14f - pw
            val py = c.t + 16f
            rr(px, py, pw, 24f, 12f, A((26f + 14f * breathe).toInt(), 255, 120, 145))
            rrS(px, py, pw, 24f, 12f, A(110, 255, 120, 145))
            txt("НЕ АКТИВНА", px, py, pw, 24f, 10f, A(255, 255, 140, 160))
        }
    }

    reveal(a, 2, L.trafficCard.l, L.trafficCard.t, L.trafficCard.w, L.trafficCard.h) {
        val c = L.trafficCard
        val pulse = 0.5f + 0.5f * sin(t * 2f)
        card(
            c.l, c.t, c.w, c.h, 18f, A(255, 20, 14, 36), A(255, 9, 7, 16),
            mix(A(255, 52, 38, 84), A(255, 110, 76, 190), if (prem) pulse else 0f)
        )
        val now = nowUnix()
        val el = if (acc != null && acc.periodStart != 0L) now - acc.periodStart else 0L
        val day = if (prem) min(30L, el / 86400L + 1L).toInt() else 0
        val left = if (prem) max(0L, (PERIOD_SEC - el + 86399L) / 86400L).toInt() else 0
        txt("ТРАФИК • БЕЗЛИМИТ", c.l + 16f, c.t + 10f, 160f, 16f, 10f, A(255, 150, 120, 200), 0)
        txt(
            if (prem) "Сброс через $left дн." else "Доступен с подпиской",
            c.r - 176f, c.t + 10f, 160f, 16f, 10f, A(255, 130, 108, 175), 2
        )
        txt(String.format("%.1f ГБ", a.trafficShown), c.l + 16f, c.t + 30f, 150f, 30f, 22f, if (prem) WHITE else A(255, 120, 100, 165), 0)
        if (prem) txt("День $day из 30", c.r - 156f, c.t + 34f, 140f, 22f, 12f, A(255, 190, 170, 235), 2)

        val bx = c.l + 16f
        val by = c.b - 20f
        val bw = c.w - 32f
        val bh = 8f
        rr(bx, by, bw, bh, 4f, A(255, 40, 30, 60))
        val prog = if (prem) cl(a.periodBar) else 0f
        if (prog > 0.01f) {
            val fw = max(bh, bw * prog)
            rrB(bx, by, fw, bh, 4f, hGrad(A(255, 120, 60, 230), A(255, 215, 125, 255), bx, bx + fw))
        }
        clipPath(rrPath(bx, by, bw, bh, 4f)) {
            for (i in 1 until 30) {
                val tx = bx + bw * i / 30f
                drawLine(A(110, 12, 8, 24), Offset(tx, by), Offset(tx, by + bh), 1f)
            }
        }
    }

    for (i in 0..2) {
        val rc = L.plans[i]
        reveal(a, 3 + i, rc.l, rc.t, rc.w, rc.h) {
            val hv = a.hvOf(Hit.values()[Hit.PLAN0.ordinal + i])
            val sel = a.planSel[i]
            val px = rc.l
            val py = rc.t - hv * 2f - sel * 2f
            val pw = rc.w
            val ph = rc.h
            val pl = PLANS[i]

            card(
                px, py, pw, ph, 18f,
                mix(A(255, 20, 14, 36), A(255, 42, 28, 76), sel),
                mix(A(255, 9, 7, 16), A(255, 22, 14, 42), sel),
                mix(A(255, 52, 38, 84), A(255, 195, 125, 255), max(sel, hv * 0.5f)),
                1f + sel * 0.8f
            )

            val rx = px + 18f
            val ry = py + 18f
            drawCircle(mix(A(255, 80, 62, 125), A(255, 195, 125, 255), sel), 9f, Offset(rx, ry), style = Stroke(1.6f))
            if (sel > 0.02f) {
                drawCircle(A((sel * 255f).toInt(), 150, 80, 235), 9f * sel, Offset(rx, ry))
                iconCheck(rx, ry, A((sel * 255f).toInt(), 255, 255, 255), 1.8f)
            }

            val pct = (100.0 - 100.0 * pl.price / (pl.months * BASE_PRICE.toDouble())).roundToInt()
            if (pct > 0) {
                val gold = i == 2
                val cc = if (gold) A(255, 235, 190, 255) else A(255, 150, 245, 190)
                rr(px + pw - 48f, py + 9f, 38f, 18f, 9f, cc.copy(alpha = 0.16f))
                rrS(px + pw - 48f, py + 9f, 38f, 18f, 9f, cc.copy(alpha = 0.55f))
                txt("-$pct%", px + pw - 48f, py + 9f, 38f, 18f, 10f, cc)
            }

            val unit = if (pl.months == 1) "МЕСЯЦ" else if (pl.months < 5) "МЕСЯЦА" else "МЕСЯЦЕВ"
            txt(pl.months.toString(), px, py + 28f, pw, 34f, 30f, WHITE)
            txt(unit, px, py + 62f, pw, 14f, 10f, A(255, 150, 120, 200))
            txt(pl.price.toString() + " ₽", px, py + 82f, pw, 22f, 19f, mix(WHITE, A(255, 235, 190, 255), sel))
            txt((pl.price.toDouble() / pl.months).roundToInt().toString() + " ₽/мес", px, py + 106f, pw, 14f, 11f, A(255, 130, 108, 175), 1, false)
        }
    }

    reveal(a, 6, L.buy.l, L.buy.t, L.buy.w, L.buy.h) {
        gradButton(
            L.buy, 26f, a.hvOf(Hit.BUY), a.down == Hit.BUY && a.hit == Hit.BUY, true,
            (if (prem) "ПРОДЛИТЬ" else "КУПИТЬ") + "  •  " + a.priceShown.roundToInt() + " ₽", 20f, t
        )
    }

    reveal(a, 7, L.keyLabel.l, L.keyLabel.t, L.activate.r - L.keyLabel.l, L.keyMsg.b - L.keyLabel.t) {
        txt("ИЛИ ВВЕДИТЕ КЛЮЧ АКТИВАЦИИ", L.keyLabel.l, L.keyLabel.t, L.keyLabel.w, L.keyLabel.h, 11f, A(255, 150, 120, 200), 0)
        val kerr = a.keyMsgT > 0f && !a.keyMsgOk && a.keyShake > 0.01f
        fieldBox(L.keyField, a.focus[2], kerr, a.shakeX(2), 2, "XXXXX-XXXXX-XXXXX-XXXXX", a.inputKey.isEmpty())
        gradButton(
            L.activate, 22f, a.hvOf(Hit.ACTIVATE), a.down == Hit.ACTIVATE && a.hit == Hit.ACTIVATE,
            a.inputKey.isNotEmpty(), "АКТИВИРОВАТЬ", 18f, t
        )
        if (a.keyMsgT > 0f) {
            val mc = if (a.keyMsgOk) A(255, 130, 240, 170) else A(255, 255, 110, 130)
            txt(a.keyMsg, L.keyMsg.l, L.keyMsg.t, L.keyMsg.w, L.keyMsg.h, 13f, withA(mc, a.keyMsgT))
        }
    }
}

fun DrawScope.paintApps(a: AppState) {
    val L = a.L
    val m = 16f

    reveal(a, 0, L.header.l, L.header.t, L.header.w, L.header.h) {
        val b = L.back
        val hv = a.hvOf(Hit.BACK)
        drawCircle(A((40f * hv).toInt(), 190, 140, 255), 28f, Offset(b.l + 28f, b.t + 28f))
        drawCircle(mix(A(255, 80, 58, 130), A(255, 190, 130, 255), hv), 28f, Offset(b.l + 28f, b.t + 28f), style = Stroke(1.4f))
        val cx = b.l + 28f - hv * 1.5f
        val cy = b.t + 28f
        poly(mix(A(255, 170, 140, 225), WHITE, hv), 2.8f, false, cx + 4.5f, cy - 9f, cx - 4.5f, cy, cx + 4.5f, cy + 9f)
        txt("ПРИЛОЖЕНИЯ", L.header.l, L.header.t, L.header.w, L.header.h, 24f, WHITE)
    }

    reveal(a, 1, L.appsMaster.l, L.appsMaster.t, L.appsMaster.w, L.appsMaster.h) {
        val b = L.appsMaster
        val on = a.splitEnabled
        val hv = a.hvOf(Hit.APPS_MASTER)
        card(
            b.l, b.t, b.w, b.h, 20f,
            mix(A(255, 20, 14, 36), A(255, 34, 22, 60), hv),
            mix(A(255, 9, 7, 16), A(255, 18, 12, 32), hv),
            if (on) A(255, 195, 125, 255) else mix(A(255, 52, 38, 84), A(255, 120, 90, 180), hv),
            if (on) 1.6f else 1.2f
        )
        txt("Только выбранные приложения", b.l + 18f, b.t + 10f, b.w - 100f, 26f, 15f, WHITE, 0)
        txt(
            if (on) "VPN только для отмеченных" else "VPN для всех приложений",
            b.l + 18f, b.t + 38f, b.w - 100f, 22f, 12f,
            if (on) A(255, 235, 190, 255) else A(255, 130, 108, 175), 0, false
        )
        val tw = 56f
        val th = 30f
        val tx = b.r - tw - 16f
        val ty = b.t + (b.h - th) / 2f
        val prog = if (on) 1f else 0f
        val bg = if (on) A(255, 150, 82, 244) else A(255, 40, 30, 60)
        rrB(tx, ty, tw, th, th / 2f, dGrad(if (on) A(255, 190, 100, 255) else A(255, 40, 30, 60), bg, tx, ty, tw, th))
        rrS(tx, ty, tw, th, th / 2f, if (on) A(255, 220, 150, 255) else A(255, 70, 54, 110), 1.2f)
        val knobX = tx + th / 2f + (tw - th) * prog
        drawCircle(WHITE, 12f, Offset(knobX, ty + th / 2f))
    }

    if (!a.splitEnabled) {
        return
    }

    val sb = L.appsSearch
    reveal(a, 2, sb.l, sb.t, sb.w, sb.h) {
        val f = a.focus[3]
        val rad = 16f
        rr(sb.l, sb.t, sb.w, sb.h, rad, mix(A(255, 17, 12, 30), A(255, 24, 16, 44), f))
        rrS(sb.l, sb.t, sb.w, sb.h, rad, mix(A(255, 56, 42, 92), A(255, 150, 80, 235), f), 1.2f + 0.8f * f)
        val icc = mix(A(255, 110, 88, 160), A(255, 190, 130, 255), f)
        drawCircle(icc, 6f, Offset(sb.l + 26f, sb.t + sb.h / 2f - 2f), style = Stroke(1.6f))
        line(icc, sb.l + 30f, sb.t + sb.h / 2f + 2f, sb.l + 34f, sb.t + sb.h / 2f + 6f, 1.6f)
        if (a.searchQuery.isEmpty()) {
            txt("Поиск приложения", sb.l + 50f, sb.t, sb.w - 60f, sb.h, 15f, A(255, 100, 80, 140), 0, false)
        }
        if (a.searchQuery.isNotEmpty()) {
            val cx = sb.r - 24f
            val cy = sb.t + sb.h / 2f
            drawCircle(A(255, 60, 44, 100), 12f, Offset(cx, cy))
            line(A(255, 200, 180, 235), cx - 4f, cy - 4f, cx + 4f, cy + 4f, 1.6f)
            line(A(255, 200, 180, 235), cx + 4f, cy - 4f, cx - 4f, cy + 4f, 1.6f)
        }
    }

    val top = L.appsListTop
    val bottom = L.appsListBottom
    val rowH = APPS_ROW_H
    val list = a.filteredApps()
    val maxRows = ((bottom - top) / rowH).toInt().coerceAtLeast(0)
    val startIdx = (a.appsScroll / rowH).toInt().coerceIn(0, max(0, list.size - maxRows))
    val frac = (a.appsScroll - startIdx * rowH) / rowH
    val baseY = top - frac * rowH

    if (a.appsLoading) {
        txt("Загрузка приложений…", m, top, W - 2 * m, 60f, 15f, A(255, 130, 108, 175))
        return
    }
    if (list.isEmpty()) {
        txt(
            if (a.searchQuery.isEmpty()) "Приложения не найдены" else "Ничего не найдено",
            m, top, W - 2 * m, 60f, 15f, A(255, 130, 108, 175)
        )
        return
    }

    val rowW = W - 2 * m - 12f
    clipPath(Path().apply { addRect(Rect(m, top, W - m, bottom)) }) {
        for (i in startIdx until min(list.size, startIdx + maxRows + 2)) {
            val app = list[i]
            val y = baseY + (i - startIdx) * rowH
            val enabled = app.pkg in a.splitSel

            rr(m, y + 4f, rowW, rowH - 8f, 16f, if (enabled) A(255, 24, 16, 44) else A(255, 17, 12, 30))
            rrS(m, y + 4f, rowW, rowH - 8f, 16f, if (enabled) A(255, 90, 66, 140) else A(255, 40, 30, 60))

            val icon = app.icon
            if (icon != null) {
                val cx = m + 32f
                val cy = y + rowH / 2f
                val sz = 36f
                clipPath(Path().apply { addRoundRect(RoundRect(cx - sz / 2, cy - sz / 2, cx + sz / 2, cy + sz / 2, 10f, 10f)) }) {
                    withTransform({
                        translate(cx - sz / 2, cy - sz / 2)
                        scale(sz / icon.width, sz / icon.height, Offset.Zero)
                    }) { drawImage(icon) }
                }
            } else {
                drawCircle(A(255, 60, 44, 100), 18f, Offset(m + 32f, y + rowH / 2f))
            }

            txt(ell(app.label, 16f, rowW - 160f), m + 60f, y + 8f, rowW - 160f, 26f, 16f, WHITE, 0)
            txt(ell(app.pkg, 11f, rowW - 160f), m + 60f, y + 34f, rowW - 160f, 18f, 11f, A(255, 130, 108, 175), 0, false)

            val tw = 52f
            val th = 28f
            val tx = m + rowW - tw - 14f
            val ty = y + (rowH - th) / 2f
            val prog2 = if (enabled) 1f else 0f
            val bg = if (enabled) A(255, 150, 82, 244) else A(255, 40, 30, 60)
            rrB(tx, ty, tw, th, th / 2f, dGrad(if (enabled) A(255, 190, 100, 255) else A(255, 40, 30, 60), bg, tx, ty, tw, th))
            rrS(tx, ty, tw, th, th / 2f, if (enabled) A(255, 220, 150, 255) else A(255, 70, 54, 110), 1.2f)
            val knobX = tx + th / 2f + (tw - th) * prog2
            drawCircle(WHITE, 11f, Offset(knobX, ty + th / 2f))
        }
    }

    if (list.size > maxRows) {
        val bar = L.appsScrollBar
        val total = list.size * rowH
        val view = bottom - top
        val thumbH = max(30f, view * view / total)
        val maxScroll = (total - view).coerceAtLeast(1f)
        val thumbY = top + (bar.h - thumbH) * (a.appsScroll / maxScroll)
        rr(bar.l, bar.t, bar.w, bar.h, bar.w / 2f, A(60, 255, 255, 255))
        rr(bar.l, thumbY, bar.w, thumbH, bar.w / 2f, A(180, 255, 200, 255))
    }

    if (a.reconnectHint) {
        reveal(a, 3, L.appsApply.l, L.appsApply.t, L.appsApply.w, L.appsApply.h) {
            val b = L.appsApply
            val hv = a.hvOf(Hit.APPLY_SPLIT)
            val pr = if (a.down == Hit.APPLY_SPLIT && a.hit == Hit.APPLY_SPLIT) 1f else 0f
            val x = b.l + pr * 2f
            val y = b.t + pr * 1.5f
            val w = b.w - pr * 4f
            val h = b.h - pr * 3f
            rrB(x, y, w, h, 22f, dGrad(mix(A(255, 118, 52, 214), A(255, 150, 82, 244), hv), mix(A(255, 172, 80, 248), A(255, 214, 118, 255), hv), x, y, w, h))
            rrS(x, y, w, h, 22f, A(70, 255, 255, 255))
            txt("ПРИМЕНИТЬ И ПЕРЕПОДКЛЮЧИТЬ", x, y, w, h, 16f, WHITE)
        }
    }
}