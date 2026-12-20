import datetime
import json
import os
import shutil
import subprocess
import sys

import matplotlib
if "--show" not in sys.argv:
    matplotlib.use("Agg")
import matplotlib.pyplot as plt
import matplotlib.colors as mcolors
from matplotlib.patches import Patch, Rectangle
import numpy as np


def compile_and_run(src_name, exe_base):
    gcc = shutil.which("gcc")
    if not gcc:
        raise RuntimeError("gcc not found in PATH. Check MSYS2/MinGW installation.")
    exe_name = f"{exe_base}.exe" if os.name == "nt" else exe_base
    exe_path = os.path.abspath(exe_name)
    subprocess.run([gcc, "-Wall", "-Wextra", "-std=c11", src_name, "-o", exe_path], check=True)
    proc = subprocess.run([exe_path, "--json"], capture_output=True, text=True, check=True, encoding="utf-8")
    data = json.loads(proc.stdout)
    with open(src_name, "r", encoding="utf-8") as f:
        data["source"] = f.read()
    return data


def get_unexpanded_cells(data):
    deq = {(item[0], item[1]) for item in data["order"]}
    rows, cols = data["rows"], data["cols"]
    res = []
    for r in range(rows):
        for c in range(cols):
            if data["dist"][r][c] != -1 and (r, c) not in deq:
                res.append([r, c, data["dist"][r][c]])
    return res


def draw_grid_panel(ax, data, title, mode="bfs", show_numbers=False, align_crop=False):
    maze = np.array(data["maze"])
    dist = np.array(data["dist"])
    sr, sc = data["start"]
    er, ec = data["end"]
    path = list(data["path"])
    unexp = {(r, c) for r, c, _ in get_unexpanded_cells(data)}

    if align_crop and data.get("hasBorder"):
        maze = maze[1:-1, 1:-1]
        dist = dist[1:-1, 1:-1]
        sr, sc = sr - 1, sc - 1
        er, ec = er - 1, ec - 1
        path = [[r - 1, c - 1] for r, c in path]
        unexp = {(r - 1, c - 1) for r, c in unexp}

    rows, cols = maze.shape
    max_d = max(1, int(dist[dist >= 0].max())) if np.any(dist >= 0) else 1

    if mode == "maze":
        img = np.ones((rows, cols, 3), dtype=float)
        for r in range(rows):
            for c in range(cols):
                img[r, c] = mcolors.to_rgb("#1e293b" if maze[r, c] == 1 else "#f8fafc")
        ax.imshow(img, interpolation="nearest")
    else:
        cmap = plt.get_cmap("YlGnBu" if mode == "floodfill" else "PuBu")
        norm = mcolors.Normalize(vmin=0, vmax=max_d * 1.12)
        img = np.ones((rows, cols, 3), dtype=float)
        for r in range(rows):
            for c in range(cols):
                if maze[r, c] == 1:
                    img[r, c] = mcolors.to_rgb("#1e293b")
                elif dist[r, c] == -1:
                    img[r, c] = mcolors.to_rgb("#e2e8f0")
                elif (r, c) in unexp:
                    img[r, c] = mcolors.to_rgb("#f59e0b")
                else:
                    img[r, c] = cmap(norm(dist[r, c]))[:3]
        ax.imshow(img, interpolation="nearest")

    ax.set_xticks(np.arange(cols))
    ax.set_yticks(np.arange(rows))
    ax.set_xticks(np.arange(-0.5, cols, 1), minor=True)
    ax.set_yticks(np.arange(-0.5, rows, 1), minor=True)
    ax.grid(which="minor", color="#cbd5e1", linestyle="-", linewidth=0.7)
    ax.tick_params(which="minor", bottom=False, left=False)
    ax.tick_params(axis="both", labelsize=7.5, colors="#334155")

    if mode != "maze" and path:
        px = [p[1] for p in path]
        py = [p[0] for p in path]
        line_color = "#ef4444" if mode == "bfs" else "#f97316"
        if show_numbers:
            ax.plot(px, py, color=line_color, linewidth=6.2, solid_capstyle="round", solid_joinstyle="round", alpha=0.45, zorder=3)
        else:
            ax.plot(px, py, color=line_color, linewidth=2.8, solid_capstyle="round", solid_joinstyle="round", alpha=0.95, zorder=4)

    if mode != "maze" and show_numbers:
        fs = 6.2 if cols >= 15 else 7.2
        path_set = {(p[0], p[1]) for p in path}
        for r in range(rows):
            for c in range(cols):
                if maze[r, c] == 0 and dist[r, c] != -1:
                    val = dist[r, c]
                    if (r, c) in path_set:
                        txt_color = "#0f172a"
                    elif (r, c) in unexp:
                        txt_color = "#0f172a"
                    else:
                        txt_color = "#ffffff" if (val / max_d) > 0.58 else "#0f172a"
                    ax.text(c, r, str(val), ha="center", va="center", fontsize=fs, fontweight="bold", color=txt_color, zorder=5)

    for r, c in unexp:
        if mode != "maze":
            ax.add_patch(Rectangle((c - 0.5, r - 0.5), 1, 1, fill=False, edgecolor="#b45309", linewidth=1.8, zorder=5))

    ax.add_patch(Rectangle((sc - 0.45, sr - 0.45), 0.9, 0.9, facecolor="#10b981", edgecolor="#065f46", linewidth=1.2, zorder=6))
    ax.add_patch(Rectangle((ec - 0.45, er - 0.45), 0.9, 0.9, facecolor="#dc2626", edgecolor="#7f1d1d", linewidth=1.2, zorder=6))
    ax.text(sc, sr, "S", ha="center", va="center", fontsize=8.5, fontweight="bold", color="#ffffff", zorder=7)
    ax.text(ec, er, "E", ha="center", va="center", fontsize=8.5, fontweight="bold", color="#ffffff", zorder=7)
    ax.set_title(title, fontsize=10.5, fontweight="bold", color="#0f172a", pad=10)


