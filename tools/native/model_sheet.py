"""Contact sheets of the 134 model descriptors, rendered by the real renderer (see docs/MODEL_DATA.md).

  git apply tools/native/model_view.patch        # debug-only FA18_MODEL_VIEW hook in scene_placements.c; do not commit it
  <build fa18_native (host build with --ppm)>
  python3 tools/native/model_sheet.py EXE ADF OUTDIR [--turntable]
  git apply -R tools/native/model_view.patch

FA18_MODEL_VIEW_ROT=YAW,PITCH,ROLL (degrees, about the world axes) turns the model. Aircraft (draw flag 1) take their
position from the scene's control record, so only zoom and rotation apply to them. --turntable also renders each drawable model
at yaws 0..315 in 45 degree steps and at pitch +-45 (at the distance and shift chosen below) into OUTDIR/turntable_N.png.

The hook draws descriptor INDEX last in every frame (after the scene's own models, from a placement of its own), X,Y,Z view
units from the camera (shift SHIFT, FA18_MODEL_VIEW=INDEX,X,Y,Z,SHIFT; index -1 draws nothing), onto the 3D rows of the draw page cleared
to black, at frame 300 of the demo (the F/A-18 on the carrier deck, a fixed camera).
For every descriptor this tries distances 40..5000 and shifts 0,2,4,6 and keeps the render that changes the most pixels
without touching the frame edge; only the changed pixels are drawn, on grey. Descriptors that crash the demo or draw
nothing there (17-25, 27-29, 31, 32, 38) are absent. Models of ground objects usually show as slivers on the horizon."""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from PIL import Image, ImageChops, ImageDraw

W, H, TW, TH = 320, 168, 200, 110

