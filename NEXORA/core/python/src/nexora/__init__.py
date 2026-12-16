"""Python interface for the NEXORA native core.

The package is available when the optional CPython extension has been built.
"""

from ._native import ByteBuffer

__all__ = ["ByteBuffer"]
