package com.nullvpn.app

import android.graphics.Paint as AP
import android.graphics.Typeface
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Rect
import androidx.compose.ui.geometry.RoundRect
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.StrokeJoin
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.drawscope.clipPath
import androidx.compose.ui.graphics.drawscope.withTransform
import androidx.compose.ui.graphics.lerp
import androidx.compose.ui.graphics.nativeCanvas
import androidx.compose.ui.graphics.toArgb
import kotlin.math.cos
import kotlin.math.sin

const val W = 520f
const val H = 720f
const val TITLE_H = 44f
const val FIELD_PAD = 56f

val WHITE = Color(255, 255, 255, 255)

private val tp = AP(AP.ANTI_ALIAS_FLAG)
private val BoldTf: Typeface = Typeface.create("sans-serif-medium", Typeface.BOLD)
private val RegTf: Typeface = Typeface.create("sans-serif", Typeface.NORMAL)

fun A(a: Int, r: Int, g: Int, b: Int): Color {
    val alpha = a.coerceIn(0, 255)
    val mx = maxOf(r, g, b)
    val c = when {
        mx < 80 -> {
            val v = (r + g + b) / 3
            intArrayOf(v, v, v + 2)
        }
        r > g + 55 && r > b + 35 && g < 165 -> intArrayOf(204, 122, 128)
        g > r + 25 && g > b + 15 -> intArrayOf(150, 184, 168)
        r > 200 && g > 165 && b < 150 -> intArrayOf(206, 180, 128)
        b >= r && b >= g -> {
            val v = when {
                mx >= 225 -> 232
                mx >= 205 -> 206
                mx >= 175 -> 166
                mx >= 135 -> 116
                else -> 80
            }
            intArrayOf(v, v, v + 4)
        }
        r > b + 25 && g > b -> intArrayOf(200, 180, 142)
        else -> {
            val v = (r + g + b) / 3
            intArrayOf(v, v, v + 3)
        }
    }
    return Color(c[0].coerceIn(0, 255), c[1].coerceIn(0, 255), c[2].coerceIn(0, 255), alpha)
}
fun cl(t: Float): Float = t.coerceIn(0f, 1f)
fun mix(a: Color, b: Color, t: Float): Color = lerp(a, b, cl(t))
fun withA(c: Color, a: Float): Color = c.copy(alpha = cl(a))
fun fade(c: Color, k: Float): Color = c.copy(alpha = c.alpha * cl(k))
fun ease(t: Float): Float {
    val u = 1f - cl(t)
    return 1f - u * u * u
}

fun textW(s: String, size: Float, bold: Boolean = true): Float {
    tp.typeface = if (bold) BoldTf else RegTf
    tp.textSize = size
    return tp.measureText(s)
}

fun ell(s: String, size: Float, maxW: Float): String {
    if (textW(s, size) <= maxW) return s
    var t = s
    while (t.isNotEmpty() && textW(t + "…", size) > maxW) t = t.dropLast(1)
    return t + "…"
}

fun DrawScope.txt(s: String, x: Float, y: Float, w: Float, h: Float, size: Float, color: Color, align: Int = 1, bold: Boolean = true) {
    if (s.isEmpty()) return
    tp.typeface = if (bold) BoldTf else RegTf
    tp.textSize = size
    tp.color = color.toArgb()
    val fm = tp.fontMetrics
    val base = y + h / 2f - (fm.ascent + fm.descent) / 2f
    val tx: Float
    when (align) {
        0 -> {
            tp.textAlign = AP.Align.LEFT
            tx = x
        }
        1 -> {
            tp.textAlign = AP.Align.CENTER
            tx = x + w / 2f
        }
        else -> {
            tp.textAlign = AP.Align.RIGHT
            tx = x + w
        }
    }
    drawContext.canvas.nativeCanvas.drawText(s, tx, base, tp)
}

fun rrPath(x: Float, y: Float, w: Float, h: Float, r: Float): Path =
    Path().apply { addRoundRect(RoundRect(x, y, x + w, y + h, r, r)) }

fun DrawScope.rr(x: Float, y: Float, w: Float, h: Float, r: Float, color: Color) =
    drawRoundRect(color, Offset(x, y), Size(w, h), CornerRadius(r, r))

