package com.nullvpn.app

import androidx.activity.compose.BackHandler
import androidx.compose.animation.animateColorAsState
import androidx.compose.animation.core.animateFloatAsState
import androidx.compose.animation.core.tween
import androidx.compose.foundation.*
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.Image
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.BasicText
import androidx.compose.foundation.text.BasicTextField
import androidx.compose.foundation.text.KeyboardActions
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.foundation.interaction.collectIsPressedAsState
import androidx.compose.ui.draw.shadow
import androidx.compose.ui.graphics.graphicsLayer
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.*
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.layout.onSizeChanged
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.input.*
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp

const val W = 520f
fun cl(t: Float) = t.coerceIn(0f, 1f)
fun ease(t: Float): Float { val u = 1f - cl(t); return 1f - u * u * u }

private val Bg = Color(0xFF0E1220)
private val Card = Color(0xFF1A2033)
private val Ink = Color(0xFFEEF0F6)
private val Muted = Color(0xFF8A93AD)
private val Mint = Color(0xFF5EE6B5)
private val Amber = Color(0xFFFFC166)
private val Red = Color(0xFFFF7A85)

fun filterKey(s: String) = s.uppercase().filter { it in 'A'..'Z' || it in '2'..'7' }.take(20)

private object KeyVT : VisualTransformation {
    override fun filter(text: androidx.compose.ui.text.AnnotatedString): TransformedText {
        val raw = text.text
        val out = raw.chunked(5).joinToString("-")
        val map = object : OffsetMapping {
            override fun originalToTransformed(offset: Int) = if (offset <= 0) 0 else offset + (offset - 1) / 5
            override fun transformedToOriginal(offset: Int) = (offset - offset / 6).coerceIn(0, raw.length)
        }
        return TransformedText(androidx.compose.ui.text.AnnotatedString(out), map)
    }
}

@Composable
private fun T(s: String, size: Int = 16, color: Color = Ink, bold: Boolean = false, mod: Modifier = Modifier, center: Boolean = false) =
    BasicText(s, mod, TextStyle(color = color, fontSize = size.sp,
        fontWeight = if (bold) FontWeight.SemiBold else FontWeight.Normal,
        textAlign = if (center) TextAlign.Center else TextAlign.Start),
        overflow = TextOverflow.Ellipsis, maxLines = 2)

private val Violet = Color(0xFF7C6CFF)
private val Blue = Color(0xFF3FA9F5)

@Composable
private fun Btn(label: String, primary: Boolean = true, mod: Modifier = Modifier, colors: List<Color> = listOf(Violet, Blue), onClick: () -> Unit) {
    val src = remember { androidx.compose.foundation.interaction.MutableInteractionSource() }
    val pressed by src.collectIsPressedAsState()
    val k by animateFloatAsState(if (pressed) 0.96f else 1f, label = "press")
    val shape = RoundedCornerShape(20.dp)
    Box(mod.fillMaxWidth().height(60.dp).graphicsLayer { scaleX = k; scaleY = k }
        .shadow(if (primary) 14.dp else 0.dp, shape, ambientColor = colors[0], spotColor = colors[0])
        .clip(shape)
        .background(Brush.horizontalGradient(if (primary) colors else listOf(Card, Card)))
        .border(1.dp, Color.White.copy(alpha = if (primary) 0.25f else 0.08f), shape)
        .clickable(src, LocalIndication.current, onClick = onClick), Alignment.Center) {
        T(label, 17, Color.White, true)
    }
}

