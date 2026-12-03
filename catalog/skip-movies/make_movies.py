"""Makes this mod's two movies from scratch: one second of black, VP9 in WebM at 1920x1080 and 29.97 frames a second (the shape the game's
own movies have), as assets/movie_asset/ounce/MV01.webm and MV02.webm. Needs ffmpeg (with libvpx) on PATH. MIT."""
import pathlib
import subprocess

HERE = pathlib.Path(__file__).resolve().parent


def main():
    out = HERE / 'assets' / 'movie_asset' / 'ounce'
    out.mkdir(parents=True, exist_ok=True)
    for name in ('MV01.webm', 'MV02.webm'):
        subprocess.run(['ffmpeg', '-hide_banner', '-loglevel', 'error', '-y', '-f', 'lavfi', '-i', 'color=c=black:s=1920x1080:r=30000/1001:d=1',
                        '-c:v', 'libvpx-vp9', '-b:v', '0', '-crf', '50', '-deadline', 'good', '-cpu-used', '5', '-threads', '2', '-an',
                        '-pix_fmt', 'yuv420p', '-metadata', 'title=Modtopia Skip Movies', str(out / name)], check=True)
        print(out / name, (out / name).stat().st_size, 'bytes')


if __name__ == '__main__':
    main()