fun DrawScope.rrB(x: Float, y: Float, w: Float, h: Float, r: Float, brush: Brush) =
    drawRoundRect(brush, Offset(x, y), Size(w, h), CornerRadius(r, r))

fun DrawScope.rrS(x: Float, y: Float, w: Float, h: Float, r: Float, color: Color, sw: Float = 1f) =
    drawRoundRect(color, Offset(x, y), Size(w, h), CornerRadius(r, r), style = Stroke(sw))

fun vGrad(c1: Color, c2: Color, y0: Float, y1: Float): Brush = Brush.verticalGradient(listOf(c1, c2), startY = y0, endY = y1)
fun hGrad(c1: Color, c2: Color, x0: Float, x1: Float): Brush = Brush.horizontalGradient(listOf(c1, c2), startX = x0, endX = x1)
fun dGrad(c1: Color, c2: Color, x: Float, y: Float, w: Float, h: Float): Brush =
    Brush.linearGradient(listOf(c1, c2), start = Offset(x, y), end = Offset(x + w, y + h))

fun DrawScope.card(x: Float, y: Float, w: Float, h: Float, r: Float, c1: Color, c2: Color, border: Color, bw: Float = 1f) {
    rrB(x, y, w, h, r, vGrad(c1, c2, y, y + h))
    rrS(x, y, w, h, r, border, bw)
}

private fun st(w: Float) = Stroke(w, cap = StrokeCap.Round, join = StrokeJoin.Round)

fun DrawScope.line(c: Color, x1: Float, y1: Float, x2: Float, y2: Float, w: Float) =
    drawLine(c, Offset(x1, y1), Offset(x2, y2), w, StrokeCap.Round)

fun DrawScope.poly(c: Color, w: Float, closed: Boolean, vararg p: Float) {
    val path = Path()
    path.moveTo(p[0], p[1])
    var i = 2
    while (i < p.size) {
        path.lineTo(p[i], p[i + 1])
        i += 2
    }
    if (closed) path.close()
    drawPath(path, c, style = st(w))
}

fun DrawScope.iconCrown(cx: Float, cy: Float, c: Color) =
    poly(c, 1.7f, true, cx - 8f, cy + 5f, cx - 8f, cy - 4f, cx - 3f, cy + 1f, cx, cy - 6f, cx + 3f, cy + 1f, cx + 8f, cy - 4f, cx + 8f, cy + 5f)

fun DrawScope.iconLogout(cx: Float, cy: Float, c: Color) {
    poly(c, 1.8f, false, cx - 1f, cy - 7f, cx - 7f, cy - 7f, cx - 7f, cy + 7f, cx - 1f, cy + 7f)
    line(c, cx - 3f, cy, cx + 8f, cy, 1.8f)
    poly(c, 1.8f, false, cx + 4f, cy - 4f, cx + 8f, cy, cx + 4f, cy + 4f)
}

fun DrawScope.iconUser(cx: Float, cy: Float, c: Color) {
    drawOval(c, Offset(cx - 3.5f, cy - 8f), Size(7f, 7f), style = st(1.7f))
    drawArc(c, 180f, 180f, false, Offset(cx - 7f, cy + 1f), Size(14f, 12f), style = st(1.7f))
}

fun DrawScope.iconLock(cx: Float, cy: Float, c: Color) {
    drawArc(c, 180f, 180f, false, Offset(cx - 4f, cy - 8f), Size(8f, 12f), style = st(1.7f))
    rrS(cx - 6f, cy - 1f, 12f, 9f, 2f, c, 1.7f)
}

fun DrawScope.iconCheck(cx: Float, cy: Float, c: Color, w: Float = 1.8f) =
    poly(c, w, false, cx - 4f, cy, cx - 1f, cy + 3f, cx + 4f, cy - 3f)

fun DrawScope.iconArrow(cx: Float, cy: Float, up: Boolean, c: Color) {
    val s = if (up) -1f else 1f
    line(c, cx, cy - 4f * s, cx, cy + 4f * s, 1.6f)
    poly(c, 1.6f, false, cx - 3f, cy + s, cx, cy + 4f * s, cx + 3f, cy + s)
}

fun DrawScope.iconKey(cx: Float, cy: Float, c: Color) {
    drawOval(c, Offset(cx - 8f, cy - 4f), Size(8f, 8f), style = st(1.7f))
    line(c, cx, cy, cx + 8f, cy, 1.7f)
    line(c, cx + 5f, cy, cx + 5f, cy + 3f, 1.7f)
    line(c, cx + 8f, cy, cx + 8f, cy + 3f, 1.7f)
}

