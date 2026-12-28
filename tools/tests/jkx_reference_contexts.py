# Copyright (C) 2026 JKX
"""Reference compiler profile fixtures. No retail sources or compilers required."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "jkx"))
import reference_contexts as contexts


class ReferenceTests(unittest.TestCase):
    def test_release(self):
        flags, removed, files = contexts.parse_dsp(r"""
!IF  "$(CFG)" == "game - Win32 Release JK2"
# ADD BASE CPP /D "BASE"
# ADD CPP /G6 /GX /I "../game" /D "QAGAME" /YX /FD /c
# SUBTRACT CPP /Fr
!ELSEIF  "$(CFG)" == "game - Win32 Debug JK2"
# ADD CPP /D "_DEBUG"
!ENDIF
SOURCE=.\bg_pmove.c
# PROP BASE Exclude_From_Build 1
# ADD CPP /D "LOCAL"
# End Source File
SOURCE=.\bg_lib.c
!IF  "$(CFG)" == "game - Win32 Release JK2"
# PROP Exclude_From_Build 1
!ENDIF
# End Source File
""")
        self.assertEqual(removed, ["/Fr"])
        self.assertTrue(files["./bg_lib.c"]["excluded"])
        source = files["./bg_pmove.c"]
        self.assertFalse(source["excluded"])
        self.assertEqual(contexts.translate(flags + source["add"]),
                         ["clang-cl", "--target=i686-pc-windows-msvc", "/EHsc",
                          "/I../game", "/DQAGAME", "/c", "/DLOCAL"])

    def test_unsupported(self):
        with self.assertRaises(ValueError):
            contexts.translate(["/unknown"])
        with self.assertRaises(ValueError):
            contexts.parse_dsp('!IF "$(CFG)" == "botlib - Win32 Debug JK2"\n# ADD CPP /c\n!ENDIF')


if __name__ == "__main__":
    unittest.main()
