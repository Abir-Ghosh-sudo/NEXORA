import os
import tempfile
import unittest

from nexora import paths


class PathUtilityTests(unittest.TestCase):
    def test_join_normalizes_components(self):
        self.assertEqual(paths.join("alpha", "beta", "file.txt"),
                         os.path.join("alpha", "beta", "file.txt"))

    def test_join_requires_components(self):
        with self.assertRaises(TypeError):
            paths.join()

    def test_join_accepts_pathlike_objects(self):
        with tempfile.TemporaryDirectory() as directory:
            self.assertEqual(paths.join(directory, os.fspath("child")),
                             os.path.join(directory, "child"))

    def test_normalize_collapses_dot_segments(self):
        self.assertEqual(paths.normalize(os.path.join("alpha", ".", "beta", "..", "gamma")),
                         os.path.normpath(os.path.join("alpha", ".", "beta", "..", "gamma")))

    def test_absolute_is_absolute_and_does_not_require_existence(self):
        result = paths.absolute("nexora-does-not-exist")
        self.assertTrue(os.path.isabs(result))

    def test_name_parent_stem_and_suffix(self):
        value = os.path.join("workspace", "module.test.py")
        self.assertEqual(paths.name(value), "module.test.py")
        self.assertEqual(paths.parent(value), "workspace")
        self.assertEqual(paths.stem(value), "module.test")
        self.assertEqual(paths.suffix(value), ".py")

    def test_filesystem_predicates(self):
        with tempfile.TemporaryDirectory() as directory:
            file_path = os.path.join(directory, "sample.txt")
            with open(file_path, "w", encoding="utf-8") as stream:
                stream.write("nexora")
            self.assertTrue(paths.exists(file_path))
            self.assertTrue(paths.is_file(file_path))
            self.assertFalse(paths.is_directory(file_path))
            self.assertTrue(paths.is_directory(directory))

    def test_nonexistent_path_predicates(self):
        with tempfile.TemporaryDirectory() as directory:
            missing = os.path.join(directory, "missing")
            self.assertFalse(paths.exists(missing))
            self.assertFalse(paths.is_file(missing))
            self.assertFalse(paths.is_directory(missing))

    def test_null_bytes_are_rejected(self):
        for operation in (paths.normalize, paths.absolute, paths.parent,
                          paths.name, paths.stem, paths.suffix,
                          paths.exists, paths.is_file, paths.is_directory):
            with self.subTest(operation=operation.__name__):
                with self.assertRaises(ValueError):
                    operation("invalid\x00path")

    def test_bytes_paths_are_rejected_explicitly(self):
        with self.assertRaises(TypeError):
            paths.normalize(b"not-a-text-path")


if __name__ == "__main__":
    unittest.main()
