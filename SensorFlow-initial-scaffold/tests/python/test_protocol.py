import unittest

from sensorflow_diagnostics.protocol import GazePoint


class GazePointTests(unittest.TestCase):
    def test_valid_message(self) -> None:
        point = GazePoint.from_message(
            {
                "type": "gaze_point",
                "sequence": 1,
                "timestamp_us": 100,
                "x": 10.5,
                "y": 20.5,
                "valid": True,
            }
        )

        self.assertEqual(point.sequence, 1)
        self.assertEqual(point.x, 10.5)
        self.assertTrue(point.valid)

    def test_rejects_wrong_type(self) -> None:
        with self.assertRaises(ValueError):
            GazePoint.from_message(
                {
                    "type": "command",
                    "sequence": 1,
                    "timestamp_us": 100,
                    "x": 10.5,
                    "y": 20.5,
                    "valid": True,
                }
            )


if __name__ == "__main__":
    unittest.main()
