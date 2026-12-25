# Native Runtime Foundation

## Scope

This increment implements engine-instance lifecycle and session identity only. A session is currently an owned runtime slot, not a loaded page. There is no HTML parser, DOM, CSS engine, network loader, JavaScript runtime, compositor, or web-content renderer in this increment.

## Ownership

- Each Kotlin `EngineController` owns exactly one native runtime handle.
- The JNI registry maps opaque positive `jlong` handles to `shared_ptr<EngineRuntime>`.
- Java never receives a native pointer.
- The registry mutex protects handle lookup, insertion, and removal.
- A JNI call that successfully looks up a runtime holds a shared reference for the duration of that call.
- Destroy removes the handle from the registry before shutting down the runtime. Calls that already acquired a shared reference are safe: runtime methods serialize through the runtime mutex and observe the stopped state after shutdown.

## Runtime state machine

`New → Running → Stopped`

Initialization is one-shot. Shutdown is idempotent and terminal. A stopped runtime cannot be restarted. Session IDs are monotonic, positive, never reused, and bounded to the positive signed 64-bit range so they can cross JNI without narrowing ambiguity.

## Concurrency

All mutable runtime state is protected by one mutex in this foundation increment. This favors a simple, auditable correctness baseline. Do not hold the JNI registry mutex while calling runtime methods. The Kotlin controller also serializes its own operations and close transition; native synchronization remains mandatory because future engine executors will call native subsystems without going through this single controller monitor.

## Resource limits

The configured maximum session count is enforced before allocation. Allocation failures are translated into status values in the native core and Java exceptions at the JNI boundary. The initial default is 16 sessions; it is a conservative lifecycle limit, not a claim about the eventual memory cost of a page.

## Error handling

Native APIs return explicit status codes and clear output parameters on failure. JNI converts invalid arguments to `IllegalArgumentException` and invalid state, missing handles, and resource failures to `IllegalStateException`. No C++ exception is allowed to cross the JNI boundary.

## Next boundaries

The next subsystem should be a document-independent task/event loop and cancellation model, followed by HTML tokenization and tree construction behind explicit input/output contracts. A session must not gain network or script capabilities merely because its identity exists.
