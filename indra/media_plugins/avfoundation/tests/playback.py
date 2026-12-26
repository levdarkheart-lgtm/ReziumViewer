"""Loopback test for the actual macOS media helper. Requires llsd and a fixture encoder."""
import contextlib
import ctypes
import http.server
import mmap
import os
from pathlib import Path
import re
import socket
import struct
import subprocess
import sys
import tempfile
import threading
import time
import uuid
import xml.etree.ElementTree as ET

import llsd


@contextlib.contextmanager
def segment(size):
    # The child unlinks the POSIX name as soon as it has attached.
    lib = ctypes.CDLL(None, use_errno=True)
    lib.shm_open.argtypes = [ctypes.c_char_p, ctypes.c_int]
    name = "/LL" + uuid.uuid4().hex[:20]
    fd = lib.shm_open(name.encode(), os.O_CREAT | os.O_EXCL | os.O_RDWR, 0o600)
    if fd < 0:
        raise OSError(ctypes.get_errno(), "shm_open")
    try:
        os.ftruncate(fd, size)
        with mmap.mmap(fd, size) as memory:
            yield name, memory
    finally:
        os.close(fd)
        lib.shm_unlink(name.encode())


@contextlib.contextmanager
def serve(files, types=None):
    class Handler(http.server.BaseHTTPRequestHandler):
        def do_GET(self):
            data = files.get(self.path)
            if data is None:
                self.send_error(404)
                return
            start, end = 0, len(data) - 1
            byte_range = re.fullmatch(r"bytes=(\d+)-(\d*)", self.headers.get("Range", ""))
            if byte_range:
                start = int(byte_range[1])
                end = min(end, int(byte_range[2] or end))
                if start > end:
                    self.send_error(416)
                    return
            self.send_response(206 if byte_range else 200)
            self.send_header("Accept-Ranges", "bytes")
            self.send_header("Content-Type", (types or {}).get(self.path, "video/mp4"))
            if byte_range:
                self.send_header("Content-Range", f"bytes {start}-{end}/{len(data)}")
            self.send_header("Content-Length", str(end - start + 1))
            self.end_headers()
            if self.command == "GET":
                try:
                    self.wfile.write(data[start:end + 1])
                except (ConnectionResetError, BrokenPipeError):
                    pass

        do_HEAD = do_GET

        def log_message(self, *args):
            pass

    with http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server:
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        try:
            yield f"http://127.0.0.1:{server.server_port}"
        finally:
            server.shutdown()
            thread.join(2)


class Host:
    def __init__(self, stream):
        self.stream = stream

    def send(self, group, event, **params):
        body = llsd.format_binary(dict(name=event, **{"class": group}, params=params)).split(b"\n", 1)[1]
        self.stream.sendall(struct.pack("!I", len(body)) + body)

    def read(self, size, deadline):
        buf = bytearray()
        while len(buf) < size:
            self.stream.settimeout(max(0.001, deadline - time.monotonic()))
            part = self.stream.recv(size - len(buf))
            if not part:
                raise EOFError("helper exited")
            buf.extend(part)
        return bytes(buf)

    def wait(self, name, match=lambda params: True, timeout=6):
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            length, = struct.unpack("!I", self.read(4, deadline))
            assert 0 < length < 1048576
            msg = llsd.parse_binary_nohdr(self.read(length, deadline))
            if msg["name"] == name and match(msg["params"]):
                return msg["params"]
            if msg["name"] == "playback_failed" and name != "playback_failed":
                raise AssertionError("unexpected playback failure")
        raise TimeoutError(name)

    def size(self, name, width, height):
        self.send("media", "size_change", name=name, width=width, height=height,
                  texture_width=width, texture_height=height)

    def attach(self, name, size, width, height):
        self.send("internal", "shm_add", name=name, size=size)
        self.wait("shm_add_response")
        self.size(name, width, height)
        self.wait("size_change_response")

    def frame(self, epoch):
        frame = self.wait("updated", lambda p: "left" in p)
        assert frame["video_epoch"] == hex(epoch), frame
        return frame

    def ack(self, frame):
        self.send("media", "frame_consumed", token=frame["token"])


