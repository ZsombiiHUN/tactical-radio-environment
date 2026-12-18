"""Regression tests for the radio generator's preflight checks."""

import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import new_radio


class DocumentationTests(unittest.TestCase):
    def test_collisions_abort_before_any_write(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "sys_bf888s").mkdir()
            page = root / "an-prc-163.md"
            page.write_text("original", encoding="utf-8")
            sidebar = root / "sidebar.yml"
            sidebar.write_text("  url: /wiki/radios/reserved\n", encoding="utf-8")
            with patch.multiple(new_radio, ADDONS=directory, RADIO_DOCS=directory, SIDEBAR=str(sidebar)):
                for display in ("AN/PRC-163", "an prc 163", "Reserved", "!!!"):
                    for dry_run in (False, True):
                        with self.subTest(display=display, dry_run=dry_run):
                            generator = new_radio.Scaffold("prc999", "bf888s", display, dry_run)
                            with patch.object(generator, "copy") as copy, self.assertRaises(SystemExit):
                                generator.run()
                            copy.assert_not_called()
                            self.assertEqual(page.read_text(encoding="utf-8"), "original")


if __name__ == "__main__":
    unittest.main()
