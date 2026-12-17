import unittest

from nexora import (
    runtime_has_failed,
    runtime_initialize,
    runtime_is_initialized,
    runtime_shutdown,
)


class RuntimeLifecycleTests(unittest.TestCase):
    def test_runtime_lifecycle_is_idempotently_reported(self):
        self.assertFalse(runtime_is_initialized())
        self.assertFalse(runtime_has_failed())

        self.assertTrue(runtime_initialize())
        self.assertTrue(runtime_is_initialized())
        self.assertFalse(runtime_initialize())

        self.assertTrue(runtime_shutdown())
        self.assertFalse(runtime_is_initialized())
        self.assertFalse(runtime_shutdown())
        self.assertFalse(runtime_has_failed())


if __name__ == "__main__":
    unittest.main()
