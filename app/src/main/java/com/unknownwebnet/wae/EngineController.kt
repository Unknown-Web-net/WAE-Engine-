package com.unknownwebnet.wae

/**
 * Owns one native engine runtime.
 *
 * Calls are serialized at this boundary so close() cannot race a method invoked
 * through this controller. Native code remains independently thread-safe because
 * engine work will eventually be invoked from more than one executor.
 */
class EngineController : AutoCloseable {
    private var nativeHandle: Long

    init {
        System.loadLibrary("wae_jni")
        nativeHandle = nativeCreateEngine()
        check(nativeHandle != 0L) { "Native engine creation returned an invalid handle" }
    }

    @Synchronized
    fun createSession(): Long {
        checkOpen()
        return nativeCreateSession(nativeHandle)
    }

    @Synchronized
    fun closeSession(sessionId: Long) {
        checkOpen()
        require(sessionId > 0L) { "sessionId must be positive" }
        nativeCloseSession(nativeHandle, sessionId)
    }

    @Synchronized
    fun sessionCount(): Int {
        checkOpen()
        return nativeSessionCount(nativeHandle)
    }

    @Synchronized
    override fun close() {
        val handle = nativeHandle
        if (handle == 0L) return
        nativeHandle = 0L
        nativeDestroyEngine(handle)
    }

    private fun checkOpen() {
        check(nativeHandle != 0L) { "EngineController is closed" }
    }

    private external fun nativeCreateEngine(): Long
    private external fun nativeDestroyEngine(handle: Long)
    private external fun nativeCreateSession(handle: Long): Long
    private external fun nativeCloseSession(handle: Long, sessionId: Long)
    private external fun nativeSessionCount(handle: Long): Int
}
