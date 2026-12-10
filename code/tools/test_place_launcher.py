import os
import tempfile
import unittest

import place_launcher


class PlaceLauncherTest(unittest.TestCase):
    def test_macos_x86_64_mapping(self):
        self.assertEqual(
            place_launcher.ASSETS['macos-x86_64'],
            'ioquakelive-setup-macos-x86_64.zip',
        )
        self.assertEqual(
            place_launcher.ENGINES['macos-x86_64'],
            'engine-macos-x86_64',
        )

    def test_asset_keys_only_returns_existing_engine_dirs(self):
        with tempfile.TemporaryDirectory() as root:
            os.makedirs(os.path.join(root, 'engine-linux-x86_64'))
            os.makedirs(os.path.join(root, 'engine-macos-x86_64'))
            self.assertCountEqual(
                place_launcher.asset_keys(root),
                ['linux-x86_64', 'macos-x86_64'],
            )


if __name__ == '__main__':
    unittest.main()
