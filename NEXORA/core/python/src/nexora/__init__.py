"""Python interface for the NEXORA core.

Pure-Python configuration, events, and path helpers remain importable when
the optional CPython extension has not been built. Native APIs are exported
only when the extension is available.
"""

from . import configuration, events, paths
from .configuration import (
    ConfigField,
    ConfigManager,
    ConfigSchema,
    ConfigurationError,
    ConfigurationIOError,
    ConfigurationParseError,
    ConfigurationValidationError,
)
from .events import EventBus, Subscription

try:
    from ._native import (
        ByteBuffer,
        directory_create,
        directory_remove,
        file_remove,
        metadata,
        read_file,
        runtime_has_failed,
        runtime_initialize,
        runtime_is_initialized,
        runtime_shutdown,
        write_file,
    )
except ModuleNotFoundError as error:
    if error.name not in {"nexora._native", f"{__package__}._native"}:
        raise
    NATIVE_AVAILABLE = False
else:
    NATIVE_AVAILABLE = True


def create_buffer(initial_data=None):
    """Create a native ByteBuffer, optionally initialized from bytes-like data."""
    if not NATIVE_AVAILABLE:
        raise RuntimeError(
            "NEXORA native bindings are unavailable; build with NEXORA_BUILD_PYTHON=ON."
        )
    buffer = ByteBuffer()
    if initial_data is not None:
        buffer.append(initial_data)
    return buffer


__all__ = [
    "ConfigField",
    "ConfigManager",
    "ConfigSchema",
    "ConfigurationError",
    "ConfigurationIOError",
    "ConfigurationParseError",
    "ConfigurationValidationError",
    "EventBus",
    "Subscription",
    "configuration",
    "events",
    "paths",
    "NATIVE_AVAILABLE",
]

if NATIVE_AVAILABLE:
    __all__ += [
        "ByteBuffer",
        "create_buffer",
        "read_file",
        "write_file",
        "metadata",
        "directory_create",
        "directory_remove",
        "file_remove",
        "runtime_initialize",
        "runtime_shutdown",
        "runtime_is_initialized",
        "runtime_has_failed",
    ]