def main():
    exe, adf, out = (os.path.abspath(a) for a in sys.argv[1:4])
    os.makedirs(out + '/sw', exist_ok=True)
    def run(ppm, spec=None, rot=None):
        if os.path.exists(ppm): return
        env = dict(os.environ, SDL_VIDEODRIVER='dummy')
        if spec: env['FA18_MODEL_VIEW'] = spec
        if rot: env['FA18_MODEL_VIEW_ROT'] = rot
        save = ppm + '.save'
        try: subprocess.run([exe, '--headless', '--demo', '--adf', adf, '--save-dir', save, '--frames', '300', '--ppm', ppm],
                            env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=25)
        except subprocess.TimeoutExpired: pass
        subprocess.run(['rm', '-rf', save])
    run(out + '/base.ppm', '-1,0,0,40,0')   # no model: the cleared background of the draw page
    jobs = [(k, z, s) for k in range(134) for z in (40, 80, 150, 300, 600, 1200, 2500, 5000) for s in (0, 2, 4, 6)]
    with ThreadPoolExecutor(os.cpu_count()) as ex:
        list(ex.map(lambda j: run('%s/sw/%d_%d_%d.ppm' % (out, *j), '%d,0,0,%d,%d' % (j[0], j[1], j[2])), jobs))
    base = Image.open(out + '/base.ppm').convert('RGB').crop((0, 0, W, H))
    best = {}
    for k, z, s in jobs:
        try: im = Image.open('%s/sw/%d_%d_%d.ppm' % (out, k, z, s)).convert('RGB').crop((0, 0, W, H))
        except Exception: continue
        diff = ImageChops.difference(im, base).convert('L').point(lambda v: 255 if v else 0)
        bb, n = diff.getbbox(), diff.histogram()[255]
        if not bb or n > 0.4 * W * H: continue
        score = n * (0.1 if bb[0] <= 0 or bb[1] <= 0 or bb[2] >= W or bb[3] >= H else 1)
        if k not in best or score > best[k][0]: best[k] = (score, z, s, bb, diff, im)
    ids, cols = sorted(best), 5
    rows = (len(ids) + cols - 1) // cols
    sheet = Image.new('RGB', (cols * TW, rows * (TH + 12)), (24, 24, 24))
    draw = ImageDraw.Draw(sheet)
    for n, k in enumerate(ids):
        _, z, s, bb, diff, im = best[k]
        x0, y0 = (n % cols) * TW, (n // cols) * (TH + 12)
        box = (max(bb[0] - 2, 0), max(bb[1] - 2, 0), min(bb[2] + 2, W), min(bb[3] + 2, H))
        tile = Image.new('RGB', (box[2] - box[0], box[3] - box[1]), (40, 40, 40))
        tile.paste(im.crop(box), (0, 0), diff.crop(box))
        r = min((TW - 4) / tile.width, TH / tile.height, 8)
        sheet.paste(tile.resize((max(1, int(tile.width * r)), max(1, int(tile.height * r))), Image.NEAREST), (x0, y0 + 12))
        draw.text((x0 + 2, y0), '%d  z%d shift%d' % (k, z, s), fill=(255, 255, 0))
    for i in range(0, rows, 8):
        sheet.crop((0, i * (TH + 12), sheet.width, min(rows, i + 8) * (TH + 12))).save('%s/models_%d.png' % (out, i // 8))
    if '--turntable' in sys.argv: turntable(exe, adf, out, base, best, run)
    print(len(ids), 'descriptors drawn; missing:', [k for k in range(134) if k not in best])

ANGLES = [(yaw, 0, 0) for yaw in range(0, 360, 45)] + [(0, 45, 0), (0, -45, 0)]

def turntable(exe, adf, out, base, best, run):
    jobs = [(k, a) for k in best for a in ANGLES]
    def render(job):
        k, (yaw, pitch, roll) = job
        ppm = '%s/sw/t%d_%d_%d_%d.ppm' % (out, k, yaw, pitch, roll)
        _, z, s = best[k][:3]
        run(ppm, '%d,0,0,%d,%d' % (k, z, s), '%d,%d,%d' % (yaw, pitch, roll))
        return ppm
    with ThreadPoolExecutor(os.cpu_count()) as ex: files = list(ex.map(render, jobs))
    per_row, rows = len(ANGLES), []
    for k in sorted(best):
        tiles, union = [], None
        for (kk, a), f in zip(jobs, files):
            if kk != k: continue
            try: im = Image.open(f).convert('RGB').crop((0, 0, W, H))
            except Exception: im = base.copy()
            diff = ImageChops.difference(im, base).convert('L').point(lambda v: 255 if v else 0)
            bb = diff.getbbox()
            if bb: union = bb if union is None else (min(union[0], bb[0]), min(union[1], bb[1]), max(union[2], bb[2]), max(union[3], bb[3]))
            tiles.append((im, diff))
        if union is None: continue
        box = (max(union[0] - 2, 0), max(union[1] - 2, 0), min(union[2] + 2, W), min(union[3] + 2, H))
        cw, ch = 110, 70
        row = Image.new('RGB', (per_row * cw, ch + 12), (24, 24, 24))
        ImageDraw.Draw(row).text((2, 0), 'descriptor %d  z%d shift%d   yaw 0..315 step 45, pitch +45, -45' % (k, best[k][1], best[k][2]), fill=(255, 255, 0))
        for n, (im, diff) in enumerate(tiles):
            tile = Image.new('RGB', (box[2] - box[0], box[3] - box[1]), (40, 40, 40))
            tile.paste(im.crop(box), (0, 0), diff.crop(box))
            r = min((cw - 2) / tile.width, ch / tile.height, 8)
            row.paste(tile.resize((max(1, int(tile.width * r)), max(1, int(tile.height * r))), Image.NEAREST), (n * cw, 12))
        rows.append(row)
    for i in range(0, len(rows), 12):
        part = rows[i:i + 12]
        sheet = Image.new('RGB', (per_row * 110, sum(r.height for r in part)))
        y = 0
        for r in part: sheet.paste(r, (0, y)); y += r.height
        sheet.save('%s/turntable_%d.png' % (out, i // 12))

if __name__ == '__main__':
    main()
