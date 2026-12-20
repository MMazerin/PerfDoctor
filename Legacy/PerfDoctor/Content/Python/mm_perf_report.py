import csv
import html
import math
from datetime import datetime
from pathlib import Path
from statistics import median, mean

CHANNELS = {
    "FrameTime": ("Image / Frame", ""),
    "GameThreadTime": ("Jeu / Game", "Examiner les ticks Blueprint dans Insights. / Inspect Blueprint ticks in Insights."),
    "RenderThreadTime": ("Rendu / Render", "Comparer les appels de dessin avec stat scenerendering. / Compare draw calls with stat scenerendering."),
    "GPUTime": ("GPU", "Isoler ombres et post-traitement avec ProfileGPU. / Isolate shadows and post-processing with ProfileGPU."),
    "RHIThreadTime": ("RHI", "Comparer les soumissions et attentes RHI dans Insights. / Compare RHI submissions and waits in Insights.")
}


def number(value):
    try:
        n = float(value)
        return n if math.isfinite(n) and n > 0 else None
    except ValueError:
        return None


def read(path):
    rows, skipped = [], 0
    with path.open(encoding="utf-8-sig", errors="replace", newline="") as stream:
        reader = csv.reader(stream)
        header = None
        for line in reader:
            if "FrameTime" in line:
                header = line
        if not header:
            raise ValueError("FrameTime absent / Missing FrameTime")
        indices = {k: header.index(k) for k in CHANNELS if k in header}
        stream.seek(0)
        for line in csv.reader(stream):
            if not line or "FrameTime" in line or line[0].startswith("["):
                continue
            row = {k: number(line[i]) for k, i in indices.items() if i < len(line)}
            if row.get("FrameTime"):
                rows.append(row)
            else:
                skipped += 1
    if not rows:
        raise ValueError("Aucune image valide / No valid frames")
    return rows, skipped


def report(path, fps, folder):
    if not math.isfinite(fps) or not 1 <= fps <= 1000:
        raise ValueError("Cadence invalide / Invalid frame rate")
    rows, skipped = read(path)
    budget = 1000 / fps
    frames = [r["FrameTime"] for r in rows]
    slow = [r for r in rows if r["FrameTime"] > budget]
    table, hints, warnings = "", [], []
    for key, (label, hint) in CHANNELS.items():
        values = sorted(r[key] for r in rows if r.get(key))
        if (key != "FrameTime" and len(values) >= 30 and
                values[0] == values[-1] and values[0] > max(frames)):
            warnings.append(f"{label} · {values[0]:.3f} ms")
            values = []
        hits = sum((r.get(key) or 0) > budget for r in slow)
        if not values:
            hits = 0
        if hits and hint:
            hints.append((hits, label, hint))
        stats = ["—"] * 3
        if values:
            stats = [f"{v:.2f}" for v in (median(values), values[math.ceil(.95*len(values))-1], values[-1])]
        cells = [label, str(len(values)), *stats, str(hits)]
        table += "<tr>" + "".join(f"<td>{x}</td>" for x in cells) + "</tr>"
    advice = "".join(f"<li><b>{label} · {hits}</b> {hint}</li>" for hits, label, hint in sorted(hints, reverse=True))
    if not advice:
        advice = ("Vérifier attentes, streaming, genlock et E/S vidéo. / Check waits, streaming, genlock and video I/O."
                  if slow else "Budget tenu sur cet échantillon. / Within budget for this sample.")
    peak = frames.index(max(frames))
    warning = ("<p>Compteur figé hors plage exclu / Frozen out-of-range counter excluded · "
               + ", ".join(warnings) + "</p>") if warnings else ""
    scale = 136 / max(budget*1.25, max(frames))
    step = max(1, math.ceil(len(frames)/1000))
    points = " ".join(f"{1000*i/len(frames):.1f},{144-scale*max(frames[i:i+step]):.1f}"
                      for i in range(0, len(frames), step))
    y = 144-budget*scale
    folder.mkdir(parents=True, exist_ok=True)
    target = folder / f"PerfDoctor-{datetime.now():%Y%m%d-%H%M%S-%f}.html"
    target.write_text(f"""<!doctype html><meta charset="utf-8"><title>mm. PerfDoctor</title>
<style>body{{background:#101820;color:#ecf4fa;font:17px/1.6 system-ui;max-width:980px;margin:4% auto;padding:20px}}
b,h1{{color:#56e6c6}}strong{{color:#ffb561}}svg,table{{background:#192733;width:100%;border-radius:10px}}
td,th{{text-align:right;padding:8px;border-bottom:1px solid #354755}}td:first-child,th:first-child{{text-align:left}}</style>
<h1>mm. PerfDoctor</h1>{html.escape(path.name)} · {fps} fps · <strong>Budget {budget:.3f} ms</strong>
<h2>{1000/mean(frames):.2f} fps · {len(slow)} / {len(rows)} hors budget / over budget ({len(slow)/len(rows):.1%})</h2>
<svg viewBox="0 0 1000 150"><polyline points="{points}" stroke="#56e6c6" stroke-width="2" fill="none"/>
<path d="M0 {y}h1000" stroke="#ffb561" stroke-dasharray="6 4"/></svg>
Pic / Peak #{peak+1} · ≈ {sum(frames[:peak])/1000:.2f} s · {skipped} lignes ignorées / skipped rows
<table><tr><th>Mesure / Metric</th><th>N</th><th>Médiane / Median (ms)</th><th>P95</th><th>Max</th><th>Coïncidences / Hits</th></tr>{table}</table>
{warning}<h2>Pistes à vérifier / Checks</h2><ul>{advice}</ul>
<p>Coïncidences de dépassement, causalité à confirmer. Les temps se chevauchent. Tiret = mesure indisponible.
Hors antenne, répéter le trajet à résolution identique en changeant un seul paramètre puis le restaurer.</p>
<p>Simultaneous overruns require causal verification. Timings overlap. A dash means unavailable.
Off air, repeat the same path at the same resolution, change one setting and restore it.</p>""", encoding="utf-8")
    return target
