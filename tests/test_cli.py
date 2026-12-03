"""Compile real native programs, then execute them. Standard library only."""
import os
import pathlib
import shutil
import subprocess
import sys
import tempfile
import unittest
PCC = str(pathlib.Path(sys.argv.pop(1)).resolve())
SUFFIX = '.exe' if os.name == 'nt' else ''

class CLI(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.folder = pathlib.Path(self.temp.name)
        self.source = self.folder / 'source with spaces.c'
        self.source.write_text('int main(void) { return 0; }\n')
        self.target = self.folder / ('answer' + SUFFIX)

    def pcc(self, *args, data=None):
        return subprocess.run([PCC, *map(str, args)], input=data,
                              cwd=self.folder, capture_output=True, text=True, timeout=30)

    def execute(self, path=None):
        # No compiler or pcc needs to be discoverable when the result runs.
        env = dict(os.environ, PATH='')
        result = subprocess.run([str(path or self.target)], capture_output=True,
                                input='', text=True, timeout=10, env=env)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stderr, '')
        return result.stdout

    def compile(self, *args, data=None):
        result = self.pcc(*args, '-o', self.target, data=data)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, '')

    def test_information(self):
        for flag, text in [('--help', 'Usage:'), ('--version', '1.1.0')]:
            result = self.pcc(flag)
            self.assertEqual(result.returncode, 0)
            self.assertIn(text, result.stdout)

    def test_native_output(self):
        self.compile(self.source, '--why')
        magic = self.target.read_bytes()[:4]
        if os.name == 'nt':
            self.assertEqual(magic[:2], b'MZ')
        elif sys.platform != 'darwin':
            self.assertEqual(magic, b'\x7fELF')
        self.assertEqual(self.execute(), 'Why?\n')
        self.assertIn('return 0', self.source.read_text())
        moved = self.folder / ('standalone' + SUFFIX)
        shutil.move(self.target, moved)
        self.assertEqual(self.execute(moved), 'Why?\n')

    def test_random_answers(self):
        answers = self.pcc('--list').stdout.splitlines()
        self.assertGreater(len(answers), 2)
        for _ in range(12):
            self.compile(self.source)
            answer = self.execute().strip()
            self.assertIn(answer, answers)
            self.assertEqual(self.execute().strip(), answer)
            self.target.unlink()

    def test_empty_large_invalid_and_stdin(self):
        for data in ['', 'x' * 100000, 'not C at all!']:
            self.compile('--why', '-', data=data)
            self.assertEqual(self.execute(), 'Why?\n')
            self.target.unlink()

    def test_default_output(self):
        result = self.pcc('--why', self.source)
        self.assertEqual(result.returncode, 0, result.stderr)
        default = self.folder / ('a.exe' if os.name == 'nt' else 'a.out')
        self.assertEqual(self.execute(default), 'Why?\n')

    def test_errors(self):
        for args in [[], ['--bogus'], ['-o'], ['a.c', 'b.c'],
                     ['-o', 'a', '-o', 'b', '-'], [self.source, '-o', '-']]:
            result = self.pcc(*args)
            self.assertEqual(result.returncode, 2)
            self.assertTrue(result.stderr)
            self.assertEqual(result.stdout, '')
        for args in [('does-not-exist.c',), (self.source, '-o', self.folder / 'missing' / 'a')]:
            self.assertEqual(self.pcc(*args).returncode, 1)

    def test_preserve_existing_files(self):
        original = self.source.read_bytes()
        self.assertEqual(self.pcc(self.source, '-o', self.source).returncode, 1)
        self.assertEqual(self.source.read_bytes(), original)
        self.target.write_text('keep me')
        self.assertEqual(self.pcc(self.source, '-o', self.target).returncode, 1)
        self.assertEqual(self.target.read_text(), 'keep me')
        alias = self.folder / 'hardlink.c'
        try:
            os.link(self.source, alias)
        except OSError:
            return
        self.assertEqual(self.pcc(self.source, '-o', alias).returncode, 1)
        self.assertEqual(self.source.read_bytes(), original)

    def test_dash_filename(self):
        source = self.folder / '-source.c'
        source.write_text('anything')
        result = self.pcc('--why', '-o', self.target, '--', '-source.c')
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(self.execute(), 'Why?\n')

if __name__ == '__main__':
    unittest.main()
