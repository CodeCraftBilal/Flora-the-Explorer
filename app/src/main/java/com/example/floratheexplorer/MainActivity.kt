package com.example.floratheexplorer

import android.os.Bundle
import android.speech.tts.TextToSpeech
import android.view.WindowManager
import androidx.core.view.WindowCompat
import androidx.core.view.WindowInsetsCompat
import androidx.core.view.WindowInsetsControllerCompat
import com.google.androidgamesdk.GameActivity
import java.util.Locale

class MainActivity : GameActivity(), TextToSpeech.OnInitListener {
    private var tts: TextToSpeech? = null
    @Volatile
    private var ttsReady: Boolean = false

    companion object {
        init {
            System.loadLibrary("floratheexplorer")
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        hideSystemUi()
        try {
            tts = TextToSpeech(this, this)
        } catch (_: Exception) {
            ttsReady = false
        }
    }

    override fun onInit(status: Int) {
        if (status == TextToSpeech.SUCCESS) {
            val engine = tts ?: return
            val result = engine.setLanguage(Locale.US)
            ttsReady = result != TextToSpeech.LANG_MISSING_DATA &&
                result != TextToSpeech.LANG_NOT_SUPPORTED
            if (ttsReady) {
                engine.setSpeechRate(0.88f)
                engine.setPitch(1.12f)
            }
        }
    }

    /**
     * Invoked via JNI from C++ AudioManager when speaking plant names aloud.
     */
    @Suppress("unused")
    fun speakText(text: String) {
        if (!ttsReady) return
        runOnUiThread {
            try {
                tts?.speak(text, TextToSpeech.QUEUE_FLUSH, null, "flora_pronounce")
            } catch (_: Exception) {
                // Ignore TTS playback errors on stripped system images
            }
        }
    }

    /**
     * Invoked via JNI from C++ GameEngine when the player taps Exit.
     */
    @Suppress("unused")
    fun exitGame() {
        runOnUiThread {
            finishAndRemoveTask()
        }
    }

    override fun onDestroy() {
        try {
            tts?.stop()
            tts?.shutdown()
        } catch (_: Exception) {
        }
        tts = null
        ttsReady = false
        super.onDestroy()
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (hasFocus) {
            hideSystemUi()
        }
    }

    private fun hideSystemUi() {
        WindowCompat.setDecorFitsSystemWindows(window, false)
        WindowCompat.getInsetsController(window, window.decorView).apply {
            hide(WindowInsetsCompat.Type.systemBars())
            systemBarsBehavior =
                WindowInsetsControllerCompat.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
        }
    }
}