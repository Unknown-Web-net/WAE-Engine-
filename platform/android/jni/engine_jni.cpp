#include <jni.h>

#include "wae/engine_runtime.h"

#include <cstdint>
#include <limits>
#include <memory>
#include <mutex>
#include <new>
#include <unordered_map>

namespace {

using wae::EngineConfig;
using wae::EngineRuntime;
using wae::SessionId;
using wae::Status;

std::mutex g_registry_mutex;
std::unordered_map<jlong, std::shared_ptr<EngineRuntime>> g_engines;
jlong g_next_handle = 1;

void throw_illegal_state(JNIEnv* env, const char* message) noexcept {
    if (env->ExceptionCheck()) return;
    jclass exception_class = env->FindClass("java/lang/IllegalStateException");
    if (exception_class != nullptr) {
        (void)env->ThrowNew(exception_class, message);
    }
}

void throw_illegal_argument(JNIEnv* env, const char* message) noexcept {
    if (env->ExceptionCheck()) return;
    jclass exception_class = env->FindClass("java/lang/IllegalArgumentException");
    if (exception_class != nullptr) {
        (void)env->ThrowNew(exception_class, message);
    }
}

const char* status_message(Status status) noexcept {
    switch (status) {
        case Status::kOk: return "ok";
        case Status::kInvalidArgument: return "Invalid native argument";
        case Status::kInvalidState: return "Engine runtime is not in a valid state";
        case Status::kNotFound: return "Native session was not found";
        case Status::kResourceExhausted: return "Native engine resource limit reached";
        case Status::kInternalError: return "Native engine internal error";
    }
    return "Unknown native engine error";
}

bool require_ok(JNIEnv* env, Status status) noexcept {
    if (status == Status::kOk) return true;
    if (status == Status::kInvalidArgument) {
        throw_illegal_argument(env, status_message(status));
    } else {
        throw_illegal_state(env, status_message(status));
    }
    return false;
}

std::shared_ptr<EngineRuntime> find_engine(JNIEnv* env, jlong handle) noexcept {
    if (handle <= 0) {
        throw_illegal_argument(env, "Engine handle must be positive");
        return {};
    }

    const std::lock_guard<std::mutex> lock(g_registry_mutex);
    const auto found = g_engines.find(handle);
    if (found == g_engines.end()) {
        throw_illegal_state(env, "Engine handle is invalid or already closed");
        return {};
    }
    return found->second;
}

}  // namespace

extern "C" JNIEXPORT jlong JNICALL
Java_com_unknownwebnet_wae_EngineController_nativeCreateEngine(
    JNIEnv* env, jobject /* thiz */) {
    try {
        auto runtime = std::make_shared<EngineRuntime>();
        if (!require_ok(env, runtime->initialize(EngineConfig{}))) {
            return 0;
        }

        const std::lock_guard<std::mutex> lock(g_registry_mutex);
        constexpr jlong kMaxHandle = std::numeric_limits<jlong>::max();
        if (g_next_handle <= 0 || g_next_handle > kMaxHandle) {
            throw_illegal_state(env, "Native engine handle space exhausted");
            return 0;
        }

        const jlong handle = g_next_handle;
        g_next_handle = (g_next_handle == kMaxHandle) ? 0 : g_next_handle + 1;
        const auto [unused_iterator, inserted] =
            g_engines.emplace(handle, std::move(runtime));
        (void)unused_iterator;
        if (!inserted) {
            throw_illegal_state(env, "Native engine handle collision");
            return 0;
        }
        return handle;
    } catch (const std::bad_alloc&) {
        throw_illegal_state(env, "Insufficient memory to create engine runtime");
    } catch (...) {
        throw_illegal_state(env, "Unexpected failure creating engine runtime");
    }
    return 0;
}

extern "C" JNIEXPORT void JNICALL
Java_com_unknownwebnet_wae_EngineController_nativeDestroyEngine(
    JNIEnv* env, jobject /* thiz */, jlong handle) {
    std::shared_ptr<EngineRuntime> runtime;
    {
        const std::lock_guard<std::mutex> lock(g_registry_mutex);
        const auto found = g_engines.find(handle);
        if (handle <= 0 || found == g_engines.end()) {
            throw_illegal_state(env, "Engine handle is invalid or already closed");
            return;
        }
        runtime = std::move(found->second);
        g_engines.erase(found);
    }
    (void)runtime->shutdown();
}

extern "C" JNIEXPORT jlong JNICALL
Java_com_unknownwebnet_wae_EngineController_nativeCreateSession(
    JNIEnv* env, jobject /* thiz */, jlong handle) {
    const auto runtime = find_engine(env, handle);
    if (!runtime) return 0;

    SessionId session_id = 0;
    if (!require_ok(env, runtime->create_session(&session_id))) return 0;
    return static_cast<jlong>(session_id);
}

extern "C" JNIEXPORT void JNICALL
Java_com_unknownwebnet_wae_EngineController_nativeCloseSession(
    JNIEnv* env, jobject /* thiz */, jlong handle, jlong session_id) {
    const auto runtime = find_engine(env, handle);
    if (!runtime) return;
    if (session_id <= 0) {
        throw_illegal_argument(env, "Session ID must be positive");
        return;
    }
    (void)require_ok(env, runtime->close_session(static_cast<SessionId>(session_id)));
}

extern "C" JNIEXPORT jint JNICALL
Java_com_unknownwebnet_wae_EngineController_nativeSessionCount(
    JNIEnv* env, jobject /* thiz */, jlong handle) {
    const auto runtime = find_engine(env, handle);
    if (!runtime) return 0;

    std::size_t count = 0;
    if (!require_ok(env, runtime->session_count(&count))) return 0;
    if (count > static_cast<std::size_t>(std::numeric_limits<jint>::max())) {
        throw_illegal_state(env, "Session count exceeds JNI integer range");
        return 0;
    }
    return static_cast<jint>(count);
}
