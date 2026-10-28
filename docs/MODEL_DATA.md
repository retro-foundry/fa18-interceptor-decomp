# The model data

What `model_data` (and `model_data_8`, `_b`, `_c`) is, as read off the renderer (`src/render/model.c`, `draw_stream.c`,
`view_transform.c`) and the image. Everything here can be checked with `tools/native/dump_models.py`.

## Where it lives
- `model_data` ($C34A50, about 34 KB) holds most of the models; `model_data_8` ($C08718), `model_data_b` ($C0DB50) and
  `model_data_c` ($C44500) are the models the original keeps in gaps among its code and variables. Together they are 173
  `ModelBound` records (16 bytes: the start of a hull), about 18,000 words, and 255 absolute pointers.
- The generated types are runs of words (`w_Cxxxxx[n]`) between `ModelBound` records (`bound_Cxxxxx`) and pointers
  (`p_Cxxxxx`). The pointers are the 4-byte "list entries" of the control programs below that name a sequence elsewhere; the rest
  of the references inside a model are 12-bit word offsets from the model's parameter block.
- 134 `ModelDescriptor`s (20 bytes at `model_descriptors`, $C22048) say how to draw each object kind: `routine` (the placement routine:
  $C1ED48 is the model renderer's alias of $C1EE14, $C1ED4C adds the aircraft view gates in front of it, $C096BC and $C096CA are the
  high and low ground descriptors), `data` (the parameter block, the base of every offset in the model), `control_stream` (for most
  models the same address as `data`), `aux` (the cockpit-view stream of an aircraft) and `faces`.

## What a model is
A model is a self-contained block (the "parameters") that `draw_model` interprets every frame:
1. **Range gates.** The block starts with a chain of distance words. Each is compared with the model's range (the viewer
   distance scaled by the placement's `bound_shift`); a gate that passes continues the chain (bit 14: a 6-byte gate that skips on; otherwise
   a 4-byte gate with an offset to continue at), the first that fails ends it, and the word after it is the code that selects the model's
   `ModelBound`: `parameters + (code & $FFF)`. Gates with the same shape appear in every model; that is the distance level of detail.
2. **The `ModelBound`** (`render_layouts.h`): `model_flags`, the `mid_distance` and `far_distance` (beyond them the detail drops one level,
   `detail_levels` low and high nibble), `draw_flags`, `hull_count` and `visible_count`, then the hull points from +$0A.
   `draw_flags` bit 0: the points are the control record's own vertex bank (`ControlRecord.points`, aircraft); bit 1: a flat
   model (points are 4 bytes, x and z); bit 2: extra points for a flat model; bit 3: strips follow the hull.
3. **The hull is transformed** into the view workspace (`view_vertex_bytes`, 6 bytes a point) once per draw.
4. **The control program** (`control()`): a binary tree. Each node tests the viewer against a plane, a face (three workspace points) or a
   component bound (`kind` word) and jumps, by one of two word offsets, to the node on the viewer's side; it is a BSP order, so the
   leaves are drawn back to front. A leaf (bit 15 set) is a draw sequence or a list of sequences (bit 12: the address follows as a
   pointer instead of an offset; bit 13: a single sequence; bit 14: the last), $FFFF ends the program.
5. **A draw sequence** (`sequence()`): optional range words, then a count and a first index of extra vertices to transform
   (`transform_bound_points`), then a command word, whose low bits (an offset into the command directory at $C1FCE8) select one of ~60
   commands (faces, segment runs, lattices, quad strips, circles, shadow, extensions that derive more points) with their own
   operand words. Bit 14 of the command ends the sequence.

## What is not known yet
- The operand layouts of the individual commands are only in the handlers (`draw_stream.c`); there is no table of their word counts,
  so the command streams cannot be walked statically without running them.
- The lattice-command locals in `DrawFrame` are named from their disassembly only.
- `visible_count` is read by no routine seen so far.

## Seeing the models
`tools/native/model_sheet.py` renders every descriptor with the real renderer (the debug-only `FA18_MODEL_VIEW` hook in
`tools/native/model_view.patch` swaps a descriptor in for the first placement of the demo's carrier scene) and builds contact
sheets: `docs/images/model_sheet_0.png` (0-54), `_1.png` (55-94), `_2.png` (95-133). Descriptors 0-16 and 26 are aircraft and
weapons, 8/9/12/30 ships at long range, 48-65 and 89-90 large close-range structures; the rest are mostly ground
strips that are only slivers from this camera. 17-25, 27-29, 31, 32 and 38 crash or draw nothing in that scene.

`model_sheet.py --turntable` also renders each drawable descriptor at yaw 0-315 in 45 degree steps and pitch +-45
(`docs/images/model_turntable_0..9.png`, 12 descriptors a sheet, in index order; orange tiles are renders where the demo
scene crashed at that angle). `FA18_MODEL_VIEW_ROT=YAW,PITCH,ROLL` turns the model about the world axes by multiplying the
scene's view matrix, `FA18_MODEL_VIEW=INDEX,X,Y,Z,SHIFT` sets zoom (Z, and SHIFT as the scale). Aircraft (draw flag 1)
take their position from the scene's control record, so only zoom and rotation move them; the viewer is a hook in the
carrier scene, not a standalone mode, so ground-strip models are still only horizon slivers.
