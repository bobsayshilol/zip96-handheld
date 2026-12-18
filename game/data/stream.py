#!/usr/bin/env python3
import subprocess, pathlib, os, multiprocessing, http.server, threading, shutil, wave, time, queue #, numpy
from PIL import Image

# LED sizes.
WIDTH = 12
HEIGHT = 8

# Config options.
TIME_PER_REQUEST = 1
FPS = 15

def squash_frame(path :Image):
    img = Image.open(path)

    # Split into LED sized chunks.
    w = img.width // WIDTH
    h = img.height // HEIGHT
    chunks = []
    for j in range(HEIGHT):
        for i in range(WIDTH):
            subimg = img.crop([
                i * w, j * h,
                (i + 1) * w, (j + 1) * h,
            ])

            # Save the average value of the chunk, RGB style.
            avg = [0, 0, 0]
            byts = subimg.tobytes()
            avg[0] = int(sum(byts[0::3]))
            avg[1] = int(sum(byts[1::3]))
            avg[2] = int(sum(byts[2::3]))
            chunks.append(avg)

    # Bitpack them.
    # BBGGGRRR
    packed = bytearray()
    s = (256 * w * h)
    for chunk in chunks:
        val = 0
        val +=  1 * (8 * chunk[0] // s)
        val +=  8 * (8 * chunk[1] // s)
        val += 64 * (4 * chunk[2] // s)
        packed.append(val)

    return packed

class Streamer:
    def __init__(self, url :str):
        # Dump everything into the same folder.
        # TODO: location of this script, not cwd!
        self._root = pathlib.Path.cwd() / "stream"
        shutil.rmtree(self._root)
        self._root.mkdir(exist_ok=True)
        os.chdir(self._root)

        # Stream the video.
        if True:
            self._proc_video = subprocess.Popen([
                "yt-dlp", url,
                "-o", "-",
            ], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
        else:
            # Playback a test file for now.
            self._proc_video = subprocess.Popen([
                "ffmpeg",
                "-hide_banner", "-nostats", "-loglevel", "error",
                "-re",
                "-i", "../test.mp4",
                "-c", "copy",
                "-f", "matroska",
                "-"
            ], stdout=subprocess.PIPE)

        # Split into chunks.
        self._proc_chunks = subprocess.Popen([
            "ffmpeg",
            "-y",
            "-hide_banner", "-nostats", "-loglevel", "error",
            "-i", "-",
            "-c", "copy",
            "-f", "segment",
            "-segment_time", str(TIME_PER_REQUEST),
            "-reset_timestamps", "1",
            "part_%06d.mp4",
        ], stdin=self._proc_video.stdout)

        # Kick off worker thread.
        self._data_queue :queue.Queue[bytearray] = queue.Queue()
        self._prep_flag = threading.Event()
        def loop():
            while not self._prep_flag.is_set():
                self.prep_next()
        self._prep_thread = threading.Thread(target=loop)
        self._prep_thread.start()

        # Wait for first frame.
        while self._data_queue.empty():
            time.sleep(TIME_PER_REQUEST)

    def finished(self):
        res = self._proc_video.poll()
        return res is not None

    def stop(self):
        self._prep_flag.set()
        self._prep_thread.join()
        self._proc_video.terminate()
        self._proc_chunks.terminate()

    def prep_next(self):
        # TODO: make faster somehow
        # Currently takes ~800ms @ 15fps, ~1100ms @ 30fps, on my machine

        # Nuke old data.
        for frame in self._root.glob("frame_*.png"): frame.unlink()
        for audio in self._root.glob("audio.wav"): audio.unlink()

        # Wait for chunks to be available.
        chunks = sorted(self._root.glob("part_*.mp4"))
        keep = 3 # currently written + 2 available chunks
        if len(chunks) >= keep:
            for chunk in chunks[:-keep]:
                chunk.unlink()
            chunks = chunks[-keep:]
        else:
            return

        start_time = time.time()

        # Grab last OK chunk.
        chunk = chunks[0]

        # Extract audio.
        audio = subprocess.Popen([
            "ffmpeg",
            "-y",
            "-hide_banner", "-nostats", "-loglevel", "error",
            "-i", chunk.name,
            "-vn", "audio.wav",
        ])

        # Split out frames.
        frames = subprocess.Popen([
            "ffmpeg",
            "-y",
            "-hide_banner", "-nostats", "-loglevel", "error",
            "-i", chunk.name,
            "-vf", f"fps={FPS}",
            "frame_%03d.png",
        ])

        # Wait for both to finished.
        audio.wait()
        frames.wait()

        # Remove it so that we don't resend it.
        chunk.unlink()

        # Convert audio.
        # TODO: just send raw for now
        #converter = subprocess.Popen([
        #    "../../out/build/zip96_2/tools/adpcm_encoder", "audio.wav" "audio.adpcm"
        #])
        reader = wave.open("audio.wav", "rb")
        assert reader.getsampwidth() == 2
        audio = reader.readframes(reader.getnframes())

        # Convert the frames.
        encoded_frames = []
        with multiprocessing.Pool() as pool:
            frames = sorted(self._root.glob("frame_*.png"))
            if len(frames) != FPS * TIME_PER_REQUEST:
                print(f"Unexpected: {len(frames)} vs {FPS * TIME_PER_REQUEST}")
                assert False
            encoded_frames = pool.map(squash_frame, frames)
        frame_data = bytearray()
        for frame in encoded_frames:
            frame_data += frame

        #converter.wait()

        # Log tracking.
        delta = time.time() - start_time
        print(f"Chunk took {delta}s to process {TIME_PER_REQUEST}s @ {FPS}fps")
        if delta > TIME_PER_REQUEST: print("^ couldn't keep up")

        # Pack the data into the next message.
        # TODO: send audio
        audio = bytes()
        # TODO: send sizes
        message = bytearray(f"ok:", "ascii") + audio + bytes(":", "ascii") + frame_data
        message = frame_data
        self._data_queue.put(message)

    def take_latest(self):
        if self._data_queue.empty(): return None
        else: return self._data_queue.get(False)


class ServerHandler(http.server.BaseHTTPRequestHandler):
    _streamer :Streamer
    def do_GET(self):
        if self.path == '/next':
            data = self._streamer.take_latest()
            if data is None:
                self.send_error(http.HTTPStatus.SERVICE_UNAVAILABLE)
            else:
                self.send_response(http.HTTPStatus.OK)
                self.end_headers()
                self.wfile.write(data)
        else:
            self.send_error(http.HTTPStatus.NOT_FOUND)


if __name__ == "__main__":
    # TODO: argparse

    VIDEO_URL = "TODO"
    streamer = Streamer(VIDEO_URL)

    addr = ('', 8000)
    server = http.server.HTTPServer(addr, ServerHandler)
    server.timeout = TIME_PER_REQUEST / 10

    # Store to the global metadata.
    ServerHandler._streamer = streamer

    # Enter main loop.
    try:
        while not streamer.finished():
            server.handle_request()
    finally:
        streamer.stop()
