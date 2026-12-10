import unittest

import build_release_zips


class BuildReleaseZipsTest(unittest.TestCase):
    def test_macos_x86_64_mapping(self):
        self.assertEqual(
            build_release_zips.PLATFORM_OUT['engine-macos-x86_64'],
            'ioquakelive-macos-x86_64.zip',
        )
        self.assertFalse(
            build_release_zips.LAYER_SHARED['engine-macos-x86_64'],
        )


if __name__ == '__main__':
    unittest.main()
