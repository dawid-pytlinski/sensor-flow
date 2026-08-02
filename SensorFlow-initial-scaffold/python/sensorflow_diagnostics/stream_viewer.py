from __future__ import annotations

import json
import sys
import time
from dataclasses import dataclass

from .protocol import GazePoint


@dataclass(slots=True)
class StreamStats:
    received: int = 0
    invalid: int = 0
    malformed: int = 0
    first_timestamp_us: int | None = None
    last_timestamp_us: int | None = None

    def update(self, point: GazePoint) -> None:
        self.received += 1
        if not point.valid:
            self.invalid += 1
        if self.first_timestamp_us is None:
            self.first_timestamp_us = point.timestamp_us
        self.last_timestamp_us = point.timestamp_us

    @property
    def measured_rate_hz(self) -> float | None:
        if (
            self.received < 2
            or self.first_timestamp_us is None
            or self.last_timestamp_us is None
        ):
            return None

        elapsed_s = (self.last_timestamp_us - self.first_timestamp_us) / 1_000_000
        if elapsed_s <= 0:
            return None
        return (self.received - 1) / elapsed_s


def main() -> int:
    stats = StreamStats()
    last_report = time.monotonic()

    for raw_line in sys.stdin:
        line = raw_line.strip()
        if not line:
            continue

        try:
            message = json.loads(line)
            if not isinstance(message, dict):
                raise ValueError("message must be a JSON object")
            point = GazePoint.from_message(message)
        except (json.JSONDecodeError, ValueError) as error:
            stats.malformed += 1
            print(f"[warning] rejected message: {error}", file=sys.stderr)
            continue

        stats.update(point)

        now = time.monotonic()
        if now - last_report >= 1.0:
            rate = stats.measured_rate_hz
            rate_text = "n/a" if rate is None else f"{rate:.1f} Hz"
            print(
                f"received={stats.received} "
                f"invalid={stats.invalid} "
                f"malformed={stats.malformed} "
                f"rate={rate_text} "
                f"position=({point.x:.1f}, {point.y:.1f})"
            )
            last_report = now

    rate = stats.measured_rate_hz
    rate_text = "n/a" if rate is None else f"{rate:.1f} Hz"
    print(
        f"stream complete: received={stats.received}, "
        f"invalid={stats.invalid}, malformed={stats.malformed}, rate={rate_text}"
    )

    return 0 if stats.malformed == 0 and stats.received > 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
