#include "wae/engine_runtime.h"

#include <atomic>
#include <cstdint>
#include <iostream>
#include <limits>
#include <thread>
#include <vector>

namespace {

int failures = 0;

void expect(bool condition, const char* description) {
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << description << '\n';
    }
}

void test_initialization_validation() {
    wae::EngineRuntime runtime;
    expect(runtime.initialize(wae::EngineConfig{0}) == wae::Status::kInvalidArgument,
           "zero session limit is rejected");

    wae::SessionId id = 99;
    expect(runtime.create_session(&id) == wae::Status::kInvalidState,
           "uninitialized runtime rejects session creation");
    expect(id == 0, "failed session creation clears output ID");

    expect(runtime.initialize(wae::EngineConfig{2}) == wae::Status::kOk,
           "valid configuration initializes runtime");
    expect(runtime.initialize(wae::EngineConfig{2}) == wae::Status::kInvalidState,
           "runtime cannot be initialized twice");
}

void test_session_limits_and_identity() {
    wae::EngineRuntime runtime;
    expect(runtime.initialize(wae::EngineConfig{2}) == wae::Status::kOk,
           "runtime initializes");

    wae::SessionId first = 0;
    wae::SessionId second = 0;
    wae::SessionId overflow = 0;
    expect(runtime.create_session(&first) == wae::Status::kOk,
           "first session is created");
    expect(runtime.create_session(&second) == wae::Status::kOk,
           "second session is created");
    expect(first > 0 && second > first, "session IDs are positive and monotonic");
    expect(runtime.create_session(&overflow) == wae::Status::kResourceExhausted,
           "configured session limit is enforced");

    std::size_t count = 0;
    expect(runtime.session_count(&count) == wae::Status::kOk && count == 2,
           "session count reports active sessions");
    expect(runtime.close_session(first) == wae::Status::kOk,
           "existing session closes");
    expect(runtime.close_session(first) == wae::Status::kNotFound,
           "closed session cannot be closed twice");
    expect(runtime.create_session(&overflow) == wae::Status::kOk && overflow > second,
           "closed session ID is not reused");

    expect(runtime.close_session(second) == wae::Status::kOk,
           "second session closes");
    expect(runtime.close_session(overflow) == wae::Status::kOk,
           "replacement session closes");
}

void test_shutdown_is_terminal_and_idempotent() {
    wae::EngineRuntime runtime;
    expect(runtime.initialize(wae::EngineConfig{4}) == wae::Status::kOk,
           "runtime initializes before shutdown test");

    wae::SessionId id = 0;
    expect(runtime.create_session(&id) == wae::Status::kOk,
           "session created before shutdown");
    expect(runtime.shutdown() == wae::Status::kOk, "shutdown succeeds");
    expect(runtime.shutdown() == wae::Status::kOk, "shutdown is idempotent");

    std::size_t count = 99;
    expect(runtime.session_count(&count) == wae::Status::kOk && count == 0,
           "shutdown clears all sessions");
    expect(runtime.create_session(&id) == wae::Status::kInvalidState,
           "stopped runtime rejects new sessions");
    expect(runtime.initialize(wae::EngineConfig{4}) == wae::Status::kInvalidState,
           "stopped runtime cannot be restarted");
}

void test_concurrent_session_operations() {
    constexpr int kWorkers = 8;
    constexpr int kIterations = 250;

    wae::EngineRuntime runtime;
    expect(runtime.initialize(wae::EngineConfig{
               static_cast<std::size_t>(kWorkers * kIterations)}) == wae::Status::kOk,
           "runtime initializes for concurrent test");

    std::atomic<int> worker_failures{0};
    std::vector<std::thread> workers;
    workers.reserve(kWorkers);

    for (int worker = 0; worker < kWorkers; ++worker) {
        workers.emplace_back([&runtime, &worker_failures]() {
            for (int iteration = 0; iteration < kIterations; ++iteration) {
                wae::SessionId id = 0;
                if (runtime.create_session(&id) != wae::Status::kOk || id == 0) {
                    ++worker_failures;
                    continue;
                }
                if (runtime.close_session(id) != wae::Status::kOk) {
                    ++worker_failures;
                }
            }
        });
    }

    for (auto& worker : workers) {
        worker.join();
    }

    std::size_t count = std::numeric_limits<std::size_t>::max();
    expect(worker_failures.load() == 0,
           "concurrent create/close operations complete without errors");
    expect(runtime.session_count(&count) == wae::Status::kOk && count == 0,
           "concurrent operations leave no active sessions");
}

}  // namespace

int main() {
    test_initialization_validation();
    test_session_limits_and_identity();
    test_shutdown_is_terminal_and_idempotent();
    test_concurrent_session_operations();

    if (failures != 0) {
        std::cerr << failures << " test assertion(s) failed\n";
        return 1;
    }

    std::cout << "All WAE native runtime tests passed\n";
    return 0;
}
