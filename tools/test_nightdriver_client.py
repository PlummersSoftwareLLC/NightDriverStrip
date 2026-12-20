"""Regression checks for the command-line client, using no network or hardware."""

import struct
import unittest
from unittest.mock import patch

from tools import nightdriver_client as nd


def packet(width, height, rgb):
    return struct.pack("<4sII", b"DRLC", width, height) + bytes(rgb) * (width * height)


class PreviewTests(unittest.TestCase):
    def test_coalesced_frames_and_changed_dimensions(self):
        client = nd.ColorClient("test")
        first = packet(1, 1, (1, 2, 3))
        second = packet(2, 2, (4, 5, 6))
        client.data_queue.put(first + second)
        client.data_queue.put(None)
        self.assertEqual(client.capture_frames(1), [
            {"width": 1, "height": 1, "pixels": [(1, 2, 3)]},
            {"width": 2, "height": 2, "pixels": [(4, 5, 6)] * 4},
        ])

    def test_fragmented_frame_survives_capture_timeout(self):
        client = nd.ColorClient("test")
        frame = packet(2, 1, (8, 9, 10))
        client.data_queue.put(b"junk" + frame[:2])
        client.data_queue.put(frame[2:14])
        self.assertEqual(client.capture_frames(0.02), [])
        client.data_queue.put(frame[14:])
        client.data_queue.put(None)
        self.assertEqual(client.capture_frames(1), [
            {"width": 2, "height": 1, "pixels": [(8, 9, 10)] * 2},
        ])


class ClientTests(unittest.TestCase):
    @patch.object(nd.requests, "post")
    def test_boolean_settings_use_firmware_spelling(self, post):
        settings = {"useCelsius": True, "rememberCurrentEffect": False, "brightness": 80}
        nd.NightDriver("test").set_settings(settings)
        post.assert_called_once_with("http://test:80/settings", data={
            "useCelsius": "true", "rememberCurrentEffect": "false", "brightness": 80,
        })
        self.assertIs(settings["useCelsius"], True)

    @patch.object(nd.requests, "post")
    def test_cli_sets_brightness_on_requested_rest_port(self, post):
        with patch("sys.argv", ["nightdriver_client.py", "test", "--rest-port", "8080", "--set-brightness", "128"]):
            nd.main()
        post.assert_called_once_with("http://test:8080/settings", data={"brightness": 128})


if __name__ == "__main__":
    unittest.main()
