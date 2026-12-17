# Python Configuration API

The Python configuration module is local-only and uses the Python standard
library. It introduces no network access, cloud dependency, telemetry, or
external package requirement.

## Quick start

```python
from nexora.configuration import ConfigManager, ConfigSchema

schema = ConfigSchema()
schema.add_field("port", int, required=True, validator=lambda value: 0 < value < 65536)
schema.add_field("debug", bool)

config = ConfigManager(
    {"port": 8000, "debug": False},
    defaults={"log_level": "INFO"},
    schema=schema,
)

config.set("log_level", "DEBUG")
config.update({"debug": True})
config.save("config/app.json", create_parents=True)

loaded = ConfigManager(schema=schema)
loaded.load("config/app.json")
print(loaded.get("port"))
```

## API

- `ConfigManager(initial=None, defaults=None, schema=None)`: create an in-memory
  configuration. Explicit initial values override defaults.
- `get(key, default=None)`, `set(key, value)`, `update(mapping)`,
  `remove(key)`, `contains(key)`, `keys()`, and `snapshot()`: manage values.
- `validate()`: validate JSON-compatible values and the attached schema.
- `load(path, merge=False)`: load a JSON object. By default, file values
  replace current non-default values while defaults remain available.
- `save(path, create_parents=False, indent=2)`: write a JSON object through a
  temporary file in the destination directory, flush it, and atomically replace
  the destination where the platform supports `os.replace`.
- `ConfigSchema.add_field(key, expected_type, required=False, validator=None)`:
  register top-level field constraints.

## Safety and behavior

- JSON roots must be objects; nested objects and arrays are supported.
- Duplicate object keys and non-standard NaN/Infinity constants are rejected.
- Boolean values are not accepted as integers when a field expects `int`.
- Non-finite floats and non-JSON Python objects are rejected.
- Reads and mutations are guarded by a re-entrant lock. `get()` and
  `snapshot()` return deep copies.
- Schema validation is performed before a mutation is committed, so a failed
  update does not partially change the stored configuration.
- Saving does not create parent directories unless `create_parents=True`.
- File errors are raised as `ConfigurationIOError`; malformed documents as
  `ConfigurationParseError`; schema/value errors as
  `ConfigurationValidationError`.

The current Python implementation is a pure-Python configuration layer. The
existing C++ Configuration headers are being audited separately before adding
a stable C ABI; the current C++ JSON parser does not yet support nested
objects/arrays and must not be presented as feature-complete.
