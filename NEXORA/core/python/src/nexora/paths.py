"""Portable path utilities for the NEXORA Python package.

These helpers use Python's standard-library path implementation. They do not
perform filesystem mutations; use the native filesystem API for I/O.
"""
from __future__ import annotations

import os
from pathlib import Path
from typing import Any


def _path(value: Any) -> str:
    try:
        result = os.fspath(value)
    except TypeError as exc:
        raise TypeError("path must be a string or os.PathLike object") from exc
    if not isinstance(result, str):
        raise TypeError("byte paths are not supported; pass a string path")
    if "\x00" in result:
        raise ValueError("path must not contain null bytes")
    return result


def join(*parts: Any) -> str:
    """Join path components using the host operating system's conventions."""
    if not parts:
        raise TypeError("join() requires at least one path component")
    return os.path.join(*(_path(part) for part in parts))


def normalize(value: Any) -> str:
    """Normalize redundant separators and dot segments without resolving links."""
    return os.path.normpath(_path(value))


def absolute(value: Any) -> str:
    """Return an absolute, normalized path without requiring it to exist."""
    return os.path.abspath(_path(value))


def parent(value: Any) -> str:
    """Return the parent directory component of a path."""
    return str(Path(_path(value)).parent)


def name(value: Any) -> str:
    """Return the final path component."""
    return Path(_path(value)).name


def stem(value: Any) -> str:
    """Return the final component without its final suffix."""
    return Path(_path(value)).stem


def suffix(value: Any) -> str:
    """Return the final component's final suffix, including the leading dot."""
    return Path(_path(value)).suffix


def exists(value: Any) -> bool:
    """Return whether a path exists (following symbolic links)."""
    return os.path.exists(_path(value))


def is_file(value: Any) -> bool:
    """Return whether a path refers to a regular file."""
    return os.path.isfile(_path(value))


def is_directory(value: Any) -> bool:
    """Return whether a path refers to a directory."""
    return os.path.isdir(_path(value))


__all__ = [
    "absolute",
    "exists",
    "is_directory",
    "is_file",
    "join",
    "name",
    "normalize",
    "parent",
    "stem",
    "suffix",
]
