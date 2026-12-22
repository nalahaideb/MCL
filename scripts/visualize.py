"""Render MCL clusters as a PNG.

Supernodes (cluster attractors) are placed at random, each member node is
scattered around the first supernode it shares an edge with, and only edges
touching a supernode are drawn.

usage: python3 scripts/visualize.py --input data/fb_ntwk.txt \
           [--supernodes out/supernodes.txt] [--out out/graph.png]
"""
import argparse
import math
import random

import pandas as pd
import datashader as ds
import datashader.transfer_functions as tf
from datashader.bundling import connect_edges

W = 1920
H = 1080
MARGIN = 80
BLOB_RADIUS = 20
SN_SPREAD = 3
MN_SPREAD = 1

parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
parser.add_argument("--input", required=True, help="original edge list given to mcl")
parser.add_argument("--supernodes", default="out/supernodes.txt", help="supernodes.txt written by mcl")
parser.add_argument("--out", default="out/graph.png", help="output PNG path")
parser.add_argument("--seed", type=int, default=42, help="layout random seed")
args = parser.parse_args()

random.seed(args.seed)

print(f"[LOAD] {args.supernodes}")
#node_id (str) -> float weight
supernode_weight = {}
with open(args.supernodes, "r") as f:
    for line in f:
        parts = line.strip().split()
        if len(parts) >= 2:
            supernode_weight[parts[0]] = float(parts[1])

supernode_set = set(supernode_weight.keys())
print(f"supernodes: {len(supernode_set)}")

if not supernode_set:
  raise SystemExit("no supernodes found, the graph did not cluster (try a different -r / -k)")

print(f"[LOAD] {args.input}")
#node_id -> supernode_id
member_of = {}

#set of nodes w endpoint "dst" must be a supernode/cluster
sn_edges = []

with open(args.input, "r") as f:
  for line in f:
    parts = line.strip().split()

    #skip comments and malformed entries
    if len(parts) < 2 or parts[0][0] in "#%":
      continue
    src = parts[0]
    dst = parts[1]

    #skip self-loops
    if src == dst:
      continue

    src_sn = src in supernode_set
    dst_sn = dst in supernode_set

    if src_sn and dst_sn:
      sn_edges.append((src, dst))

    elif src_sn and not dst_sn:
      sn_edges.append((src, dst))
      if dst not in member_of:
        member_of[dst] = src

    elif dst_sn and not src_sn:
      sn_edges.append((dst, src))
      if src not in member_of:
        member_of[src] = dst

print(f"member nodes assigned = {len(member_of)}")
print(f"edges to draw = {len(sn_edges)}")

print("[LAYOUT] placing clusters")
sn_pos = {}
for sn_id in sorted(supernode_set):
  x = random.uniform(MARGIN, W - MARGIN)
  y = random.uniform(MARGIN, H - MARGIN)
  sn_pos[sn_id] = (x, y)

print("[LAYOUT] placing member nodes")
#node_id -> (x, y)
mn_pos = {}
for node_id, sn_id in member_of.items():
  cx, cy = sn_pos[sn_id]
  angle = random.uniform(0, 2 * math.pi)
  dist = random.uniform(0, BLOB_RADIUS)
  x = max(MARGIN, min(W - MARGIN, cx + dist * math.cos(angle)))
  y = max(MARGIN, min(H - MARGIN, cy + dist * math.sin(angle)))
  mn_pos[node_id] = (x, y)

all_pos = {}
all_pos.update(sn_pos)
all_pos.update(mn_pos)

sn_rows = [{"id": k, "x": v[0], "y": v[1]} for k, v in sn_pos.items()]
mn_rows = [{"id": k, "x": v[0], "y": v[1]} for k, v in mn_pos.items()]
all_rows = sn_rows + mn_rows

sn_df = pd.DataFrame(sn_rows).set_index("id")
mn_df = pd.DataFrame(mn_rows).set_index("id") if mn_rows else pd.DataFrame(columns=["x","y"])
all_df = pd.DataFrame(all_rows).set_index("id")

#only keep edges where both endpoints were placed
placed = set(all_pos.keys())
edge_rows = [
    {"source": s, "target": d}
    for s, d in sn_edges
    if s in placed and d in placed
]

edges_df = pd.DataFrame(edge_rows)
print(f"nodes : {len(all_df)}")
print(f"edges : {len(edges_df)}")

if edges_df.empty:
  raise SystemExit(f"no edges between supernodes and members found in {args.input}")

print("rendering...")
#fixed ranges so the layout coordinates map 1:1 to pixels (auto-fit pushes clusters onto the border)
canvas = ds.Canvas(plot_width=W, plot_height=H, x_range=(0, W), y_range=(0, H))
connected = connect_edges(all_df, edges_df)

e_agg = canvas.line(connected, x="x", y="y", agg=ds.count())
e_img = tf.shade(e_agg, cmap=["#000033", "#0055ff"], how="eq_hist")
out = tf.set_background(e_img, "black").to_pil().convert("RGBA")

if not mn_df.empty:
  mn_reset = mn_df.reset_index()
  m_agg = canvas.points(mn_reset, x="x", y="y", agg=ds.count())
  m_img = tf.shade(m_agg, cmap=["#cc5500", "#ff8c00"], how="eq_hist")
  m_img = tf.spread(m_img, px=MN_SPREAD)
  m_pil = m_img.to_pil().convert("RGBA")
  out.paste(m_pil, mask=m_pil.split()[3])

sn_reset = sn_df.reset_index()
s_agg = canvas.points(sn_reset, x="x", y="y", agg=ds.count())
s_img = tf.shade(s_agg, cmap=["#00aa33", "#00ff66"], how="eq_hist")
s_img = tf.spread(s_img, px=SN_SPREAD)
s_pil = s_img.to_pil().convert("RGBA")
out.paste(s_pil, mask=s_pil.split()[3])

out.convert("RGB").save(args.out)
print(f"RENDERED: {args.out}")