def save_bfs_chart(bfs, out_path="bfs_result.png"):
    fig, axes = plt.subplots(1, 2, figsize=(12.2, 5.9), facecolor="#ffffff")
    unexp = get_unexpanded_cells(bfs)
    unexp_label = ", ".join(f"({r},{c})" for r, c, _ in unexp) if unexp else "None"
    draw_grid_panel(
        axes[0], bfs,
        f"BFS Shortest Route ({bfs['rows']}x{bfs['cols']})\nLength: {bfs['steps']} steps | ({bfs['start'][0]},{bfs['start'][1]}) -> ({bfs['end'][0]},{bfs['end'][1]})",
        mode="bfs", show_numbers=False,
    )
    draw_grid_panel(
        axes[1], bfs,
        f"BFS Wavefront & Distance Matrix\nDiscovered: {bfs['discovered']} | Dequeued: {bfs['dequeued']} | Unexpanded: {unexp_label}",
        mode="bfs", show_numbers=True,
    )
    legend_items = [
        Patch(facecolor="#1e293b", label="Wall (1)"),
        Patch(facecolor="#10b981", label="Start (S)"),
        Patch(facecolor="#dc2626", label="End (E)"),
        Patch(facecolor="#ef4444", label="Shortest Path"),
        Patch(facecolor="#f59e0b", edgecolor="#b45309", label="Discovered, Not Dequeued"),
    ]
    fig.legend(handles=legend_items, loc="lower center", ncol=5, frameon=False, fontsize=8.5, bbox_to_anchor=(0.5, 0.015))
    fig.suptitle("BFS Search Result (bfs.c - Early Stop at Goal)", fontsize=14, fontweight="bold", color="#0f172a", y=0.98)
    plt.tight_layout(rect=[0, 0.065, 1, 0.93])
    plt.savefig(out_path, dpi=180, facecolor="#ffffff")
    if "--show" not in sys.argv:
        plt.close(fig)


