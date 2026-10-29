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
`fa18_model_viewer [INDEX[,DISTANCE[,SHIFT[,YAW,PITCH,ROLL]]]]` (host builds; `src/model_viewer_main.c`, `diagnostics/model_viewer.c`) is
a separate executable that draws one model descriptor alone on a black background with the real renderer. INDEX is 0-133
(-1: background only), DISTANCE the zoom in view units (default 40), SHIFT the placement's scale shift, YAW/PITCH/ROLL degrees
about the world axes. `--adf` and `--save-dir` are as for `fa18_native`; `--ppm PATH` writes the first frame without a window.
Navigation follows Blender's viewport: middle button drag orbits (turntable: yaw about the vertical, pitch about the screen's
horizontal), with Shift pans, with Ctrl zooms; the left button does the same (Blender's Alt+left emulation is often taken by the window manager); the wheel zooms, with Ctrl
or Shift it pans sideways or up and down. Numpad 1/3/7 are the front, right and top views and with Ctrl the opposite ones (axis views
of the viewer's own frame, not of each model's nose: the unturned model is "front"); numpad 4/6/8/2 orbit by 15 degrees and with Ctrl
pan; numpad 9 flips to the opposite side; numpad +/- zoom; Home or numpad . frames the model again (pan and zoom reset, the turn
stays). Not in Blender: `[` `]` or PageUp/PageDown change the model, `,` `.` roll, `S` steps the scale shift, Esc quits. The title
shows the state. Pan is in view units (PANX,PANY in the command line spec); the pan scale was measured against the picture (a view unit moves a model 160/distance picture pixels
across, 1.6 times fewer up). `fa18_native` has no viewer option.

No scene, demo or game loop runs. After the game data is loaded, each frame sets the renderer's state directly
(`native_model_viewer_prepare`): the flight palette (the first row of `fade_palettes`, as the viewport loads it), the player's record as
the script record, the view matrix as the identity (256 = 1.0), the observer, target point and position level at the origin and no pan
or rotation. It then selects the draw page, clears the 3D rows (`native_scene_draw_viewer`: list reset and display planes only, no
records, terrain or HUD) and draws its descriptor from a placement of its own with the view matrix times the chosen rotation.
Aircraft (draw flag 1) take their pose from the player's record. Descriptors 16-20 and any
other without a placement routine are skipped (the renderer aborts on them). The state was found by overlaying a carrier-scene
snapshot on a freshly loaded game and reducing the overlay until the picture stayed identical: it came down to the palette, the script
record, pan/rotate, the observer and position level, and a few words of the player's record.
At distance 40 and shift 0, 58 of the 134 descriptors draw; others need a different distance or shift, and the ground strips and
terrain pieces need the terrain pass or a ground plane that is not drawn here.