@Composable
private fun SubCard(a: AppState, onClick: (() -> Unit)? = null) {
    a.tick
    val active = a.isPremium()
    val shape = RoundedCornerShape(24.dp)
    val bg = if (active) listOf(Color(0xFF4B3FC4), Color(0xFF1F6FB2)) else listOf(Color(0xFF2A3150), Color(0xFF1A2033))
    val base = Modifier.fillMaxWidth().clip(shape).background(Brush.linearGradient(bg))
        .border(1.dp, Color.White.copy(alpha = 0.16f), shape)
    Column((if (onClick != null) base.clickable(onClick = onClick) else base).padding(20.dp)) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            Box(Modifier.size(44.dp).clip(RoundedCornerShape(14.dp)).background(Color.White.copy(alpha = 0.14f)), Alignment.Center) {
                T("♛", 24, Color(0xFFFFD77A))
            }
            Column(Modifier.weight(1f).padding(start = 14.dp)) {
                T(if (active) "Premium" else "Подписка не активна", 19, bold = true)
                val acc = a.acc
                T(if (active && acc != null) "до ${a.fmtDate(acc.subExpire)}" else "Оформите от ${PLANS[0].price} ₽", 13, Color.White.copy(alpha = 0.7f))
            }
            if (active) T("${a.daysLeftSub()} дн.", 24, bold = true)
            else if (onClick != null) T("›", 28)
        }
        if (active) {
            Box(Modifier.padding(top = 18.dp).fillMaxWidth().height(6.dp).clip(CircleShape).background(Color.White.copy(alpha = 0.18f))) {
                Box(Modifier.fillMaxWidth(cl(a.periodBar)).fillMaxHeight().background(Color.White))
            }
            Row(Modifier.padding(top = 10.dp)) {
                T("Трафик %.1f ГБ, безлимит".format(a.trafficShown), 13, mod = Modifier.weight(1f))
                if ((a.acc?.periodStart ?: 0L) > 0L) {
                    val left = kotlin.math.ceil((1f - a.periodFrac()) * 30f).toInt()
                    T("Сброс через $left дн.", 13, Color.White.copy(alpha = 0.7f))
                }
            }
        }
    }
}

@Composable
private fun Panel(mod: Modifier = Modifier, onClick: (() -> Unit)? = null, content: @Composable ColumnScope.() -> Unit) {
    val base = mod.fillMaxWidth().clip(RoundedCornerShape(20.dp)).background(Card)
    Column((if (onClick != null) base.clickable(onClick = onClick) else base).padding(18.dp), content = content)
}

@Composable
private fun Line(title: String, sub: String, onClick: () -> Unit, end: String = "›") = Panel(onClick = onClick) {
    Row(verticalAlignment = Alignment.CenterVertically) {
        Column(Modifier.weight(1f)) { T(title, bold = true); T(sub, 13, Muted) }
        T(end, 22, Muted)
    }
}

@Composable
private fun Field(value: String, hint: String, onChange: (String) -> Unit,
                  vt: VisualTransformation = VisualTransformation.None,
                  options: KeyboardOptions = KeyboardOptions.Default, onDone: () -> Unit = {}) {
    BasicTextField(value, onChange, singleLine = true, textStyle = TextStyle(Ink, 16.sp),
        cursorBrush = SolidColor(Mint), visualTransformation = vt, keyboardOptions = options,
        keyboardActions = KeyboardActions(onDone = { onDone() }),
        modifier = Modifier.fillMaxWidth(),
        decorationBox = { inner ->
            Box(Modifier.height(54.dp).clip(RoundedCornerShape(16.dp)).background(Card).padding(horizontal = 18.dp), Alignment.CenterStart) {
                if (value.isEmpty()) T(hint, color = Muted)
                inner()
            }
        })
}

@Composable
private fun Header(title: String, a: AppState) = Row(verticalAlignment = Alignment.CenterVertically) {
    Box(Modifier.size(48.dp).clip(CircleShape).background(Card).clickable { a.goTo(Screen.MAIN) }, Alignment.Center) { T("‹", 26) }
    T(title, 22, bold = true, mod = Modifier.padding(start = 14.dp))
}

@Composable
private fun Page(content: @Composable ColumnScope.() -> Unit) =
    Column(Modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(20.dp),
        verticalArrangement = Arrangement.spacedBy(14.dp), content = content)