def save_floodfill_chart(ff, out_path="floodfill_result.png"):
    fig, ax = plt.subplots(figsize=(7.4, 7.4), facecolor="#ffffff")
    draw_grid_panel(
        ax, ff,
        f"Flood Fill BFS Distance Heatmap ({ff['rows']}x{ff['cols']} with Sentinel Border)\n"
        f"Shortest Distance: {ff['steps']} steps | Discovered: {ff['discovered']} | Expanded: {ff['expanded']}",
        mode="floodfill", show_numbers=True,
    )
    legend_items = [
        Patch(facecolor="#1e293b", label="Wall / Border (1)"),
        Patch(facecolor="#10b981", label="Start (S)"),
        Patch(facecolor="#dc2626", label="End (E)"),
        Patch(facecolor="#f97316", alpha=0.65, label="Backtracked Path"),
        Patch(facecolor="#38bdf8", label="Distance Wave (0 to Max)"),
    ]
    fig.legend(handles=legend_items, loc="lower center", ncol=5, frameon=False, fontsize=8.2, bbox_to_anchor=(0.5, 0.015))
    fig.suptitle("Flood Fill Search Result (floodfill.c - Full Region Fill)", fontsize=13.5, fontweight="bold", color="#0f172a", y=0.98)
    plt.tight_layout(rect=[0, 0.055, 1, 0.94])
    plt.savefig(out_path, dpi=180, facecolor="#ffffff")
    if "--show" not in sys.argv:
        plt.close(fig)


def save_comparison_chart(bfs, ff, out_path="comparison_chart.png"):
    labels = ["Shortest Steps", "Discovered Nodes", "Dequeued Nodes", "Expanded Nodes"]
    bfs_vals = [bfs["steps"], bfs["discovered"], bfs["dequeued"], bfs["expanded"]]
    ff_vals = [ff["steps"], ff["discovered"], ff["dequeued"], ff["expanded"]]
    x = np.arange(len(labels))
    width = 0.36
    fig, ax = plt.subplots(figsize=(9.2, 5.2), facecolor="#ffffff")
    b1 = ax.bar(x - width / 2, bfs_vals, width, label="BFS (bfs.c - Early Stop)", color="#2563eb", edgecolor="#1e3a8a", linewidth=0.7)
    b2 = ax.bar(x + width / 2, ff_vals, width, label="Flood Fill (floodfill.c - Full Fill)", color="#0d9488", edgecolor="#115e59", linewidth=0.7)
    for bars in (b1, b2):
        for bar in bars:
            h = bar.get_height()
            ax.annotate(f"{int(h)}", xy=(bar.get_x() + bar.get_width() / 2, h),
                        xytext=(0, 4), textcoords="offset points", ha="center", va="bottom",
                        fontsize=10, fontweight="bold", color="#0f172a")
    ax.set_ylabel("Count", fontsize=11, fontweight="bold", color="#1e293b")
    ax.set_title("BFS vs. Flood Fill Performance & Node Exploration Comparison", fontsize=13, fontweight="bold", color="#0f172a", pad=14)
    ax.set_xticks(x)
    ax.set_xticklabels(labels, fontsize=10, fontweight="bold", color="#1e293b")
    ax.set_ylim(0, max(max(bfs_vals), max(ff_vals), 1) * 1.24)
    ax.yaxis.grid(True, linestyle="--", alpha=0.45, color="#94a3b8")
    ax.set_axisbelow(True)
    ax.spines["top"].set_visible(False)
    ax.spines["right"].set_visible(False)
    ax.legend(frameon=False, fontsize=9.5, loc="upper left")
    unexp = get_unexpanded_cells(bfs)
    if unexp:
        note_cells = ", ".join(f"({r},{c}) d={d}" for r, c, d in unexp)
        note = f"Note: BFS stops on goal dequeue; discovered but not dequeued: {note_cells}."
    else:
        note = "Note: All discovered nodes were dequeued in both algorithms."
    fig.text(0.5, 0.02, note, ha="center", fontsize=8.8, color="#475569", style="italic")
    plt.tight_layout(rect=[0, 0.05, 1, 1])
    plt.savefig(out_path, dpi=180, facecolor="#ffffff")
    if "--show" not in sys.argv:
        plt.close(fig)


