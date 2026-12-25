#include "wae/engine_runtime.h"

#include <limits>
#include <new>

namespace wae {

Status EngineRuntime::initialize(const EngineConfig& config) noexcept {
    if (config.max_sessions == 0) {
        return Status::kInvalidArgument;
    }

    const std::lock_guard<std::mutex> lock(mutex_);
    if (state_ != State::kNew) {
        return Status::kInvalidState;
    }

    max_sessions_ = config.max_sessions;
    state_ = State::kRunning;
    return Status::kOk;
}

Status EngineRuntime::create_session(SessionId* out_session_id) noexcept {
    if (out_session_id == nullptr) {
        return Status::kInvalidArgument;
    }
    *out_session_id = 0;

    const std::lock_guard<std::mutex> lock(mutex_);
    if (state_ != State::kRunning) {
        return Status::kInvalidState;
    }
    if (sessions_.size() >= max_sessions_) {
        return Status::kResourceExhausted;
    }

    // Keep IDs representable as a positive JNI jlong.
    constexpr SessionId kMaxJniHandle =
        static_cast<SessionId>(std::numeric_limits<std::int64_t>::max());
    if (next_session_id_ == 0 || next_session_id_ > kMaxJniHandle) {
        return Status::kResourceExhausted;
    }

    const SessionId candidate = next_session_id_;
    try {
        const auto [unused_iterator, inserted] = sessions_.insert(candidate);
        (void)unused_iterator;
        if (!inserted) {
            return Status::kInternalError;
        }
    } catch (const std::bad_alloc&) {
        return Status::kResourceExhausted;
    } catch (...) {
        return Status::kInternalError;
    }

    ++next_session_id_;
    *out_session_id = candidate;
    return Status::kOk;
}

Status EngineRuntime::close_session(SessionId session_id) noexcept {
    if (session_id == 0) {
        return Status::kInvalidArgument;
    }

    const std::lock_guard<std::mutex> lock(mutex_);
    if (state_ != State::kRunning) {
        return Status::kInvalidState;
    }

    return sessions_.erase(session_id) == 1
        ? Status::kOk
        : Status::kNotFound;
}

Status EngineRuntime::session_count(std::size_t* out_count) const noexcept {
    if (out_count == nullptr) {
        return Status::kInvalidArgument;
    }

    const std::lock_guard<std::mutex> lock(mutex_);
    *out_count = sessions_.size();
    return Status::kOk;
}

Status EngineRuntime::shutdown() noexcept {
    const std::lock_guard<std::mutex> lock(mutex_);
    if (state_ == State::kStopped) {
        return Status::kOk;
    }

    sessions_.clear();
    max_sessions_ = 0;
    state_ = State::kStopped;
    return Status::kOk;
}

}  // namespace wae
