#!/usr/bin/env python3
import subprocess, pathlib, os, multiprocessing
from PIL import Image

# LED sizes.
WIDTH = 12
HEIGHT = 8

def download():
    # Dump everything into the same folder.
    root = pathlib.Path.cwd() / "apple"
    root.mkdir(exist_ok=True)
    os.chdir(root)

    # Download video.
    #"""
    subprocess.check_call([
        "yt-dlp", "https://www.youtube.com/watch?v=FtutLA63Cp8", "-o", "apple.webm",
    ])

    # Extract audio.
    subprocess.check_call([
        "ffmpeg", "-i", "apple.webm", "-vn", "apple.opus",
    ])

    # Split out frames.
    subprocess.check_call([
        "ffmpeg", "-i", "apple.webm", "frame_%06d.png",
    ])
    #"""

    return root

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

            # Save the average value of the chunk.
            b = subimg.tobytes()
            avg = sum(b) / len(b)
            chunks.append(avg)

    """ debug
            if avg >= 196: print("#", end=' ')
            elif avg >= 128: print("x", end=' ')
            elif avg >= 64: print(".", end=' ')
            else: print(" ", end=' ')
        print("")
    #"""

    return chunks

def emit_frames(encoded :list[list[float]]):
    # Write the header.
    with open("apple_data.h", "w") as f:
        f.write("#include <cstdint>\n")
        f.write("namespace apple_data {\n")
        f.write("struct EncodedFrame { uint32_t data[6]; };\n")
        f.write("extern const EncodedFrame frame_data[];\n")
        f.write(f"constexpr uint32_t num_frames = {len(encoded)};\n")
        f.write("} // namespace apple_data\n")

    def encode(frame :list[float]):
        # Encode each LED as 2 bits in a uint32_t (32 bits) -> 16 LEDs per uint32_t.
        assert len(frame) == 16
        val = 0
        for i in range(len(frame)):
            if   frame[i] > 195: val += 3 * 4**i
            elif frame[i] > 127: val += 2 * 4**i
            elif frame[i] >  63: val += 1 * 4**i
            #elif frame[i] >  0: val += 0 * 4**i
        return val

    # Write the data.
    with open("apple_data.cxx", "w") as f:
        f.write("#include \"apple_data.h\"\n")
        f.write("namespace apple_data {\n")
        f.write("const EncodedFrame frame_data[] = {\n")
        for frame in encoded:
            assert len(frame) == WIDTH * HEIGHT
            f.write("{")
            for i in range(0, 96, 16):
                e = encode(frame[i:i+16])
                f.write(f"{e}, ")
            f.write("},\n")
        f.write("};\n")
        f.write("} // namespace apple_data\n")

if __name__ == "__main__":
    root = download()

    # Go through each frame and squash it.
    encoded_frames = []
    with multiprocessing.Pool() as pool:
        files = sorted(root.glob("frame_*.png"))
        encoded_frames = pool.map(squash_frame, files)

    # Emit the frames.
    emit_frames(encoded_frames)
