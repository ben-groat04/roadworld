# VERDICT (Case A; from COMPARE.md and the turnaround)

## Verdict table (Case A only; species and presets not exported are listed as not judged)

| species or preset | UK look | good at close / mid / far | cost | use it for | not good enough for |
|---|---|---|---|---|---|
| PVE_Deciduous_Tree_01 (starter tree, Leaf_Tree preset) | passes for field maple, sycamore or beech at mid distance; not oak, not ash | close (2 m): good bark and leaf detail, but leaves too large and glossy / mid (10 to 30 m): good, reads as a real tree / far: good and dense in a wood (5000 instances, perf_5000) | 5.9M Nanite triangles, 3 materials, 228 MB folder (mesh 6.9 MB), about 30 ms at 5000 instances in the editor (17 ms floor; the leaves are the rest), needs SM6 and r.Nanite.Foliage=1 (without it the tree is bare branches) | roadside field trees, tree lines, woods at mid and far | the hedgerow oak crown (wide, domed, low limbs), spring yellow-green leaf colour, ash (no ash-key leaf) |
| PVE_Conifer_01 | spruce or Douglas fir; not Scots pine (no orange upper trunk, crown too regular) | close: very good bark / mid: good / far: good | 53M Nanite triangles, 166 MB folder, the heaviest by far | plantation edges, spruce belts | Scots pine, young trees |
| PVE_Deciduous_Shrub_01 | hazel or elder-like bush 2.5 to 3 m wide; as a hedge stand-in a row of single bushes | close: good leaves, glossy / mid: acceptable as a lone bush / far: fine | 4.5M Nanite triangles, 3.8 MB folder | hedge-layer bushes, scrub, hazel in field corners | a clipped continuous hedge (A66, A67), hawthorn, blackthorn, bramble (A80) |
| PVE_Plant_01 | seedling or herb, about 0.7 m | close only | 17k Nanite triangles, 6 MB | ground scatter near hedges | any visible mass: single plant too sparse |
| Presets Leaf_Tree_01-04, Pine_01, Sapling_01, Shrub_01, Spruce_01-02, Tropical_01 | not judged (no mesh exported, BLOCKED) | - | - | - | - |
| Species Hazel (5 variants), Beech, Quaking Aspen, Norway Maple (4 each) | not judged (JSON growth data only, BLOCKED); hazel is the most useful for the hedge layer | - | folders 36 / 52 / 34 / 25 MB | - | - |
| Already on disk for comparison: Mantissa birch (1.8M faces, CC0, verified 11 Oct) and Poly Haven pine/fir (7.8 to 17M triangles, CC0) | birch passes for silver birch; pines for Scots pine and spruce | - | heavy, no wind | - | - |

## Plain list for the owner

Covered by what I could render: a generic broadleaf tree (maple/sycamore/beech-like), a spruce-like conifer, a hazel-like bush, a small ground plant. The broadleaf and conifer look like real trees at 10 m and beyond, and 5000 of them cost little in view.

Still has no good source: a spreading UK oak (the main Case A subject), ash, hawthorn or blackthorn hedge (clipped hedge face, bramble, ivy), Scots pine, rough verge plants (cow parsley, bramble, nettle). The PVE species folders (Hazel, Beech, Aspen, Norway Maple) might cover hazel and a leaf-colour variation, but they need someone to export them in the editor (no script can do it), so they are untested. Spring leaf colour and leaf size also need a material re-tint on any PVE tree. The account-gated fallback list therefore shrinks to: oak, ash, hawthorn/hedge, Scots pine, verge plants, plus hazel if the species export fails.

The game cannot grow new trees at run time (export is editor-only), so the game places a fixed library of exported variants.