@contextlib.contextmanager
def launch(binary):
    with socket.socket() as listener:
        listener.bind(("127.0.0.1", 0))
        listener.listen()
        listener.settimeout(8)
        process = subprocess.Popen([binary, str(listener.getsockname()[1])])
        try:
            with listener.accept()[0] as stream:
                host = Host(stream)
                host.wait("hello")
                host.send("internal", "load_plugin", file=binary.name, dir=str(binary.parent))
                host.wait("load_plugin_response")
                host.send("internal", "sleep_time", time=0.01)
                host.send("media", "init")
                assert host.wait("texture_params")["depth"] == 4
                host.send("media_time", "set_volume", volume=0.)
                yield host
                host.send("internal", "shutdown_plugin")
                assert process.wait(timeout=6) == 0
        finally:
            if process.poll() is None:
                process.kill()
                process.wait()


def fixture(folder, encoder):
    # A moving white bar encodes the exact frame number. Red above blue
    # catches channel order and row flips. Neither app nor fixture needs audio output.
    path = folder / "test.mp4"

    def picture(index):
        row = bytearray(320 * 3)
        column = 8 + 4 * index
        row[3 * column:3 * (column + 8)] = b"\xff" * 24
        return (b"\xff\0\0" * (320 * 48) + bytes(row) * 96 + b"\0\0\xff" * (320 * 48))

    subprocess.run([encoder, "-v", "error", "-f", "rawvideo", "-pixel_format", "rgb24",
                    "-video_size", "320x192", "-framerate", "24", "-i", "-",
                    "-f", "lavfi", "-i", "anullsrc=r=44100:cl=stereo:d=3",
                    "-c:v", "libx264", "-pix_fmt", "yuv420p", "-g", "24", "-c:a", "aac",
                    "-movflags", "+faststart", str(path)], check=True, timeout=15,
                   input=b"".join(map(picture, range(72))))
    return path.read_bytes()


