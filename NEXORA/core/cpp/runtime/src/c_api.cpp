#include <nexora/runtime/c_api.h>

#include <nexora/runtime/runtime.hpp>

extern "C" nexora_runtime_status_t nexora_runtime_initialize(void) {
    using nexora::runtime::RuntimeResult;

    switch (nexora::runtime::Runtime::initialize()) {
        case RuntimeResult::Success:
            return NEXORA_RUNTIME_STATUS_OK;
        case RuntimeResult::AlreadyInitialized:
            return NEXORA_RUNTIME_STATUS_ALREADY_INITIALIZED;
        case RuntimeResult::InvalidState:
            return NEXORA_RUNTIME_STATUS_INVALID_STATE;
        case RuntimeResult::InitializationFailed:
            return NEXORA_RUNTIME_STATUS_INITIALIZATION_FAILED;
    }

    return NEXORA_RUNTIME_STATUS_INVALID_STATE;
}

extern "C" nexora_runtime_status_t nexora_runtime_shutdown(void) {
    using nexora::runtime::ShutdownResult;

    switch (nexora::runtime::Runtime::shutdown()) {
        case ShutdownResult::Success:
            return NEXORA_RUNTIME_STATUS_OK;
        case ShutdownResult::AlreadyStopped:
            return NEXORA_RUNTIME_STATUS_ALREADY_STOPPED;
        case ShutdownResult::InvalidState:
            return NEXORA_RUNTIME_STATUS_INVALID_STATE;
    }

    return NEXORA_RUNTIME_STATUS_INVALID_STATE;
}

extern "C" int32_t nexora_runtime_is_initialized(void) {
    return nexora::runtime::Runtime::isInitialized() ? 1 : 0;
}

extern "C" int32_t nexora_runtime_has_failed(void) {
    return nexora::runtime::Runtime::hasFailed() ? 1 : 0;
}
