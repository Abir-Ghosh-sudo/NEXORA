"""Python interface for the NEXORA native core.

The package is available when the optional CPython extension has been built.
Pure-Python helpers (paths and configuration) remain usable independently.
"""

from . import configuration, paths
from .configuration import (
    ConfigField,
    ConfigManager,
    ConfigSchema,
    ConfigurationError,
    ConfigurationIOError,
    ConfigurationParseError,
    ConfigurationValidationError,
)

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


def create_buffer(initial_data=None):
    """Create a ByteBuffer, optionally initialized from bytes-like data.

    Args:
        initial_data: Any object supporting the Python buffer protocol, such
            as bytes, bytearray, or memoryview. If omitted, the buffer starts
            empty.

    Returns:
        ByteBuffer: A newly allocated native NEXORA byte buffer.

    Raises:
        TypeError: If initial_data does not support the buffer protocol.
        MemoryError: If the native buffer cannot allocate the requested data.
    """
    buffer = ByteBuffer()
    if initial_data is not None:
        buffer.append(initial_data)
    return buffer


__all__ = [
    "ByteBuffer",
    "ConfigField",
    "ConfigManager",
    "ConfigSchema",
    "ConfigurationError",
    "ConfigurationIOError",
    "ConfigurationParseError",
    "ConfigurationValidationError",
    "configuration",
    "create_buffer",
    "read_file",
    "write_file",
    "metadata",
    "directory_create",
    "directory_remove",
    "file_remove",
    "paths",
    "runtime_initialize",
    "runtime_shutdown",
    "runtime_is_initialized",
    "runtime_has_failed",
]