@Composable
fun GloamApp(a: AppState) {
    var frame by remember { mutableStateOf(0L) }
    LaunchedEffect(a) {
        var last = withFrameNanos { it }
        var shown = 0L
        while (true) {
            val n = withFrameNanos { it }
            a.update(((n - last) / 1e9f).coerceAtMost(0.05f))
            last = n
            frame = n
            if (n - shown > 200_000_000L) { shown = n; a.tick = n }
        }
    }
    BackHandler(a.screen == Screen.SUB || a.screen == Screen.APPS || a.screen == Screen.SETTINGS) { a.goTo(Screen.MAIN) }

    Box(Modifier.fillMaxSize().background(Bg).onSizeChanged { a.setSize(it.width.toFloat(), it.height.toFloat()) }) {
        if (a.snowEnabled) Canvas(Modifier.fillMaxSize()) {
            frame.let { _ -> a.snow.forEach { drawCircle(Ink.copy(alpha = 0.18f), it.r * density * 0.6f, Offset(it.baseX * size.width, it.y * size.height)) } }
        }
        Box(Modifier.fillMaxSize().systemBarsPadding().imePadding()) {
            when (a.screen) {
                Screen.LOGIN, Screen.REGISTER -> Auth(a)
                Screen.MAIN -> Main(a)
                Screen.SUB -> Sub(a)
                Screen.APPS -> Apps(a)
                Screen.SETTINGS -> Settings(a)
            }
        }
    }
}

@Composable
private fun Auth(a: AppState) = Page {
    a.tick
    val reg = a.screen == Screen.REGISTER
    Spacer(Modifier.height(48.dp))
    T("NullVPN", 40, bold = true)
    T(if (reg) "Создайте аккаунт" else "Войдите, чтобы подключиться", color = Muted)
    Spacer(Modifier.height(16.dp))
    Field(a.inputUser, "Логин", { a.inputUser = it.replace("\n", "").replace("\t", "").take(20); a.loginError = "" })
    Field(a.inputPass, "Пароль", { a.inputPass = it.replace("\n", "").take(32); a.loginError = "" },
        PasswordVisualTransformation(), KeyboardOptions(keyboardType = KeyboardType.Password, imeAction = ImeAction.Done)) { a.submitAuth() }
    if (a.loginError.isNotEmpty()) T(a.loginError, 14, Red)
    Btn(if (a.authBusy) "Подождите…" else if (reg) "Создать аккаунт" else "Войти") { a.submitAuth() }
    Btn(if (reg) "У меня есть аккаунт" else "Зарегистрироваться", false) { a.activate(Hit.SWITCH) }
}

