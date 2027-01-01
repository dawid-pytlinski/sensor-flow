"""SensorFlow persistent GPU ASR service."""

import os
import sys
import ctypes
import json
import time

from pathlib import Path
from http.server import BaseHTTPRequestHandler, HTTPServer

import numpy as np


HOST = "127.0.0.1"
PORT = 8766

SAMPLE_RATE = 16000
MAX_AUDIO_SECONDS = 30
MAX_BYTES = SAMPLE_RATE * MAX_AUDIO_SECONDS * 4


# CUDA runtime configuration

root = Path(sys.prefix) / "Lib/site-packages/nvidia"

dll_dirs = sorted({
    path.parent for path in root.rglob("*.dll")
})

os.environ["PATH"] = os.pathsep.join(
    [str(d) for d in dll_dirs] +
    [os.environ["PATH"]]
)

dll_handles = [
    os.add_dll_directory(str(d))
    for d in dll_dirs
]

libraries = []

for name in [
    "cudart64_12.dll",
    "cublasLt64_12.dll",
    "cublas64_12.dll",
    "cudnn64_9.dll"
]:
    matches = list(root.rglob(name))

    if len(matches) != 1:
        raise RuntimeError(f"Invalid DLL lookup: {name}")

    libraries.append(ctypes.WinDLL(str(matches[0])))

    print(f"{name}: PASS")


from faster_whisper import WhisperModel


MODEL_PATH = (
    Path.home() /
    ".cache/huggingface/hub" /
    "models--mobiuslabsgmbh--faster-whisper-large-v3-turbo" /
    "snapshots/0a363e9161cbc7ed1431c9597a8ceaf0c4f78fcf"
)


class ASREngine:

    def __init__(self):

        start = time.perf_counter()

        self.model = WhisperModel(
            str(MODEL_PATH),
            device="cuda",
            device_index=0,
            compute_type="int8_float16",
            num_workers=1,
            local_files_only=True
        )

        print(
            f"Model loaded in "
            f"{time.perf_counter() - start:.3f}s",
            flush=True
        )

        assert self.model.model.device == "cuda"
        assert self.model.model.compute_type == "int8_float16"

    def transcribe(self, audio, language):

        start = time.perf_counter()

        segments, info = self.model.transcribe(
            audio,
            language=language,
            beam_size=5,
            temperature=0.0,
            vad_filter=True,
            condition_on_previous_text=False
        )

        segments = list(segments)

        elapsed = time.perf_counter() - start

        return {
            "text": " ".join(
                s.text.strip() for s in segments
            ),
            "language": info.language,
            "audio_duration_s": audio.size / SAMPLE_RATE,
            "inference_time_s": elapsed,
            "segment_count": len(segments)
        }


class RequestHandler(BaseHTTPRequestHandler):

    def setup(self):
        self.request.settimeout(20)
        super().setup()

    def send_json(self, status, payload):

        raw = json.dumps(
            payload,
            ensure_ascii=False
        ).encode("utf-8")

        self.send_response(status)
        self.send_header(
            "Content-Type",
            "application/json; charset=utf-8"
        )
        self.send_header("Content-Length", str(len(raw)))
        self.end_headers()
        self.wfile.write(raw)

    def do_GET(self):

        if self.path == "/health":

            self.send_json(200, {
                "status": "ready",
                "model": "large-v3-turbo",
                "device": "cuda",
                "compute_type": "int8_float16"
            })

        else:
            self.send_json(404, {"error": "Not found"})

    def do_POST(self):

        if self.path != "/transcribe":

            self.send_json(404, {"error": "Not found"})
            return

        language = self.headers.get("X-Language")

        if language not in ("pl", "en"):

            self.send_json(400, {
                "error": "Unsupported language"
            })
            return

        try:
            length = int(
                self.headers.get("Content-Length", "0")
            )
        except ValueError:
            self.send_json(400, {"error": "Invalid length"})
            return

        if (
            length <= 0 or
            length > MAX_BYTES or
            length % 4 != 0
        ):
            self.send_json(400, {
                "error": "Invalid audio size"
            })
            return

        try:

            raw = self.rfile.read(length)

            if len(raw) != length:
                self.send_json(400, {
                    "error": "Incomplete audio"
                })
                return

            audio = np.frombuffer(
                raw,
                dtype="<f4"
            ).copy()

            if (
                not np.isfinite(audio).all() or
                np.max(np.abs(audio)) > 1.0
            ):
                self.send_json(400, {
                    "error": "Invalid PCM samples"
                })
                return

            result = self.server.engine.transcribe(
                audio,
                language
            )

            self.send_json(200, result)

            print(
                f"ASR: {language} | "
                f"{result['audio_duration_s']:.3f}s audio | "
                f"{result['inference_time_s']:.3f}s inference",
                flush=True
            )

        except (BrokenPipeError, ConnectionResetError, TimeoutError):
            return

        except Exception as error:

            print(
                f"ASR ERROR: {type(error).__name__}: {error}",
                flush=True
            )

            self.send_json(500, {
                "error": "ASR inference failed"
            })


def main():

    print("=== SENSORFLOW GPU ASR SERVER ===")

    with HTTPServer(
        (HOST, PORT),
        RequestHandler
    ) as server:

        server.engine = ASREngine()

        print(f"Server: http://{HOST}:{PORT}")
        print("Model: large-v3-turbo")
        print("GPU: CUDA")
        print("Compute type: int8_float16")
        print("STATUS: GPU_ASR_READY", flush=True)

        try:
            server.serve_forever()
        except KeyboardInterrupt:
            print("\nServer stopped.")


if __name__ == "__main__":
    main()
