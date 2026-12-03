"""Makes this example's movie from scratch: a moving gradient in the project's fade colours and three sliding tiles, nothing taken from
anywhere. VP9 in WebM at 1920x1080 and 29.97 frames a second, the shape the game's own movies have. Needs ffmpeg (with libvpx) on PATH.

    python make_movie.py [out.webm]      (default: assets/movie_asset/ounce/MV02.webm beside this file)

It runs ffmpeg on two threads at a low priority and takes about a minute. MIT."""
import os
import pathlib
import subprocess
import sys

HERE = pathlib.Path(__file__).resolve().parent
SECONDS = 6


def main():
    out = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else HERE / 'assets' / 'movie_asset' / 'ounce' / 'MV02.webm'
    out.parent.mkdir(parents=True, exist_ok=True)
    src = (f'gradients=s=1920x1080:r=30000/1001:d={SECONDS}:n=3:c0=0xFF3D8E:c1=0xD23CF0:c2=0x8A3FFC:'
           'x0=0:y0=0:x1=1920:y1=1080:speed=0.012:type=linear')
    tiles = []
    for i, (w, colour) in enumerate([(220, 'white@0.85'), (160, '0xFBF6FD@0.9'), (110, '0xEAE2F2@0.95')]):
        x = f"'(iw-{w})/2+({420 - 200 * i})*sin(t*{0.9 + 0.35 * i:.2f}+{i})'"
        y = f"'(ih-{w})/2+({260 - 60 * i})*cos(t*{0.7 + 0.25 * i:.2f}+{2 * i})'"
        tiles.append(f'drawbox=x={x}:y={y}:w={w}:h={w}:color={colour}:t=fill')
    vf = ','.join(tiles + ['fade=t=in:st=0:d=0.8', f'fade=t=out:st={SECONDS - 0.8}:d=0.8', 'format=yuv420p'])
    cmd = ['ffmpeg', '-hide_banner', '-loglevel', 'error', '-y', '-f', 'lavfi', '-i', src, '-vf', vf, '-c:v', 'libvpx-vp9', '-b:v', '0', '-crf', '40',
           '-deadline', 'good', '-cpu-used', '5', '-row-mt', '1', '-threads', '2', '-an', '-metadata', 'title=Modtopia example movie', str(out)]
    kw = {'creationflags': 0x00004000} if os.name == 'nt' else {'preexec_fn': lambda: os.nice(15)}   # below normal priority
    subprocess.run(cmd, check=True, **kw)
    print(f'{out}: {out.stat().st_size} bytes')


if __name__ == '__main__':
    main()
