from pathlib import Path
import tempfile
import sys
import json

root = Path(__file__).parent / "Legacy/PerfDoctor"
json.loads((root / "PerfDoctor.uplugin").read_text())
scripts = root / "Content/Python"
for script in scripts.glob("*.py"):
    compile(script.read_bytes(), str(script), "exec")
sys.path.insert(0, str(scripts))
from mm_perf_report import report

with tempfile.TemporaryDirectory() as tmp:
    folder = Path(tmp)
    path = folder / "test&1.csv"

    def run(data):
        path.write_text(data)
        return report(path, 50, folder).read_text(encoding="utf-8")

    page = run("FrameTime\n20,0\n40,30\nnan,5\nFrameTime,GPUTime\n[Platform],Win64")
    assert "1 / 2" in page and "GPU · 1" in page and "test&amp;1" in page
    assert "40.00" in page and "1 lignes" in page
    assert "Within budget" in run("FrameTime\n20")
    assert "Check waits" in run("FrameTime,GPUTime\n30,0")
    frozen = run("FrameTime,GameThreadTime\n" + "30,2008.3\n" * 600)
    assert "Frozen out-of-range" in frozen and "Blueprint" not in frozen
    for key, word in [("GameThreadTime","Blueprint"), ("RenderThreadTime","draw calls"), ("RHIThreadTime","RHI submissions")]:
        assert word in run("FrameTime," + key + "\n33,25")
    for data in ("", "FrameTime\n0\ninf", "Other\n10"):
        try:
            run(data)
        except ValueError:
            continue
        raise AssertionError(data)
print("OK", sys.executable)