def save_overview_chart(bfs, ff, out_path="report_overview.png"):
    fig, axes = plt.subplots(1, 3, figsize=(15.4, 5.5), facecolor="#ffffff")
    draw_grid_panel(
        axes[0], bfs,
        f"1. Original Maze ({bfs['rows']}x{bfs['cols']})\nS({bfs['start'][0]},{bfs['start'][1]})  ->  E({bfs['end'][0]},{bfs['end'][1]})",
        mode="maze", show_numbers=False,
    )
    draw_grid_panel(
        axes[1], bfs,
        f"2. BFS (Early Stop)\n{bfs['steps']} steps | Deq: {bfs['dequeued']} | Exp: {bfs['expanded']}",
        mode="bfs", show_numbers=False,
    )
    ff_label = "aligned interior" if ff.get("hasBorder") else f"{ff['rows']}x{ff['cols']}"
    draw_grid_panel(
        axes[2], ff,
        f"3. Flood Fill ({ff_label})\n{ff['steps']} steps | Deq: {ff['dequeued']} | Exp: {ff['expanded']}",
        mode="floodfill", show_numbers=True, align_crop=True,
    )
    legend_items = [
        Patch(facecolor="#1e293b", label="Wall (1)"),
        Patch(facecolor="#f8fafc", edgecolor="#cbd5e1", label="Open Path (0)"),
        Patch(facecolor="#10b981", label="Start (S)"),
        Patch(facecolor="#dc2626", label="End (E)"),
        Patch(facecolor="#ef4444", label="BFS Route"),
        Patch(facecolor="#f97316", alpha=0.65, label="Flood Fill Route"),
        Patch(facecolor="#f59e0b", edgecolor="#b45309", label="Not Dequeued (BFS)"),
    ]
    fig.legend(handles=legend_items, loc="lower center", ncol=7, frameon=False, fontsize=8.2, bbox_to_anchor=(0.5, 0.015))
    fig.suptitle("Python Showcase: Maze, BFS & Flood Fill Comparison", fontsize=14, fontweight="bold", color="#0f172a", y=0.98)
    plt.tight_layout(rect=[0, 0.07, 1, 0.93])
    plt.savefig(out_path, dpi=180, facecolor="#ffffff")
    if "--show" not in sys.argv:
        plt.close(fig)


def write_data_js(bfs, ff, out_path="data.js"):
    bfs["unexpanded"] = get_unexpanded_cells(bfs)
    ff["unexpanded"] = get_unexpanded_cells(ff)
    payload = {
        "generatedAt": datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S"),
        "bfs": bfs,
        "floodfill": ff,
        "charts": {
            "overview": "report_overview.png",
            "bfs": "bfs_result.png",
            "floodfill": "floodfill_result.png",
            "comparison": "comparison_chart.png",
        },
    }
    raw_json = json.dumps(payload, ensure_ascii=False, indent=2).replace("</", "<\\/")
    with open(out_path, "w", encoding="utf-8", newline="\n") as f:
        f.write(f"window.MAZE_DATA = {raw_json};\n")


def main():
    bfs = compile_and_run("bfs.c", "bfs")
    ff = compile_and_run("floodfill.c", "floodfill")
    save_bfs_chart(bfs)
    save_floodfill_chart(ff)
    save_comparison_chart(bfs, ff)
    save_overview_chart(bfs, ff)
    write_data_js(bfs, ff)
    print(f"BFS       -> steps={bfs['steps']}, discovered={bfs['discovered']}, dequeued={bfs['dequeued']}, expanded={bfs['expanded']}, unexpanded={bfs['unexpanded']}")
    print(f"FloodFill -> steps={ff['steps']}, discovered={ff['discovered']}, dequeued={ff['dequeued']}, expanded={ff['expanded']}, unexpanded={ff['unexpanded']}")
    print("Generated: bfs_result.png, floodfill_result.png, comparison_chart.png, report_overview.png, data.js")
    if "--show" in sys.argv:
        plt.show()


if __name__ == "__main__":
    main()
