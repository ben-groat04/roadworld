# INDEX (tjunction renders)

Layouts: data/layouts/ref/uk_priority_tjunction.json (a_road_rural major, b_road_rural minor) and uk_priority_tjunction_lane.json (country_lane minor). Regenerate: `docs/progress/tjunction/regen.sh <export_mesh.exe> after` (views.json); composites: `mk_compare.sh`.

| file | camera | what |
|---|---|---|
| after/B1_top_down.png, before/B1_top_down.png | top-down, 75 m high | plain T, 2-lane minor |
| after/B1b_oblique_aerial15.png, before/ | oblique, 38 m high, 48 m back | aerial/15 framing |
| after/B2_street26_at_the_line.png, before/ | 1.5 m eye, 9 m back | street/26 framing |
| after/B2c_gsv180653_back.png, before/ | 2.4 m eye, 14 m back, 1917x866 | gsv 180653 framing |
| after/B2d_gsv180248_back.png, before/ | 2.4 m eye, 20 m back | gsv 180248 framing |
| after/L1_top_down.png, after/L2_street26_at_the_line.png, before/ | as B1, B2 | single-track lane minor road (views_lane.json) |
| after/D_interchange_tee_aerial.png, before/ | old interchange fixture camera D | urban T with parking bays (views_interchange.json) |
