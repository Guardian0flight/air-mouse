"""Renders straight-on, depth-shaded views of the case for checking (python render.py out_dir).
Each view is a height map of the surface facing the viewer, shaded so engraving and holes show."""
import sys, os
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import case

out = sys.argv[1] if len(sys.argv) > 1 else "out"
RES = 0.15  # mm per pixel


def mesh(wp, tol=0.05):
    v, t = wp.val().tessellate(tol, 0.2)
    v = np.array([(p.x, p.y, p.z) for p in v])
    return v[np.array(t)]


def heightmap(tris, ax_u, ax_v, ax_d, toward_plus, bounds):
    """Z-buffer: for each pixel on the (u, v) plane, the surface nearest the viewer along d."""
    (u0, u1), (v0, v1) = bounds
    nu, nv = int((u1 - u0) / RES) + 1, int((v1 - v0) / RES) + 1
    depth = np.full((nv, nu), -np.inf)
    T = tris[:, :, [ax_u, ax_v, ax_d]].copy()
    if not toward_plus:
        T[:, :, 2] *= -1
    for tri in T:
        (x0, y0, z0), (x1, y1, z1), (x2, y2, z2) = tri
        den = (y1 - y2) * (x0 - x2) + (x2 - x1) * (y0 - y2)
        if abs(den) < 1e-12:
            continue
        ia, ib = int((min(x0, x1, x2) - u0) / RES), int((max(x0, x1, x2) - u0) / RES) + 1
        ja, jb = int((min(y0, y1, y2) - v0) / RES), int((max(y0, y1, y2) - v0) / RES) + 1
        ia, ja = max(ia, 0), max(ja, 0)
        ib, jb = min(ib, nu - 1), min(jb, nv - 1)
        if ib < ia or jb < ja:
            continue
        xs = u0 + np.arange(ia, ib + 1) * RES
        ys = v0 + np.arange(ja, jb + 1) * RES
        X, Y = np.meshgrid(xs, ys)
        a = ((y1 - y2) * (X - x2) + (x2 - x1) * (Y - y2)) / den
        b = ((y2 - y0) * (X - x2) + (x0 - x2) * (Y - y2)) / den
        c = 1 - a - b
        inside = (a >= -1e-6) & (b >= -1e-6) & (c >= -1e-6)
        z = a * z0 + b * z1 + c * z2
        sub = depth[ja:jb + 1, ia:ib + 1]
        upd = inside & (z > sub)
        sub[upd] = z[upd]
    return depth


def shaded(depth, base, empty=(1, 1, 1)):
    d = depth.copy()
    hole = ~np.isfinite(d)
    d[hole] = np.nanmin(np.where(hole, np.nan, d)) - 3
    gy, gx = np.gradient(d, RES)
    light = np.array([-0.5, 0.6, 1.0]); light /= np.linalg.norm(light)
    n = np.dstack([-gx, -gy, np.ones_like(d)]); n /= np.linalg.norm(n, axis=2, keepdims=True)
    k = np.clip(n @ light, 0, 1)
    lo, hi = np.percentile(d[~hole], [2, 99.5])
    tone = 0.55 + 0.45 * np.clip((d - lo) / (hi - lo + 1e-9), 0, 1)
    img = np.clip((0.25 + 0.75 * k)[..., None] * tone[..., None] * np.array(base), 0, 1)
    img[hole] = empty
    return img


if __name__ == "__main__":
    top, tray = case.build()
    T, B = mesh(top), mesh(tray)
    A = np.concatenate([T, B])
    GREEN, BROWN = (0.42, 0.68, 0.32), (0.72, 0.5, 0.3)
    xb, yb, zb = (-23, 23), (-144, 34), (-1, 18)

    views = []
    views.append(("Front", shaded(heightmap(T, 0, 1, 2, True, (xb, yb)), GREEN)))
    back = heightmap(B, 0, 1, 2, False, (xb, yb))[:, ::-1]
    views.append(("Back (tray)", shaded(back, BROWN)))
    views.append(("Top shell, inside", shaded(heightmap(T, 0, 1, 2, False, (xb, yb))[:, ::-1], GREEN)))
    views.append(("Tray, inside", shaded(heightmap(B, 0, 1, 2, True, (xb, yb)), BROWN)))
    fig, axs = plt.subplots(1, 4, figsize=(15, 13), dpi=100)
    for ax, (title, img) in zip(axs, views):
        ax.imshow(img, origin="lower"); ax.set_title(title); ax.axis("off")
    plt.tight_layout(); plt.savefig(os.path.join(out, "views.png"))

    # sides (whole assembly), long axis horizontal
    left = heightmap(A, 1, 2, 0, False, (yb, zb))
    right = heightmap(A, 1, 2, 0, True, (yb, zb))[:, ::-1]
    fig, axs = plt.subplots(2, 1, figsize=(15, 4.2), dpi=100)
    axs[0].imshow(shaded(left, GREEN), origin="lower"); axs[0].set_title("Left side (USB-C)")
    axs[1].imshow(shaded(right, GREEN), origin="lower"); axs[1].set_title("Right side (PWR tab, BOOT, RST)")
    for ax in axs: ax.axis("off")
    plt.tight_layout(); plt.savefig(os.path.join(out, "sides.png"))

    # head close-up, front
    head = shaded(heightmap(T, 0, 1, 2, True, ((-23, 23), (-66, 34))), GREEN)
    plt.figure(figsize=(7, 15), dpi=100); plt.imshow(head, origin="lower"); plt.axis("off")
    plt.title("Head, front"); plt.tight_layout(); plt.savefig(os.path.join(out, "head.png"))
    print("rendered")
