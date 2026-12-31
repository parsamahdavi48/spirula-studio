"""Compare two Spirula executables on model switches, using only generated inputs."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import time
from math import cos, sin, pi

def inputs(root):
    sources = []
    shots = []
    for i in range(5):
        model = root / f"model-{i}.ply"
        colour = [(25, 165, 255), (253, 165, 37), (11, 202, 156), (175, 128, 245), (230, 85, 90)][i]
        with model.open("w", encoding="ascii") as f:
            n = 160
            print("ply\nformat ascii 1.0\nelement vertex", n * 20, file=f)
            print("property float x\nproperty float y\nproperty float z", file=f)
            print("property uchar red\nproperty uchar green\nproperty uchar blue\nend_header", file=f)
            for j in range(n * 20):
                a = 2 * pi * j / n
                r = 0.54 + 0.17 * cos((3 + i) * a) + (j // n) * 0.007
                print(r * cos(a), r * sin(a), 0.08 * sin(3 * a), *colour, file=f)
        sources.append(dict(path=str(model), id=i+1, style=dict(point_px=8)))
        shots.append(dict(start=i, source=i, source_id=i+1, duration=0.5,
                          transition=["cut", "crossfade", "cut", "wipe", "ripple"][i]))
    project = root / "switch.json"
    keys = [dict(time=t, position=[0, 0, -2], rotation=[1, 0, 0, 0],
                 look_at=[0, 0, 0], lens=dict(focal=0.60)) for t in [0, 5]]
    project.write_text(json.dumps(dict(format="spirula-render", version=2, end=5,
                                      sources=sources, shots=shots, keyframes=keys)))
    return project

def render(binary, project, out):
    start = time.perf_counter()
    subprocess.run([binary, "render", project, "-o", out, "--kind", "frames",
                    "--fps", "4", "--size", "480x270"], check=True)
    frames = sorted(out.glob("*.png"))
    print(len(frames), "frames in", round(time.perf_counter() - start, 3), "seconds")
    return [frame.read_bytes() for frame in frames]

if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        project = inputs(root)
        before = render(sys.argv[1], project, root / "before")
        after = render(sys.argv[2], project, root / "after")
        assert len(before) >= 20 and len(set(before)) >= 5 and before == after
        print("All PNGs match")
