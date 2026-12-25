package com.unknownwebnet.wae

import android.app.Activity
import android.os.Bundle
import android.widget.TextView

/**
 * Diagnostic host only. This Activity does not claim to render web content.
 */
class MainActivity : Activity() {
    private var engine: EngineController? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        val status = TextView(this).apply {
            textSize = 16f
            setPadding(32, 48, 32, 32)
            text = "Starting WAE Engine runtime…"
        }
        setContentView(status)

        try {
            engine = EngineController()
            status.text = buildString {
                appendLine("WAE Engine")
                appendLine()
                appendLine("Native runtime: initialized")
                appendLine("Platform minimum: Android 13")
                appendLine("Native sessions: ${engine?.sessionCount()}")
                appendLine()
                append("Rendering and web-platform components are not implemented yet.")
            }
        } catch (error: Exception) {
            status.text = "WAE Engine initialization failed: ${error.message}"
        }
    }

    override fun onDestroy() {
        engine?.close()
        engine = null
        super.onDestroy()
    }
}
