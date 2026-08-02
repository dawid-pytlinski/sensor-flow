from __future__ import annotations

from dataclasses import dataclass
from typing import Any


@dataclass(frozen=True, slots=True)
class GazePoint:
    sequence: int
    timestamp_us: int
    x: float
    y: float
    valid: bool

    @classmethod
    def from_message(cls, message: dict[str, Any]) -> "GazePoint":
        if message.get("type") != "gaze_point":
            raise ValueError("unsupported message type")

        sequence = message.get("sequence")
        timestamp_us = message.get("timestamp_us")
        x = message.get("x")
        y = message.get("y")
        valid = message.get("valid")

        if not isinstance(sequence, int) or sequence < 1:
            raise ValueError("sequence must be a positive integer")
        if not isinstance(timestamp_us, int) or timestamp_us < 0:
            raise ValueError("timestamp_us must be a non-negative integer")
        if not isinstance(x, (int, float)):
            raise ValueError("x must be numeric")
        if not isinstance(y, (int, float)):
            raise ValueError("y must be numeric")
        if not isinstance(valid, bool):
            raise ValueError("valid must be boolean")

        return cls(
            sequence=sequence,
            timestamp_us=timestamp_us,
            x=float(x),
            y=float(y),
            valid=valid,
        )
