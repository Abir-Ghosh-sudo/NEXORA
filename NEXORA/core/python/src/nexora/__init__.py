"""Python interface for the NEXORA native core.

The package is available when the optional CPython extension has been built.
"""

from ._native import ByteBuffer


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


__all__ = ["ByteBuffer", "create_buffer"]
