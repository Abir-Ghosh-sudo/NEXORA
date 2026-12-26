"""Local, thread-safe JSON configuration management for NEXORA.

This module deliberately uses only the Python standard library. It has no
network, cloud, telemetry, or API-key dependencies.
"""
from __future__ import annotations

import json
import math
import os
import tempfile
from dataclasses import dataclass
from pathlib import Path
from threading import RLock
from typing import Any, Callable, Mapping


class ConfigurationError(Exception):
    """Base exception for configuration operations."""


class ConfigurationParseError(ConfigurationError):
    """Raised when a configuration document is invalid JSON."""


class ConfigurationValidationError(ConfigurationError):
    """Raised when configuration data does not satisfy its schema."""


class ConfigurationIOError(ConfigurationError):
    """Raised when a configuration file cannot be read or written."""


@dataclass(frozen=True, slots=True)
class ConfigField:
    """Validation rule for one top-level configuration key."""

    expected_type: type | tuple[type, ...] | None = None
    required: bool = False
    validator: Callable[[Any], bool] | None = None
    description: str = ""

    def __post_init__(self) -> None:
        if self.expected_type is not None:
            types = (
                self.expected_type
                if isinstance(self.expected_type, tuple)
                else (self.expected_type,)
            )
            if not types or any(not isinstance(item, type) for item in types):
                raise TypeError("expected_type must be a type or non-empty tuple of types")
        if not isinstance(self.required, bool):
            raise TypeError("required must be a boolean")
        if self.validator is not None and not callable(self.validator):
            raise TypeError("validator must be callable")
        if not isinstance(self.description, str):
            raise TypeError("description must be a string")

    def validate(self, key: str, value: Any) -> None:
        if self.expected_type is not None:
            # bool is a subclass of int; exact bool/int distinctions matter in
            # JSON configuration and are therefore checked explicitly.
            expected = self.expected_type
            if expected is int and type(value) is not int:
                raise ConfigurationValidationError(
                    f"{key!r} must be an integer (booleans are not accepted)"
                )
            if expected is bool and type(value) is not bool:
                raise ConfigurationValidationError(f"{key!r} must be a boolean")
            if not isinstance(value, expected):
                names = (
                    ", ".join(t.__name__ for t in expected)
                    if isinstance(expected, tuple)
                    else expected.__name__
                )
                raise ConfigurationValidationError(
                    f"{key!r} must have type {names}"
                )
        if self.validator is not None:
            try:
                valid = self.validator(value)
            except Exception as exc:
                raise ConfigurationValidationError(
                    f"validator for {key!r} raised an exception"
                ) from exc
            if not valid:
                raise ConfigurationValidationError(
                    f"custom validation failed for {key!r}"
                )


class ConfigSchema:
    """Schema for validating required keys and typed configuration values."""

    def __init__(self, fields: Mapping[str, ConfigField] | None = None) -> None:
        self._fields: dict[str, ConfigField] = dict(fields or {})
        if any(not isinstance(key, str) or not key for key in self._fields):
            raise ValueError("schema keys must be non-empty strings")
        if any(not isinstance(value, ConfigField) for value in self._fields.values()):
            raise TypeError("schema values must be ConfigField instances")

    @property
    def fields(self) -> Mapping[str, ConfigField]:
        return dict(self._fields)

    def add_field(
        self,
        key: str,
        expected_type: type | tuple[type, ...] | None = None,
        *,
        required: bool = False,
        validator: Callable[[Any], bool] | None = None,
        description: str = "",
    ) -> None:
        if not isinstance(key, str) or not key:
            raise ValueError("schema key must be a non-empty string")
        if key in self._fields:
            raise ValueError(f"schema field already exists: {key}")
        if expected_type is not None:
            types = expected_type if isinstance(expected_type, tuple) else (expected_type,)
            if not types or any(not isinstance(item, type) for item in types):
                raise TypeError("expected_type must be a type or tuple of types")
        if validator is not None and not callable(validator):
            raise TypeError("validator must be callable")
        self._fields[key] = ConfigField(
            expected_type, required, validator, description
        )

    def validate(self, values: Mapping[str, Any]) -> None:
        if not isinstance(values, Mapping):
            raise ConfigurationValidationError("configuration root must be an object")
        for key, field in self._fields.items():
            if field.required and key not in values:
                raise ConfigurationValidationError(
                    f"required configuration key is missing: {key}"
                )
            if key in values:
                field.validate(key, values[key])


