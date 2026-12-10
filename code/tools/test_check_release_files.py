import os
import tempfile
import unittest

import check_release_files


class CheckReleaseFilesTest(unittest.TestCase):
    def write(self, text):
        handle = tempfile.NamedTemporaryFile('w', suffix='.txt', delete=False)
        handle.write(text)
        handle.close()
        self.addCleanup(os.unlink, handle.name)
        return handle.name

    def listing(self, names):
        return ''.join(f'{name} 123 abcdef\n' for name in names)

    def test_complete_listing_passes(self):
        text = self.listing(check_release_files.REQUIRED)
        self.assertEqual(check_release_files.missing_files(text), [])
        self.assertEqual(check_release_files.main([self.write(text)]), 0)

    def test_partial_listing_fails(self):
        text = self.listing(['ioquakelive-linux-x86_64.zip'])
        self.assertEqual(len(check_release_files.missing_files(text)), 5)
        self.assertEqual(check_release_files.main([self.write(text)]), 1)

    def test_ignores_extra_files_and_blank_lines(self):
        text = '\n' + self.listing(check_release_files.REQUIRED)
        text += 'ioquakelive-setup-macos.zip 1 x\n\n'
        self.assertEqual(check_release_files.missing_files(text), [])


if __name__ == '__main__':
    unittest.main()