@Composable
private fun Main(a: AppState) = Page {
    a.tick
    val on = a.vstate == VState.ON
    val color by animateColorAsState(when (a.vstate) { VState.ON -> Mint; VState.CONNECTING -> Amber; else -> Muted }, label = "c")

    Row(verticalAlignment = Alignment.CenterVertically) {
        Box(Modifier.size(48.dp).clip(CircleShape).background(Card).clickable { a.pickAvatar?.invoke() }, Alignment.Center) {
            val img = a.avatar
            if (img != null) Image(img, "Аватар", Modifier.fillMaxSize(), contentScale = androidx.compose.ui.layout.ContentScale.Crop)
            else T(a.acc?.user?.take(1)?.uppercase() ?: "", 20, bold = true)
        }
        Column(Modifier.weight(1f).padding(horizontal = 12.dp)) {
            T(a.acc?.user ?: "", bold = true)
            T(if (a.isPremium()) "Подписка: ${a.daysLeftSub()} дн." else "Нет подписки", 13, Muted)
        }
        Box(Modifier.clip(CircleShape).clickable { a.goTo(Screen.SETTINGS) }.padding(10.dp)) { T("⚙\uFE0E", 24, Muted) }
    }

    val hero = RoundedCornerShape(32.dp)
    Column(Modifier.fillMaxWidth().clip(hero)
        .background(Brush.verticalGradient(listOf(color.copy(alpha = 0.22f), Card)))
        .border(1.dp, color.copy(alpha = 0.35f), hero).padding(24.dp),
        horizontalAlignment = Alignment.CenterHorizontally) {
        Canvas(Modifier.size(96.dp, 108.dp)) {
            val w = size.width; val h = size.height
            val shield = Path().apply {
                moveTo(w * .5f, 0f); lineTo(w, h * .17f); lineTo(w, h * .5f)
                cubicTo(w, h * .76f, w * .76f, h * .92f, w * .5f, h)
                cubicTo(w * .24f, h * .92f, 0f, h * .76f, 0f, h * .5f)
                lineTo(0f, h * .17f); close()
            }
            drawPath(shield, Brush.verticalGradient(listOf(color, color.copy(alpha = 0.45f))))
            val line = 7.dp.toPx()
            if (on) {
                drawLine(Bg, Offset(w * .29f, h * .49f), Offset(w * .44f, h * .63f), line, StrokeCap.Round)
                drawLine(Bg, Offset(w * .44f, h * .63f), Offset(w * .72f, h * .36f), line, StrokeCap.Round)
            } else {
                drawLine(Bg, Offset(w * .5f, h * .29f), Offset(w * .5f, h * .55f), line, StrokeCap.Round)
                drawCircle(Bg, line * .6f, Offset(w * .5f, h * .69f))
            }
        }
        T(when (a.vstate) { VState.ON -> "Вы защищены"; VState.CONNECTING -> "Подключаемся…"; else -> "Не защищено" }, 26, bold = true, mod = Modifier.padding(top = 16.dp))
        val sec = (System.currentTimeMillis() - a.connectedAt) / 1000
        T(if (on) "%02d:%02d:%02d".format(sec / 3600, sec / 60 % 60, sec % 60) else "Ваш трафик идёт напрямую", 14, Muted)
        Spacer(Modifier.height(22.dp))
        Btn(when (a.vstate) { VState.ON -> "Отключить"; VState.CONNECTING -> "Подождите…"; else -> "Подключить" },
            colors = if (on) listOf(Color(0xFFE5566D), Color(0xFFB83E7A)) else listOf(Violet, Blue)) { a.toggle() }
    }

    SubCard(a) { a.goTo(Screen.SUB) }
    if (on) Panel {
        Row {
            listOf("Загрузка" to "%.1f МБ/с".format(a.downSpeed / 1048576f), "Отдача" to "%.1f МБ/с".format(a.upSpeed / 1048576f),
                "Пинг" to if (a.ping > 0) "${a.ping} мс" else "—").forEach { (k, v) ->
                Column(Modifier.weight(1f)) { T(k, 12, Muted); T(v, 17, bold = true) }
            }
        }
        val p = a.pings.toList()
        if (p.size > 1) Canvas(Modifier.fillMaxWidth().padding(top = 14.dp).height(40.dp)) {
            val max = p.max().coerceAtLeast(1).toFloat()
            val path = Path()
            p.forEachIndexed { i, v ->
                val x = size.width * i / (p.size - 1); val y = size.height * (1f - v / max * 0.9f)
                if (i == 0) path.moveTo(x, y) else path.lineTo(x, y)
            }
            drawPath(path, Mint, style = Stroke(2.dp.toPx()))
        }
    }
    Line("Приложения", a.splitSummary(), { a.openApps() })
}

