package com.nullvpn.app

import android.content.Context
import android.content.Intent
import android.os.Build
import java.io.File
import java.net.InetSocketAddress
import java.net.Socket

class VpnController(private val ctx: Context) {

    fun prepareEnv() {
        
    }

    fun start(configJson: String, splitEnabled: Boolean, splitApps: Set<String>) {
        NullVpnService.startError = null
        NullVpnService.startedOk = false
        val i = Intent(ctx, NullVpnService::class.java).apply {
            action = NullVpnService.ACTION_START
            putExtra(NullVpnService.EXTRA_CONFIG, configJson)
            putExtra(NullVpnService.EXTRA_SPLIT_ENABLED, splitEnabled)
            putExtra(NullVpnService.EXTRA_SPLIT_APPS, splitApps.joinToString(","))
        }
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            ctx.startForegroundService(i)
        } else {
            ctx.startService(i)
        }
    }

    fun stop() {
        val i = Intent(ctx, NullVpnService::class.java).apply { action = NullVpnService.ACTION_STOP }
        try { ctx.startService(i) } catch (_: Exception) {}
    }

    fun isRunning(): Boolean = NullVpnService.running

    fun stats(): Pair<Long, Long>? {
        if (!NullVpnService.running) return null
        return readTunStats()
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

    fun ping(): Int {
        if (!NullVpnService.running) return -1
        val p = NullVpnService.lastPing
        if (p > 0) return p
        val t0 = System.nanoTime()
        return try {
            Socket().use { it.connect(InetSocketAddress("1.1.1.1", 443), 1500) }
            ((System.nanoTime() - t0) / 1_000_000L).toInt().coerceAtLeast(1)
        } catch (_: Exception) { -1 }
    }
}
