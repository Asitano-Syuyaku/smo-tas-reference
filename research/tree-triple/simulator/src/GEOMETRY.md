# Geometry for the Cascade race

No stage, KCL, capture, or generated mesh belongs in the release. Use a local copy of the two supplied actor archives and the stage map, with the repository's original `tools/romfs/szs.py`:

```sh
python3 src/geometry_export.py /path/to/KFRCascade5-romfs /private/path/course.kclcache \
  --romfs-tools /path/to/smo-tas-reference/tools/romfs --manifest /private/path/course.json
python3 test/test_geometry.py --course-cache /private/path/course.kclcache
```

The original SZS files stay read-only. The cache is derived game geometry; keep the cache and optional manifest private, too. The Python importer uses only the standard library plus the already supplied Yaz0/SARC/BYML reader. No network or game is needed. Output format is little-endian KFRKCL1 and intended solely for regeneration from this course.

**Imported.** Read WaterfallWorldHomeStageMap's fifth scenario; one Ground000 and all 16 unbroken BreakParts006 placements, with their yaw, translations, top, bottom and sides. Ground has 43,112 distinct source triangle IDs; each BreakParts006 has 10. Identical triangle IDs may occur in multiple KCL inner models, sometimes starting at a different vertex of the same triangle; choose the first encoding (like the previous `cascade.terrain`), not multiple contacts. Query identity is (placed-object index, source face ID); material is the actor-local KCL attribute index. See manifest for actor placement ID and the corresponding material, floor and wall codes. Other static or moving actors, breakage and runtime switches are not imported. The test uses no graphics or watches during simulation initialization.

**Queries.** C++17 `geom.hpp` builds a read-only balanced AABB tree in memory; independent threads can query a single const mesh. For arrow queries pass either a full vector to `Mesh::arrow`, a ray and distance to `Mesh::ray`, or an XZ column and a high/low Y to `Mesh::vertical`. Inputs and outputs are world XYZ. The geometric cache retains original float prism origin, directed plane and three edge normals rather than regenerating a face normal from a draw mesh. The one-sided plane test and 0.01 edge allowances follow the arithmetic described by [OdysseyDecomp collision PR 1404](https://github.com/MonsterDruide1/OdysseyDecomp/pull/1404), in object-local binary32. Segment start directly on the face is excluded, endpoint is admitted; nearest hit wins, and exact-distance ties sort by object then face ID (not original octree iteration). `Hit.arrow_fraction` is the f32 rate before world conversion; for foot depth use `(1.0f-rate)*length`, not an independently recomputed rounded height difference. A ray alone is neither normal contact nor a Jumpfire decision. Compile without fast-math; the release tests also disable FP contraction. Binary32 alone is not a bit-identity claim.

**Spheres.** `kcol.hpp` ports `KCHitSphere(ForPlayer)`, `KCHitArrow`, `calcSphereHitPos` and `calcPosLocal` (1.0.0) in binary32 on the source prism planes, including the face/edge/corner choice and the face thickness limit (40, the KCL header value of every Lost Kingdom inner model; not stored in the cache). `Mesh::collect` only gathers candidates by bounding box. Collision-code dependent behaviour (Press, skate), moving parts and KCL block order are not modelled.

**Test scope.** Synthetic finite segment, backside and 0.01 edge cases, multiple hits, actor rotations, floor and edge spheres, strict penetration, malformed cache. Optional supplied-course smoke: front leg of base8 F475 returns rock ID 42553; a v19 F519 foot reaches a rotated break-part top near Y=1000. The observed positions **seed geometry probes only**, not a simulation or a six-run classification.



**Independent geometry cross-check (supplied 1.3.0 cache).** On 512 fixed-seed vertical rays across the rock crop, the C++ prism kernel and the repository's separate reconstructed-triangle raycast returned the same source face on every ray, with max absolute height delta 0.0017605 u. The two kernels share the KCL source; neither result is a game observation. To reproduce after compiling `test/geometry_test.cpp` with `-std=c++17 -O2 -ffp-contract=off -I src`, use `python3 test/check_kcl.py ROMFS course.kclcache geometry_test --romfs-tools /path/to/tools/romfs`. Requires the existing Python/NumPy reference tooling for this optional cross-check. Faces 42553 / 42556 each have a single source encoding in this course.