def verify_image(pixels, frame):
    width, height = frame["right"], frame["bottom"]
    surface = pixels[:width * height * 4]
    assert surface[0] >= 240 and surface[2] <= 12, "bottom should be blue"
    assert surface[-2] >= 240 and surface[-4] <= 12, "top should be red"
    start = (height // 2) * width * 4
    row = surface[start:start + width * 4:4]
    white = [x for x, intensity in enumerate(row) if intensity > 180]
    assert white
    index = round((white[0] * 320 / width - 8) / 4)
    assert 0 <= index < 72
    # Compare against the actual player clock, including after seek. Network
    # preroll is not part of the content timeline.
    assert abs(index - frame["current_time"] * 24) <= 1.1, (index, frame)
    return index


def exercise(binary, url):
    size = 320 * 192 * 4
    with segment(size) as (name, pixels), launch(binary) as h:
        h.attach(name, size, 320, 192)
        h.send("media", "load_uri", uri=url+"/test.mp4", video_epoch=hex(2))
        h.send("media_time", "start")
        first = h.frame(2)
        assert abs(first["duration"] - 3) < 0.1
        assert verify_image(pixels, first) < 5
        snapshot = pixels[:]
        time.sleep(0.25)
        assert pixels[:] == snapshot
        h.ack(first)
        second = h.frame(2)
        assert verify_image(pixels, second) > verify_image(snapshot, first)
        snapshot = pixels[:]
        h.ack(first)  # a late duplicate must not release a newer frame
        time.sleep(0.2)
        assert pixels[:] == snapshot
        print("PASS orientation, BGRA, duration, producer backpressure and duplicate acknowledgment")
        h.send("media_time", "pause")
        h.wait("media_status", lambda p: p["status"] == "paused")
        h.send("media_time", "seek", time=1.5, video_epoch=hex(3))
        h.ack(second)
        paused = h.frame(3)
        assert abs(verify_image(pixels, paused) - 36) <= 1
        h.ack(paused)
        h.size(name, 137, 83)
        h.wait("size_change_response")
        resized = h.frame(3)
        assert (resized["right"], resized["bottom"]) == (137, 83)
        assert abs(verify_image(pixels, resized) - 36) <= 1
        h.ack(resized)
        print("PASS paused seek and odd-size resize")
        h.send("media_time", "set_loop", loop=True)
        h.send("media_time", "seek", time=2.7, video_epoch=hex(4))
        h.send("media_time", "start")
        indices = []
        for _ in range(20):
            frame = h.frame(4)
            indices.append(verify_image(pixels, frame))
            if indices[-1] < 6:
                break
            h.ack(frame)
        assert indices[0] >= 63 and indices[-1] < 6, indices
        print("PASS resumed seek, end and loop", indices)
        snapshot = pixels[:]
        h.send("media", "set_priority", priority="hidden")
        h.ack(frame)
        time.sleep(0.2)
        assert pixels[:] == snapshot
        h.send("media", "set_priority", priority="normal")
        visible = h.frame(4)
        assert verify_image(pixels, visible) > indices[-1]
        h.send("media_time", "stop", video_epoch=hex(5))
        h.wait("media_status", lambda p: p["status"] == "done")
        h.ack(visible)
        h.send("media_time", "start")
        restarted = h.frame(5)
        assert verify_image(pixels, restarted) < 5
        print("PASS visibility, stop and restart")

        # Keep a held frame intact even when another item is rejected.
        snapshot = pixels[:]
        for epoch, (uri, unsupported) in enumerate([(url+"/invalid.mp4", True),
                                                   ("rtsp://127.0.0.1/test", True),
                                                   (url+"/missing.mp4", False)], 6):
            h.send("media", "load_uri", uri=uri, video_epoch=hex(epoch))
            rejected = h.wait("playback_failed")
            assert rejected["video_epoch"] == hex(epoch)
            assert rejected["unsupported"] is unsupported, rejected
            assert pixels[:] == snapshot
        h.send("media", "load_uri", uri=url+"/", video_epoch=hex(9))
        h.send("media_time", "start")
        progress = h.wait("updated", lambda p: p.get("video_epoch") == hex(9) and p["current_time"] > 0.05)
        assert "left" not in progress and pixels[:] == snapshot
        print("PASS extensionless HTTP MP3 playback with no video writes")
        h.send("media", "load_uri", uri=url+"/invalid.mp4", video_epoch=hex(10))
        h.send("media", "load_uri", uri=url+"/test.mp4", video_epoch=hex(11))
        h.ack(restarted)
        last = h.frame(11)
        verify_image(pixels, last)
        print("PASS unsupported format/protocol, missing URL, replacement and cancellation")
        h.send("media", "set_priority", priority="hidden")
        snapshot = pixels[:]
        h.send("media", "load_uri", uri=url+"/test.mp4", video_epoch=hex(12))
        h.ack(last)
        h.wait("updated", lambda p: p.get("video_epoch") == hex(12) and "left" not in p)
        assert pixels[:] == snapshot
        h.send("media", "set_priority", priority="normal")
        verify_image(pixels, h.frame(12))
        print("PASS hidden startup without writing pixels")

        h.send("internal", "shm_remove", name=name)
        h.wait("shm_remove_response")
        snapshot = pixels[:]
        time.sleep(0.15)
        assert pixels[:] == snapshot
        h.size(name, 320, 192)
        assert h.wait("playback_failed")["video_epoch"] == hex(12)
    print("PASS removal while leased, invalid segment and clean shutdown")


def check_routes(binary):
    ui = binary.parents[3] / "skins/default/xui/en"
    routes = ET.parse(ui / "mime_types_mac.xml").getroot()
    for entry in routes.findall("mimetype"):
        if entry.findtext("impl", "").strip() == "media_plugin_avfoundation":
            assert entry.findtext("label", "").strip(), entry.get("name")
    assert routes.findtext("defaultimpl").strip() == "media_plugin_cef"
    assert routes.findtext("mimetype[@name='text/html']/impl").strip() == "media_plugin_cef"
    for mime in ["audio/mpeg", "video/mp4", "video/x-ms-wmv", "application/vnd.apple.mpegurl"]:
        assert routes.findtext(f"mimetype[@name='{mime}']/impl").strip() == "media_plugin_avfoundation"
    assert routes.findtext("scheme[@name='rtsp']/impl").strip() == "media_plugin_avfoundation"
    notifications = ET.parse(ui / "notifications.xml").getroot()
    for notice in ["NativeMediaUnsupported", "NativeMediaUnavailable"]:
        assert notifications.find(f"notification[@name='{notice}']") is not None
    print("PASS packaged web, native, RTSP and playback failure routes")


if __name__ == "__main__":
    binary = Path(sys.argv[1]).resolve()
    check_routes(binary)
    encoder = sys.argv[3] if len(sys.argv) > 3 else "ffmpeg"
    with tempfile.TemporaryDirectory() as temp:
        audio = subprocess.check_output([encoder, "-v", "error", "-f", "lavfi", "-i",
                                         "anullsrc=r=44100:cl=stereo:d=4", "-f", "mp3", "-"], timeout=15)
        files = {"/test.mp4": fixture(Path(temp), encoder), "/invalid.mp4": b"invalid video", "/": audio}
        with serve(files, {"/": "audio/mpeg"}) as base:
            exercise(binary, base)
            if len(sys.argv) >= 3:
                subprocess.run([sys.argv[2], str(binary), base], check=True, timeout=38)
