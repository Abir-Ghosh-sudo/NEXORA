import os
import tempfile
import unittest

from nexora import (
    ByteBuffer,
    create_buffer,
    directory_create,
    directory_remove,
    file_remove,
    metadata,
    read_file,
    write_file,
)


class ByteBufferTests(unittest.TestCase):
    def test_create_buffer_without_initial_data(self):
        buffer = create_buffer()

        self.assertIsInstance(buffer, ByteBuffer)
        self.assertEqual(buffer.to_bytes(), b"")

    def test_create_buffer_from_bytes_like_data(self):
        payload = bytearray(b"NEXORA\x00Python")
        buffer = create_buffer(memoryview(payload))

        self.assertEqual(buffer.to_bytes(), bytes(payload))

    def test_create_buffer_rejects_non_bytes_like_data(self):
        with self.assertRaises(TypeError):
            create_buffer("not bytes")

    def test_constructor_rejects_arguments(self):
        with self.assertRaises(TypeError):
            ByteBuffer(1)

        with self.assertRaises(TypeError):
            ByteBuffer(capacity=16)

    def test_new_buffer_is_empty(self):
        buffer = ByteBuffer()

        self.assertEqual(buffer.size, 0)
        self.assertEqual(buffer.to_bytes(), b"")

    def test_len_reports_current_size(self):
        buffer = ByteBuffer()
        buffer.append(b"abc")

        self.assertEqual(len(buffer), 3)

        buffer.clear()
        self.assertEqual(len(buffer), 0)

    def test_bytes_protocol_returns_a_copy_of_contents(self):
        buffer = ByteBuffer()
        payload = b"NEXORA\x00Python"
        buffer.append(payload)

        self.assertEqual(bytes(buffer), payload)
        self.assertEqual(buffer.to_bytes(), payload)

    def test_append_preserves_binary_data(self):
        buffer = ByteBuffer()
        payload = b"nexora\x00core\xff"

        buffer.append(payload)

        self.assertEqual(buffer.to_bytes(), payload)
        self.assertEqual(buffer.size, len(payload))
        self.assertGreaterEqual(buffer.capacity, buffer.size)

    def test_multiple_appends_preserve_order(self):
        buffer = ByteBuffer()
        buffer.append(b"NEX")
        buffer.append(b"ORA")

        self.assertEqual(buffer.to_bytes(), b"NEXORA")
        self.assertEqual(buffer.size, 6)

    def test_clear_retains_capacity_and_allows_reuse(self):
        buffer = ByteBuffer()
        buffer.append(b"allocated")
        previous_capacity = buffer.capacity

        buffer.clear()

        self.assertEqual(buffer.size, 0)
        self.assertEqual(buffer.to_bytes(), b"")
        self.assertEqual(buffer.capacity, previous_capacity)

        buffer.append(b"reused")
        self.assertEqual(buffer.to_bytes(), b"reused")

    def test_reserve_grows_capacity_without_changing_contents(self):
        buffer = ByteBuffer()
        buffer.append(b"keep")

        buffer.reserve(256)

        self.assertGreaterEqual(buffer.capacity, 256)
        self.assertEqual(buffer.to_bytes(), b"keep")

    def test_reserve_rejects_negative_capacity(self):
        buffer = ByteBuffer()

        with self.assertRaises(ValueError):
            buffer.reserve(-1)

    def test_empty_append_is_a_noop(self):
        buffer = ByteBuffer()
        buffer.append(b"")

        self.assertEqual(buffer.size, 0)
        self.assertEqual(buffer.to_bytes(), b"")

    def test_append_rejects_non_bytes_like_values(self):
        buffer = ByteBuffer()

        with self.assertRaises(TypeError):
            buffer.append("not bytes")



class FileSystemTests(unittest.TestCase):
    def test_binary_file_round_trip_and_metadata(self):
        with tempfile.TemporaryDirectory() as directory:
            path = os.path.join(directory, "payload.bin")
            payload = b"NEXORA\x00filesystem\xff"

            write_file(path, memoryview(payload))

            self.assertEqual(read_file(path), payload)
            info = metadata(path)
            self.assertEqual(info["size_bytes"], len(payload))
            self.assertEqual(info["type"], "file")
            self.assertIsInstance(info["modified_time"], int)

            file_remove(path)
            with self.assertRaises(FileNotFoundError):
                read_file(path)

    def test_empty_file_round_trip(self):
        with tempfile.TemporaryDirectory() as directory:
            path = os.path.join(directory, "empty.bin")
            write_file(path, b"")
            self.assertEqual(read_file(path), b"")

    def test_directory_operations(self):
        with tempfile.TemporaryDirectory() as directory:
            path = os.path.join(directory, "child")
            directory_create(path)
            self.assertEqual(metadata(path)["type"], "directory")
            directory_remove(path)
            with self.assertRaises(FileNotFoundError):
                metadata(path)

    def test_invalid_paths_are_rejected(self):
        with self.assertRaises(ValueError):
            read_file("")

        with self.assertRaises(ValueError):
            read_file("invalid\\x00path")

    def test_directory_cannot_be_removed_as_a_file(self):
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaises(OSError):
                file_remove(directory)

if __name__ == "__main__":
    unittest.main()