def _reject_duplicate_keys(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise ConfigurationParseError(f"duplicate JSON object key: {key!r}")
        result[key] = value
    return result


def _reject_non_finite(value: str) -> None:
    raise ConfigurationParseError(f"non-standard JSON numeric value: {value}")


def _validate_json_value(value: Any, *, path: str = "$") -> None:
    if value is None or type(value) in (bool, int, str):
        return
    if type(value) is float:
        if not math.isfinite(value):
            raise ConfigurationValidationError(
                f"non-finite floating-point value at {path}"
            )
        return
    if isinstance(value, list):
        for index, item in enumerate(value):
            _validate_json_value(item, path=f"{path}[{index}]")
        return
    if isinstance(value, dict):
        for key, item in value.items():
            if not isinstance(key, str):
                raise ConfigurationValidationError(
                    f"object key at {path} must be a string"
                )
            _validate_json_value(item, path=f"{path}.{key}")
        return
    raise ConfigurationValidationError(
        f"unsupported value type at {path}: {type(value).__name__}"
    )


class ConfigManager:
    """Manage an in-memory configuration with optional schema and JSON file I/O.

    Mutating and reading operations are protected by a re-entrant lock.
    Returned dictionaries/lists are deep copies so callers cannot mutate the
    manager's internal state without using its methods.
    """

    def __init__(
        self,
        initial: Mapping[str, Any] | None = None,
        *,
        defaults: Mapping[str, Any] | None = None,
        schema: ConfigSchema | None = None,
    ) -> None:
        if initial is not None and not isinstance(initial, Mapping):
            raise TypeError("initial configuration must be a mapping")
        if defaults is not None and not isinstance(defaults, Mapping):
            raise TypeError("defaults must be a mapping")
        if schema is not None and not isinstance(schema, ConfigSchema):
            raise TypeError("schema must be a ConfigSchema or None")
        self._lock = RLock()
        self._schema = schema
        self._defaults = dict(defaults or {})
        self._values = dict(self._defaults)
        if initial:
            self._values.update(initial)
        _validate_json_value(self._values)
        self.validate()

    @staticmethod
    def _copy(value: Any) -> Any:
        # JSON round-trip gives a safe deep copy and rejects unsupported values.
        return json.loads(json.dumps(value, allow_nan=False))

    def get(self, key: str, default: Any = None) -> Any:
        with self._lock:
            return self._copy(self._values.get(key, default))

    def set(self, key: str, value: Any) -> None:
        if not isinstance(key, str) or not key:
            raise ValueError("configuration key must be a non-empty string")
        _validate_json_value(value, path=f"$.{key}")
        with self._lock:
            candidate = dict(self._values)
            candidate[key] = value
            if self._schema is not None:
                self._schema.validate(candidate)
            self._values = candidate

    def update(self, values: Mapping[str, Any]) -> None:
        if not isinstance(values, Mapping):
            raise TypeError("update() expects a mapping")
        with self._lock:
            candidate = dict(self._values)
            candidate.update(values)
            _validate_json_value(candidate)
            if self._schema is not None:
                self._schema.validate(candidate)
            self._values = candidate

    def remove(self, key: str) -> bool:
        with self._lock:
            if key not in self._values:
                return False
            candidate = dict(self._values)
            del candidate[key]
            if self._schema is not None:
                self._schema.validate(candidate)
            self._values = candidate
            return True

    def contains(self, key: str) -> bool:
        with self._lock:
            return key in self._values

    def keys(self) -> tuple[str, ...]:
        with self._lock:
            return tuple(sorted(self._values))

    def snapshot(self) -> dict[str, Any]:
        with self._lock:
            return self._copy(self._values)

    def validate(self) -> bool:
        with self._lock:
            _validate_json_value(self._values)
            if self._schema is not None:
                self._schema.validate(self._values)
        return True

    def load(self, path: str | os.PathLike[str], *, merge: bool = False) -> None:
        file_path = Path(path)
        try:
            raw = file_path.read_text(encoding="utf-8")
        except OSError as exc:
            raise ConfigurationIOError(f"cannot read configuration file: {file_path}") from exc
        try:
            parsed = json.loads(
                raw,
                object_pairs_hook=_reject_duplicate_keys,
                parse_constant=_reject_non_finite,
            )
        except ConfigurationParseError:
            raise
        except (json.JSONDecodeError, UnicodeError) as exc:
            raise ConfigurationParseError(
                f"invalid JSON in configuration file {file_path}: {exc}"
            ) from exc
        if not isinstance(parsed, dict):
            raise ConfigurationParseError("configuration document root must be a JSON object")
        _validate_json_value(parsed)
        with self._lock:
            candidate = dict(self._values) if merge else dict(self._defaults)
            candidate.update(parsed)
            if self._schema is not None:
                self._schema.validate(candidate)
            self._values = candidate

    def save(
        self,
        path: str | os.PathLike[str],
        *,
        create_parents: bool = False,
        indent: int = 2,
    ) -> None:
        if not isinstance(indent, int) or isinstance(indent, bool) or indent < 0:
            raise ValueError("indent must be a non-negative integer")
        file_path = Path(path)
        with self._lock:
            self.validate()
            payload = json.dumps(
                self._values,
                ensure_ascii=False,
                allow_nan=False,
                indent=indent,
                sort_keys=True,
            ) + "\n"
        parent = file_path.parent
        try:
            if create_parents:
                parent.mkdir(parents=True, exist_ok=True)
            if not parent.exists() or not parent.is_dir():
                raise ConfigurationIOError(
                    f"configuration parent directory does not exist: {parent}"
                )
            temporary_name: str | None = None
            try:
                with tempfile.NamedTemporaryFile(
                    mode="w",
                    encoding="utf-8",
                    newline="\n",
                    dir=parent,
                    prefix=f".{file_path.name}.",
                    suffix=".tmp",
                    delete=False,
                ) as temporary:
                    temporary_name = temporary.name
                    temporary.write(payload)
                    temporary.flush()
                    os.fsync(temporary.fileno())
                os.replace(temporary_name, file_path)
                temporary_name = None
            finally:
                if temporary_name is not None:
                    try:
                        os.unlink(temporary_name)
                    except OSError:
                        pass
        except ConfigurationIOError:
            raise
        except OSError as exc:
            raise ConfigurationIOError(
                f"cannot save configuration file: {file_path}"
            ) from exc


__all__ = [
    "ConfigField",
    "ConfigManager",
    "ConfigSchema",
    "ConfigurationError",
    "ConfigurationIOError",
    "ConfigurationParseError",
    "ConfigurationValidationError",
]
