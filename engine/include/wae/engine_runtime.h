#pragma once

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <unordered_set>

namespace wae {

using SessionId = std::uint64_t;

enum class Status : std::uint8_t {
    kOk = 0,
    kInvalidArgument,
    kInvalidState,
    kNotFound,
    kResourceExhausted,
    kInternalError,
};

struct EngineConfig final {
    std::size_t max_sessions{16};
};

/**
 * Owns the process-local state for one engine instance.
 *
 * This class intentionally manages lifecycle and session identity only. It is
 * not a document loader or renderer. Public methods are safe for concurrent
 * callers; session IDs are monotonically allocated and never reused.
 */
class EngineRuntime final {
public:
    EngineRuntime() = default;
    EngineRuntime(const EngineRuntime&) = delete;
    EngineRuntime& operator=(const EngineRuntime&) = delete;
    EngineRuntime(EngineRuntime&&) = delete;
    EngineRuntime& operator=(EngineRuntime&&) = delete;
    ~EngineRuntime() = default;

    [[nodiscard]] Status initialize(const EngineConfig& config) noexcept;
    [[nodiscard]] Status create_session(SessionId* out_session_id) noexcept;
    [[nodiscard]] Status close_session(SessionId session_id) noexcept;
    [[nodiscard]] Status session_count(std::size_t* out_count) const noexcept;
    [[nodiscard]] Status shutdown() noexcept;

private:
    enum class State : std::uint8_t {
        kNew = 0,
        kRunning,
        kStopped,
    };

    mutable std::mutex mutex_;
    State state_{State::kNew};
    std::size_t max_sessions_{0};
    SessionId next_session_id_{1};
    std::unordered_set<SessionId> sessions_;
};

}  // namespace wae
