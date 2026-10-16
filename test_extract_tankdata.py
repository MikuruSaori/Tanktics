"""Run with: python -m unittest test_extract_tankdata.py
Not run on the investigation host: no functioning Python interpreter was found.
"""
import unittest
from pathlib import Path
from extract_tankdata import parse

class ArchiveTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = (Path(__file__).parent / "game/data/tankdata.bin").read_bytes()

    def test_actual_archive(self):
        archive = parse(self.data)
        self.assertEqual((archive["group_count"], archive["level_count"]), (37, 40))
        self.assertEqual(len(archive["entries"]), 266)

    def test_bad_magic(self):
        with self.assertRaises(ValueError):
            parse(b"FAIL" + self.data[4:])

    def test_short_archive(self):
        for data in (self.data[:12], self.data[:-1]):
            with self.assertRaises(ValueError):
                parse(data)

    def test_bad_size(self):
        data = bytearray(self.data)
        data[944:948] = (1).to_bytes(4, "little")
        with self.assertRaises(ValueError):
            parse(data)

    def test_trailing_bytes(self):
        with self.assertRaises(ValueError):
            parse(self.data + b"\0")

