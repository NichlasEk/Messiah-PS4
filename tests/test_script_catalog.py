import tempfile
import unittest
from pathlib import Path

from tools.script_catalog import catalog, shapes


class ScriptCatalogTests(unittest.TestCase):
    def test_nested_calls_comments_and_strings(self):
        calls, errors = shapes('''
            // ignored(call())
            actor(Test) { outer(inner(1, 2), "),(", /* comma, */ 3); }
            empty(/* ignored argument() */); stringarg("");
            /* hidden() */
        ''')
        self.assertEqual(calls, [('actor', 1, True), ('outer', 3, False),
                                 ('inner', 2, False), ('empty', 0, False),
                                 ('stringarg', 1, False)])
        self.assertEqual(errors, [])

    def test_unclosed_location(self):
        calls, errors = shapes('\nmissing(1, nested())')
        self.assertEqual(errors, [])
        calls, errors = shapes('\nmissing(1, nested()')
        self.assertEqual(errors, [{'name': 'missing', 'line': 2}])
        self.assertEqual(calls, [('nested', 0, False)])

    def test_include_resolution_cycles_and_local_boundary(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            scripts = root / 'MessiahScripts'
            scripts.mkdir()
            (root / 'char.spt').write_text('#include "MESSIAHSCRIPTS\\A.hxx"\n')
            (scripts / 'A.hxx').write_text('#include "b.hxx"\nactor(A) {}')
            (scripts / 'B.hxx').write_text('#include "A.hxx"\n#include "../outside.hxx"\n')
            (scripts / 'unused.hxx').write_text('unused();')
            result = catalog(root)
        self.assertEqual(result['source_files'], 4)
        self.assertEqual(result['possible_entry_closure_files'], 3)
        self.assertEqual(result['block_head_shapes'], {'actor': 1})
        self.assertEqual(len(result['missing_includes']), 1)
        self.assertEqual(result['missing_includes'][0]['error'], 'nonlocal include')