@Composable
private fun Sub(a: AppState) = Page {
    a.tick
    Header("Подписка", a)
    SubCard(a)
    T("Выберите тариф", 18, bold = true, mod = Modifier.padding(top = 8.dp))
    PLANS.forEachIndexed { i, p ->
        val sel = a.selPlan == i
        val shape = RoundedCornerShape(20.dp)
        Row(Modifier.fillMaxWidth().clip(shape)
            .background(Brush.horizontalGradient(if (sel) listOf(Violet.copy(alpha = 0.35f), Blue.copy(alpha = 0.18f)) else listOf(Card, Card)))
            .border(if (sel) 2.dp else 1.dp, if (sel) Violet else Color.White.copy(alpha = 0.07f), shape)
            .clickable { a.selPlan = i; a.tick++ }.padding(18.dp), verticalAlignment = Alignment.CenterVertically) {
            Column(Modifier.weight(1f)) {
                Row(verticalAlignment = Alignment.CenterVertically) {
                    T("${p.months} мес.", 18, bold = true)
                    T("−${100 - p.price * 100 / (BASE_PRICE * p.months)}%", 12, Bg, true,
                        Modifier.padding(start = 10.dp).clip(CircleShape).background(Mint).padding(horizontal = 8.dp, vertical = 2.dp))
                }
                T("${p.price / p.months} ₽ в месяц", 13, Muted)
            }
            T("${p.price} ₽", 22, bold = true)
        }
    }
    Btn("Купить за ${PLANS[a.selPlan].price} ₽") { a.openBuy() }
    T("Или введите ключ активации", 14, Muted)
    Field(a.inputKey, "XXXXX-XXXXX-XXXXX-XXXXX", { a.inputKey = filterKey(it) }, KeyVT,
        KeyboardOptions(capitalization = KeyboardCapitalization.Characters, keyboardType = KeyboardType.Ascii, imeAction = ImeAction.Done)) { a.redeemKey() }
    Btn("Активировать ключ", false) { a.redeemKey() }
    if (a.keyMsgT > 0f) T(a.keyMsg, 14, if (a.keyMsgOk) Mint else Red)
}

@Composable
private fun Apps(a: AppState) {
    a.tick
    Column(Modifier.fillMaxSize().padding(20.dp), verticalArrangement = Arrangement.spacedBy(12.dp)) {
        Header("Приложения", a)
        Line("Только выбранные", if (a.splitEnabled) "VPN для отмеченных" else "Сейчас VPN для всех",
            { a.activate(Hit.APPS_MASTER) }, if (a.splitEnabled) "●" else "○")
        if (a.splitEnabled) {
            Field(a.searchQuery, "Поиск приложения", { a.searchQuery = it })
            if (a.appsLoading) T("Загружаем приложения…", color = Muted)
            val list = a.filteredApps()
            if (!a.appsLoading && list.isEmpty()) T("Ничего не найдено", color = Muted)
            LazyColumn(Modifier.weight(1f)) {
                items(list, key = { it.pkg }) { app ->
                    val sel = app.pkg in a.splitSel
                    Row(Modifier.fillMaxWidth().clickable { a.toggleAppEnabled(app.pkg) }.padding(vertical = 10.dp), verticalAlignment = Alignment.CenterVertically) {
                        app.icon?.let { Image(it, null, Modifier.size(40.dp)) }
                        T(app.label, mod = Modifier.weight(1f).padding(horizontal = 14.dp))
                        Box(Modifier.size(24.dp).clip(CircleShape).background(if (sel) Mint else Card), Alignment.Center) { if (sel) T("✓", 14, Bg, true) }
                    }
                }
            }
            if (a.splitDirty()) Btn("Переподключить и применить") { a.activate(Hit.APPLY_SPLIT) }
        }
    }
}

@Composable
private fun Settings(a: AppState) = Page {
    var confirm by remember { mutableStateOf(false) }
    Header("Настройки", a)
    Line("Снег", if (a.snowEnabled) "Включён" else "Выключен", { a.toggleSnow() }, if (a.snowEnabled) "●" else "○")
    Btn(if (confirm) "Да, выйти из аккаунта" else "Выйти", false) { if (confirm) a.logout() else confirm = true }
    if (confirm) Btn("Остаться", false) { confirm = false }
}