fun DrawScope.iconApps(cx: Float, cy: Float, c: Color) {
    rrS(cx - 9f, cy - 9f, 7f, 7f, 2f, c, 1.7f)
    rrS(cx + 2f, cy - 9f, 7f, 7f, 2f, c, 1.7f)
    rrS(cx - 9f, cy + 2f, 7f, 7f, 2f, c, 1.7f)
    rrS(cx + 2f, cy + 2f, 7f, 7f, 2f, c, 1.7f)
}

fun DrawScope.iconChevron(cx: Float, cy: Float, c: Color) =
    poly(c, 2.4f, false, cx - 3f, cy - 7f, cx + 4f, cy, cx - 3f, cy + 7f)

fun DrawScope.iconSnow(cx: Float, cy: Float, c: Color, scale: Float = 1f) {
    val arm = 8f * scale
    val tw = 1.4f * scale
    for (i in 0 until 6) {
        val ang = i * 60f * 0.01745329f
        val ca = cos(ang)
        val sa = sin(ang)
        line(c, cx, cy, cx + ca * arm, cy + sa * arm, tw)
        val bx = cx + ca * arm * 0.62f
        val by = cy + sa * arm * 0.62f
        val a1 = ang + 0.85f
        val a2 = ang - 0.85f
        line(c, bx, by, bx + cos(a1) * 3.2f * scale, by + sin(a1) * 3.2f * scale, tw * 0.8f)
        line(c, bx, by, bx + cos(a2) * 3.2f * scale, by + sin(a2) * 3.2f * scale, tw * 0.8f)
    }
}

fun DrawScope.iconSettings(cx: Float, cy: Float, c: Color) {
    for (i in -1..1) {
        val y = cy + i * 6f
        line(c, cx - 9f, y, cx + 9f, y, 1.6f)
        drawCircle(c, 2.4f, Offset(cx + i * 5f, y))
    }
}

fun DrawScope.scaled(cx: Float, cy: Float, k: Float, block: DrawScope.() -> Unit) {
    withTransform({
        translate(cx, cy)
        scale(k, k, Offset.Zero)
    }) { block() }
}

fun DrawScope.drawLogo(x: Float, y: Float, sz: Float) {
    rrB(x, y, sz, sz, sz * 0.28f, dGrad(A(255, 28, 28, 32), A(255, 10, 10, 13), x, y, sz, sz))
    rrS(x, y, sz, sz, sz * 0.28f, A(255, 206, 206, 216), 1.2f)
    txt("G", x, y, sz, sz, sz * 0.56f, WHITE)
}

fun DrawScope.avatarDisc(a: AppState, cx: Float, cy: Float, r: Float) {
    val img = a.avatar ?: return
    val clip = Path().apply { addOval(Rect(cx - r, cy - r, cx + r, cy + r)) }
    clipPath(clip) {
        withTransform({
            translate(cx - r, cy - r)
            scale(2f * r / img.width, 2f * r / img.height, Offset.Zero)
        }) { drawImage(img) }
    }
}

fun curvePath(p: List<Offset>, tension: Float): Path {
    val path = Path()
    path.moveTo(p[0].x, p[0].y)
    val k = tension / 3f
    for (i in 0 until p.size - 1) {
        val p0 = if (i > 0) p[i - 1] else p[i]
        val p1 = p[i]
        val p2 = p[i + 1]
        val p3 = if (i + 2 < p.size) p[i + 2] else p[i + 1]
        path.cubicTo(
            p1.x + (p2.x - p0.x) * k, p1.y + (p2.y - p0.y) * k,
            p2.x - (p3.x - p1.x) * k, p2.y - (p3.y - p1.y) * k,
            p2.x, p2.y
        )
    }
    return path
}

fun DrawScope.reveal(a: AppState, idx: Int, x: Float, y: Float, w: Float, h: Float, block: DrawScope.() -> Unit) {
    val p = a.revealP(idx)
    withTransform({ translate(0f, (1f - p) * 7f) }) { block() }
    if (p < 0.999f) drawRect(A(((1f - p) * 250f).toInt(), 3, 3, 4), Offset(x - 4f, y), Size(w + 8f, h + 10f))
}