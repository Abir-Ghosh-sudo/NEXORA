"""Verify pure-Python APIs remain importable without the optional extension."""

import subprocess
import sys
import textwrap


def test_package_import_without_native_extension():
    script = textwrap.dedent(
        """
        import importlib.abc
        import sys

        class BlockNativeExtension(importlib.abc.MetaPathFinder):
            def find_spec(self, fullname, path=None, target=None):
                if fullname == "nexora._native":
                    raise ModuleNotFoundError(
                        "blocked native extension for test", name=fullname
                    )
                return None

        sys.meta_path.insert(0, BlockNativeExtension())
        import nexora
        from nexora import ConfigManager, EventBus

        assert nexora.NATIVE_AVAILABLE is False
        assert ConfigManager is not None
        assert EventBus is not None
        try:
            nexora.create_buffer()
        except RuntimeError as error:
            assert "native bindings are unavailable" in str(error)
        else:
            raise AssertionError("create_buffer should require native bindings")
        """
    )
    result = subprocess.run(
        [sys.executable, "-c", script],
        check=False,
        capture_output=True,
        text=True,
    )
    assert result.returncode == 0, result.stdout + result.stderr
