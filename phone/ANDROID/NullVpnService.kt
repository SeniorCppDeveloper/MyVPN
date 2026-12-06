package com.nullvpn.app

import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.content.Intent
import android.net.ConnectivityManager
import android.net.Network
import android.net.VpnService
import android.os.Build
import android.os.ParcelFileDescriptor
import androidx.core.app.NotificationCompat
import kotlinx.coroutines.*
import libv2ray.CoreCallbackHandler
import libv2ray.CoreController
import libv2ray.Libv2ray
import org.json.JSONObject
import java.io.File
import java.net.InetSocketAddress
import java.net.Socket
import java.util.concurrent.atomic.AtomicBoolean

class NullVpnService : VpnService() {

    companion object {
        const val ACTION_START = "com.nullvpn.app.START"
        const val ACTION_STOP = "com.nullvpn.app.STOP"
        const val EXTRA_CONFIG = "config"
        const val EXTRA_SPLIT_ENABLED = "split_enabled"
        const val EXTRA_SPLIT_APPS = "split_apps"

        @Volatile var running = false
        @Volatile var startError: String? = null
        @Volatile var startedOk = false
        @Volatile var connectedAt: Long = 0L
        @Volatile var lastDown: Long = 0L
        @Volatile var lastUp: Long = 0L
        @Volatile var lastPing: Int = -1

        private const val CHANNEL_ID = "vpn_status_channel"
        private const val NOTIF_ID = 1001
    }

    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.IO)
    private var core: CoreController? = null
    private var pfd: ParcelFileDescriptor? = null
    private var tickJob: Job? = null
    private var downBase = 0L
    private var upBase = 0L
    private var haveBase = false
    private var lastSample = 0L
    private var lastConfig: String? = null
    private var lastSplitEnabled = false
    private var lastSplitApps: Set<String> = emptySet()
    private val restarting = AtomicBoolean(false)
    private var failCount = 0
    @Volatile private var envReady = false
    private var netCb: ConnectivityManager.NetworkCallback? = null

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        when (intent?.action) {
            ACTION_STOP -> {
                stopVpn()
                return START_NOT_STICKY
            }
            ACTION_START -> {
                val config = intent.getStringExtra(EXTRA_CONFIG) ?: return START_NOT_STICKY
                val splitEnabled = intent.getBooleanExtra(EXTRA_SPLIT_ENABLED, false)
                val splitApps = (intent.getStringExtra(EXTRA_SPLIT_APPS) ?: "").split(",").filter { it.isNotBlank() }.toSet()
                lastConfig = config
                lastSplitEnabled = splitEnabled
                lastSplitApps = splitApps
                scope.launch { startVpn(config, splitEnabled, splitApps, true) }
                return START_STICKY
            }
            else -> return START_NOT_STICKY
        }
    }

    override fun onDestroy() {
        stopVpn()
        scope.cancel()
        super.onDestroy()
    }

    override fun onRevoke() {
        stopVpn()
        super.onRevoke()
    }

    override fun onBind(intent: Intent?) = null

    private fun notify(msg: String) {
        val nm = getSystemService(NotificationManager::class.java)
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            val ch = NotificationChannel(CHANNEL_ID, "VPN", NotificationManager.IMPORTANCE_LOW)
            ch.setShowBadge(false)
            ch.setSound(null, null)
            nm.createNotificationChannel(ch)
        }
        val pi = PendingIntent.getActivity(this, 0, Intent(this, MainActivity::class.java), PendingIntent.FLAG_IMMUTABLE)
        val stopPi = PendingIntent.getService(this, 1, Intent(this, NullVpnService::class.java).setAction(ACTION_STOP), PendingIntent.FLAG_IMMUTABLE)
        val notif = NotificationCompat.Builder(this, CHANNEL_ID)
            .setSmallIcon(android.R.drawable.ic_lock_lock)
            .setContentTitle("VPN")
            .setContentText(msg)
            .setStyle(NotificationCompat.BigTextStyle().bigText(msg))
            .setOngoing(true)
            .setOnlyAlertOnce(true)
            .setContentIntent(pi)
            .setPriority(NotificationCompat.PRIORITY_LOW)
            .addAction(android.R.drawable.ic_media_pause, "Stop", stopPi)
            .build()
        startForeground(NOTIF_ID, notif)
    }

    private fun updateNotif(msg: String) {
        val nm = getSystemService(NotificationManager::class.java)
        val pi = PendingIntent.getActivity(this, 0, Intent(this, MainActivity::class.java), PendingIntent.FLAG_IMMUTABLE)
        val stopPi = PendingIntent.getService(this, 1, Intent(this, NullVpnService::class.java).setAction(ACTION_STOP), PendingIntent.FLAG_IMMUTABLE)
        val notif = NotificationCompat.Builder(this, CHANNEL_ID)
            .setSmallIcon(android.R.drawable.ic_lock_lock)
            .setContentTitle("VPN")
            .setContentText(msg)
            .setStyle(NotificationCompat.BigTextStyle().bigText(msg))
            .setOngoing(true)
            .setOnlyAlertOnce(true)
            .setContentIntent(pi)
            .setPriority(NotificationCompat.PRIORITY_LOW)
            .addAction(android.R.drawable.ic_media_pause, "Stop", stopPi)
            .build()
        nm.notify(NOTIF_ID, notif)
    }

    private suspend fun startVpn(configJson: String, splitEnabled: Boolean, splitApps: Set<String>, showError: Boolean) {
        stopVpnInternal()
        startError = null
        startedOk = false
        notify("Connecting")
        try {
            prepareEnv()

            val cfg = JSONObject(configJson)
            val socksPort = ensureSocksInbound(cfg)
            tuneConfig(cfg)
            val finalConfig = cfg.toString()

            val ctrl = Libv2ray.newCoreController(object : CoreCallbackHandler {
                override fun startup(): Long = 0
                override fun shutdown(): Long { running = false; return 0 }
                override fun onEmitStatus(l: Long, s: String?): Long = 0
            })
            try {
                ctrl.startLoop(finalConfig, 0)
            } catch (e: Throwable) {
                val detail = (e.message ?: e.javaClass.name) + (e.cause?.let { " | ${it.message}" } ?: "")
                throw RuntimeException(detail)
            }
            core = ctrl

            var ok = false
            for (i in 0 until 25) {
                if (pingLocal(socksPort)) { ok = true; break }
                delay(200)
            }
            if (!ok) {
                throw RuntimeException("No response")
            }

            val builder = Builder()
                .setSession("VPN")
                .setMtu(1400)
                .addAddress("10.10.0.2", 24)
                .addDnsServer("1.1.1.1")
                .addDnsServer("8.8.8.8")
                .addRoute("0.0.0.0", 0)
                .setBlocking(true)

            if (splitEnabled) {
                for (pkg in splitApps) {
                    if (pkg == packageName) continue
                    try { builder.addAllowedApplication(pkg) } catch (_: Exception) {}
                }
            } else {
                try { builder.addDisallowedApplication(packageName) } catch (_: Exception) {}
            }
            try { builder.addDisallowedApplication(packageName) } catch (_: Exception) {}

            val tun = builder.establish() ?: throw RuntimeException("Failed")
            pfd = tun

            val err = startTun2Socks(tun, socksPort)
            if (err != null) throw RuntimeException(err)

            running = true
            startedOk = true
            failCount = 0
            connectedAt = System.currentTimeMillis()
            haveBase = false
            lastSample = connectedAt
            lastPing = -1
            watchNetwork()
            startTicker()
            updateNotif("Connected")
        } catch (e: Throwable) {
            val full = (e.message ?: e.javaClass.name)
            startError = full
            stopVpnInternal()
            if (showError) {
                updateNotif(full.take(120))
                stopSelf()
            }
        }
    }

    private suspend fun restartVpn() {
        val cfg = lastConfig ?: return
        if (!restarting.compareAndSet(false, true)) return
        try {
            if (!running && startError != null) return
            startVpn(cfg, lastSplitEnabled, lastSplitApps, false)
        } finally {
            restarting.set(false)
        }
    }

    private fun tuneConfig(cfg: JSONObject) {
        val outbounds = cfg.optJSONArray("outbounds") ?: return
        for (i in 0 until outbounds.length()) {
            val ob = outbounds.optJSONObject(i) ?: continue
            val p = ob.optString("protocol")
            if (p == "vless" || p == "vmess" || p == "trojan") {
                val ss = ob.optJSONObject("streamSettings") ?: JSONObject().also { ob.put("streamSettings", it) }
                val sock = ss.optJSONObject("sockopt") ?: JSONObject().also { ss.put("sockopt", it) }
                if (!sock.has("tcpKeepAliveIdle")) sock.put("tcpKeepAliveIdle", 30)
                if (!sock.has("tcpKeepAliveInterval")) sock.put("tcpKeepAliveInterval", 30)
                if (!sock.has("tcpNoDelay")) sock.put("tcpNoDelay", true)
            }
        }
    }

    private fun startTicker() {
        tickJob?.cancel()
        tickJob = scope.launch {
            while (isActive) {
                if (!running) break
                try {
                    val s = readTunStats()
                    val now = System.currentTimeMillis()
                    if (s != null) {
                        val rx = s.first
                        val tx = s.second
                        if (!haveBase) {
                            downBase = rx; upBase = tx; haveBase = true
                        } else {
                            lastDown = (rx - downBase).coerceAtLeast(0)
                            lastUp = (tx - upBase).coerceAtLeast(0)
                        }
                    }
                    val p = pingInternet()
                    lastPing = p
                    if (p > 0) {
                        failCount = 0
                    } else {
                        failCount++
                    }
                    val secs = (now - connectedAt) / 1000L
                    val timeStr = String.format("%02d:%02d:%02d", secs / 3600, (secs / 60) % 60, secs % 60)
                    val pingStr = if (lastPing > 0) "${lastPing} ms" else "-"
                    val speedStr = formatSpeed()
                    updateNotif("$timeStr  $pingStr  $speedStr")
                    if (failCount >= 4 && lastConfig != null) {
                        failCount = 0
                        updateNotif("Reconnecting")
                        scope.launch { restartVpn() }
                        break
                    }
                } catch (_: Exception) {}
                delay(2000)
            }
        }
    }

    private fun formatSpeed(): String {
        val mb = lastDown / 1048576.0
        return String.format(java.util.Locale.US, "%.1f MB", mb)
    }

    private fun readTunStats(): Pair<Long, Long>? {
        return try {
            val f = File("/proc/net/dev")
            if (!f.exists()) return null
            for (line in f.readLines()) {
                val l = line.trim()
                if (l.startsWith("tun0:")) {
                    val parts = l.substringAfter(":").trim().split(Regex("\\s+"))
                    if (parts.size >= 16) {
                        val rx = parts[0].toLongOrNull() ?: 0L
                        val tx = parts[8].toLongOrNull() ?: 0L
                        return Pair(rx, tx)
                    }
                }
            }
            null
        } catch (_: Exception) { null }
    }

    private fun isValidXudpKey(key: String): Boolean {
        return try {
            val bytes = android.util.Base64.decode(key, android.util.Base64.URL_SAFE or android.util.Base64.NO_PADDING or android.util.Base64.NO_WRAP)
            bytes.size == 32
        } catch (_: Throwable) {
            try {
                val bytes = android.util.Base64.decode(key, android.util.Base64.DEFAULT)
                bytes.size == 32
            } catch (_: Throwable) { false }
        }
    }

    private fun genXudpKey(): String {
        val bytes = ByteArray(32)
        java.security.SecureRandom().nextBytes(bytes)
        return android.util.Base64.encodeToString(bytes, android.util.Base64.URL_SAFE or android.util.Base64.NO_PADDING or android.util.Base64.NO_WRAP)
    }

    private fun prepareEnv() {
        if (envReady) return
        try {
            go.Seq.setContext(applicationContext)
        } catch (_: Throwable) {}
        val base = filesDir.absolutePath
        val pref = getSharedPreferences("nullvpn", MODE_PRIVATE)
        var key = pref.getString("xudp_basekey_v2", null)
        if (key.isNullOrEmpty() || !isValidXudpKey(key)) {
            key = genXudpKey()
            pref.edit().putString("xudp_basekey_v2", key).apply()
        }
        try {
            Libv2ray.initCoreEnv(base, key)
            envReady = true
        } catch (e: Throwable) {
            try {
                Libv2ray.initCoreEnv(base, "")
                envReady = true
            } catch (_: Throwable) {
                throw RuntimeException("initCoreEnv: ${e.message ?: e.javaClass.name}", e)
            }
        }
    }

    private fun ensureSocksInbound(cfg: JSONObject): Int {
        var inbounds = cfg.optJSONArray("inbounds")
        if (inbounds == null) { inbounds = org.json.JSONArray(); cfg.put("inbounds", inbounds) }
        for (i in 0 until inbounds.length()) {
            val ib = inbounds.optJSONObject(i) ?: continue
            if (ib.optString("protocol") == "socks") {
                if (ib.optString("listen").isEmpty()) ib.put("listen", "127.0.0.1")
                return ib.optInt("port", 10808)
            }
        }
        val socks = JSONObject()
        socks.put("tag", "socks")
        socks.put("port", 10808)
        socks.put("listen", "127.0.0.1")
        socks.put("protocol", "socks")
        socks.put("settings", JSONObject().put("auth", "noauth").put("udp", true))
        socks.put("sniffing", JSONObject().put("enabled", true).put("destOverride", org.json.JSONArray().put("http").put("tls").put("quic")).put("routeOnly", false))
        inbounds.put(socks)
        return 10808
    }

    private fun startTun2Socks(tun: ParcelFileDescriptor, socksPort: Int): String? {
        val config = buildTunConfig(socksPort)
        val configFile = File(filesDir, "hev-socks5-tunnel.yaml")
        configFile.writeText(config)
        return try {
            hev.htproxy.TProxyService.TProxyStartService(configFile.absolutePath, tun.fd)
            Thread.sleep(300)
            null
        } catch (e: Throwable) {
            "tun2socks: ${e.message ?: e.javaClass.simpleName}"
        }
    }

    private fun buildTunConfig(socksPort: Int): String {
        return buildString {
            appendLine("tunnel:")
            appendLine("  name: tun0")
            appendLine("  mtu: 1400")
            appendLine("  ipv4: 10.10.0.2")
            appendLine("socks5:")
            appendLine("  port: $socksPort")
            appendLine("  address: 127.0.0.1")
            appendLine("  udp: 'udp'")
            appendLine("misc:")
            appendLine("  tcp-read-write-timeout: 60000")
            appendLine("  udp-read-write-timeout: 30000")
            appendLine("  log-level: error")
        }
    }

    private fun pingLocal(port: Int): Boolean {
        return try { Socket().use { it.connect(InetSocketAddress("127.0.0.1", port), 800) }; true } catch (_: Exception) { false }
    }

    private fun pingInternet(): Int {
        val t0 = System.nanoTime()
        return try {
            Socket().use { it.connect(InetSocketAddress("1.1.1.1", 443), 1500) }
            ((System.nanoTime() - t0) / 1_000_000L).toInt().coerceAtLeast(1)
        } catch (_: Exception) { -1 }
    }

    private fun stopVpn() {
        stopVpnInternal()
        stopForeground(STOP_FOREGROUND_REMOVE)
        stopSelf()
    }

    private fun watchNetwork() {
        unwatchNetwork()
        val cm = getSystemService(ConnectivityManager::class.java) ?: return
        val cb = object : ConnectivityManager.NetworkCallback() {
            override fun onAvailable(network: Network) {
                if (running && lastConfig != null && !restarting.get()) {
                    scope.launch { restartVpn() }
                }
            }
        }
        try { cm.registerDefaultNetworkCallback(cb); netCb = cb } catch (_: Exception) {}
    }

    private fun unwatchNetwork() {
        val cm = getSystemService(ConnectivityManager::class.java) ?: return
        val cb = netCb ?: return
        try { cm.unregisterNetworkCallback(cb) } catch (_: Exception) {}
        netCb = null
    }

    private fun stopVpnInternal() {
        running = false
        startedOk = false
        tickJob?.cancel(); tickJob = null
        unwatchNetwork()
        try { hev.htproxy.TProxyService.TProxyStopService() } catch (_: Throwable) {}
        try { pfd?.close() } catch (_: Exception) {}
        pfd = null
        try { core?.stopLoop() } catch (_: Exception) {}
        core = null
    }
}
