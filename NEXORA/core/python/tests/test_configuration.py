import json
import tempfile
import unittest
from threading import Barrier, Thread
from pathlib import Path

from nexora.configuration import (
    ConfigField,
    ConfigManager,
    ConfigSchema,
    ConfigurationIOError,
    ConfigurationParseError,
    ConfigurationValidationError,
)


class ConfigSchemaTests(unittest.TestCase):
    def test_direct_config_field_construction_validates_rules(self):
        invalid_values = (
            {"expected_type": 42},
            {"expected_type": ()},
            {"expected_type": (int, 42)},
            {"required": "yes"},
            {"validator": "not-callable"},
            {"description": 1},
        )
        for arguments in invalid_values:
            with self.subTest(arguments=arguments):
                with self.assertRaises(TypeError):
                    ConfigField(**arguments)

    def test_required_and_typed_fields(self):
        schema = ConfigSchema()
        schema.add_field("port", int, required=True, validator=lambda value: 0 < value < 65536)
        schema.add_field("enabled", bool, required=True)
        manager = ConfigManager({"port": 8080, "enabled": True}, schema=schema)
        self.assertTrue(manager.validate())

    def test_bool_is_not_accepted_as_integer(self):
        schema = ConfigSchema({"port": ConfigField(expected_type=int, required=True)})
        with self.assertRaises(ConfigurationValidationError):
            ConfigManager({"port": True}, schema=schema)

    def test_missing_required_field_is_rejected(self):
        schema = ConfigSchema()
        schema.add_field("name", str, required=True)
        with self.assertRaises(ConfigurationValidationError):
            ConfigManager({}, schema=schema)

    def test_duplicate_schema_field_is_rejected(self):
        schema = ConfigSchema()
        schema.add_field("mode", str)
        with self.assertRaises(ValueError):
            schema.add_field("mode", str)


class ConfigManagerTests(unittest.TestCase):
    def test_invalid_schema_argument_is_rejected(self):
        with self.assertRaises(TypeError):
            ConfigManager(schema=object())

    def test_create_read_update_and_remove(self):
        manager = ConfigManager({"name": "NEXORA", "nested": {"level": 1}})
        self.assertEqual(manager.get("name"), "NEXORA")
        manager.set("version", 1)
        manager.update({"name": "NEXORA SDK", "enabled": True})
        self.assertEqual(manager.get("version"), 1)
        self.assertTrue(manager.contains("enabled"))
        self.assertTrue(manager.remove("enabled"))
        self.assertFalse(manager.remove("missing"))
        self.assertEqual(manager.keys(), ("name", "nested", "version"))

    def test_snapshot_and_get_are_defensive_copies(self):
        manager = ConfigManager({"nested": {"items": [1, 2]}})
        snapshot = manager.snapshot()
        snapshot["nested"]["items"].append(3)
        value = manager.get("nested")
        value["items"].append(4)
        self.assertEqual(manager.get("nested"), {"items": [1, 2]})

    def test_concurrent_updates_do_not_overwrite_each_other(self):
        manager = ConfigManager()
        worker_count = 8
        updates_per_worker = 25
        start = Barrier(worker_count)

        def apply_updates(worker_id):
            start.wait()
            for index in range(updates_per_worker):
                manager.update({f"worker_{worker_id}_{index}": index})

        workers = [
            Thread(target=apply_updates, args=(worker_id,))
            for worker_id in range(worker_count)
        ]
        for worker in workers:
            worker.start()
        for worker in workers:
            worker.join(timeout=5)
            self.assertFalse(worker.is_alive(), "configuration update worker timed out")

        self.assertEqual(
            len(manager.keys()),
            worker_count * updates_per_worker,
        )

    def test_invalid_json_values_are_rejected(self):
        manager = ConfigManager()
        with self.assertRaises(ConfigurationValidationError):
            manager.set("bad", object())
        with self.assertRaises(ConfigurationValidationError):
            manager.set("bad", float("nan"))

    def test_schema_rejection_does_not_mutate_existing_state(self):
        schema = ConfigSchema()
        schema.add_field("port", int, required=True, validator=lambda value: value > 0)
        manager = ConfigManager({"port": 8000}, schema=schema)
        with self.assertRaises(ConfigurationValidationError):
            manager.set("port", -1)
        self.assertEqual(manager.get("port"), 8000)


class ConfigFileTests(unittest.TestCase):
    def test_save_and_load_nested_json(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "settings" / "app.json"
            original = ConfigManager({
                "name": "NEXORA",
                "flags": [True, False],
                "database": {"port": 5432, "host": "localhost"},
                "nullable": None,
            })
            original.save(path, create_parents=True)
            loaded = ConfigManager()
            loaded.load(path)
            self.assertEqual(loaded.snapshot(), original.snapshot())

    def test_load_merge_and_defaults(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "partial.json"
            path.write_text(json.dumps({"mode": "safe"}), encoding="utf-8")
            manager = ConfigManager({"user": "local"}, defaults={"enabled": True})
            manager.load(path, merge=True)
            self.assertEqual(manager.snapshot(), {
                "enabled": True, "user": "local", "mode": "safe"
            })

    def test_duplicate_keys_and_nonstandard_numbers_are_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "bad.json"
            manager = ConfigManager()
            for payload in ('{"a": 1, "a": 2}', '{"a": NaN}'):
                path.write_text(payload, encoding="utf-8")
                with self.subTest(payload=payload):
                    with self.assertRaises(ConfigurationParseError):
                        manager.load(path)

    def test_non_object_root_and_malformed_json_are_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "bad.json"
            manager = ConfigManager()
            for payload in ("[]", "{", "null"):
                path.write_text(payload, encoding="utf-8")
                with self.subTest(payload=payload):
                    with self.assertRaises(ConfigurationParseError):
                        manager.load(path)

    def test_missing_file_raises_configuration_io_error(self):
        manager = ConfigManager()
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaises(ConfigurationIOError):
                manager.load(Path(directory) / "missing.json")


if __name__ == "__main__":
    unittest.main()
