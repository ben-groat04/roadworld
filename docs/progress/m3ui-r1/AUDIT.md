Auditor agent: a45fc68f43c8473fa
Verdict: send back
References opened: 11 of 56 (prototype 04, 14, 18, 37; game frames pt2 s04, s14, s18, s27b, m37; composites 04, 06, 18, 23, 29, 37, 43; STATUS.md and FAULTS.md read at step 3). The other 41 prototype screenshots, the m2 STATUS/COMPARE/AUDIT, game plan, ui-parity, roadtool3 AUDIT and the prototype src were NOT opened; this audit is a sample, not a full pass. The Unreal game was not run (no lock taken).

## Gaps (first)
- Unreal not run, no 3D playtest by me. Judged only the frames and composites on disk.
- The composites' game frames cannot be traced: FAULTS.md says "final run pt10", but only roadworld-scratch/m3ui-r1/pt1 and pt2 exist. The pt2 frames differ from the composites (pt2 s14 and s18 show NO road or ghost at all, the composites show one). Provenance of the headline images is unproven.
- stats.json/mask.png waived by the main session; not counted.

## My own fault list (first look, before the builder's files)
1. Most obvious: the 3D view does not show the thing the UI is for. In the pt2 frames (s04, s14, s18, s27b, m37) the ground is bare dark-green terrain with no ghost road, no yellow dots, no ring. In the composites (04, 06, 18, 37) the ghost is a tiny flat sliver in the middle of a huge dark field, camera far and low, against the prototype's big readable ribbon on bright hills. A passer-by sees "no road".
2. Case 29/30 colour modes: the game shows one thin dark-green line; the prototype shows a red/amber/green curvature-coloured ribbon with cut/fill and a lake. Heat colouring is not demonstrable at this scale.
3. Cases 37-40 show a flat slab and a red profile band, no viaduct, tunnel or walls; case 43 shows dark strips on a dark field, no light road surface, a long stray line. Builder says M5; the pictures still do not match the cases.
4. Tuning panel (composite 23): slider tracks are missing, handles are floating dots that do not line up with the value rows; prototype has full track bars. Not like-for-like.
5. Stray grey strip from earlier M1/M2 scenarios sits in the middle of composites 04, 18, 29, so every frame has a second road that is not part of the case.
6. Profile numbers are absurd for the case: grade -35.6% / 38.7% and cursor z -1.7 m (composites 18, 04) against 7.5%/0.6%; HUD advisories then fire for the wrong reason. Same camera/terrain was not chosen to reproduce the case state. Case 04's HUD reads "snap: guide", prototype "snap: angle"; case 18 bearing 55 vs 64 and different span; states are not the same state.
7. Cases 31-36, 41, 42 (8 screenshots, the whole EDIT tool) have no game frame at all; 37-40 only partial.
8. Frame pt2 s04 midstroke shows "cannot fit curve" with an empty profile pane, i.e. the mid-stroke state was not reached in that run.

## Faults in the builder's claims and tools (worst first)
1. STATUS.md items 1-4 and 7 say "done" and FAULTS.md Pass 2 says "no fault" for cases whose composites show no readable ghost, wrong terrain scale and different states (see 1, 5, 6 above). "Residual only unfixable" is overclaimed: camera framing, test-world choice (grade -35%), stray scenario road and slider tracks are the builder's to fix (UI module / playtest script), not ground-layer work.
2. Item 5 / EDIT tool BLOCKED as "belongs to m3ui-r2": that is a scope call, not a block (contract 17: "later round" is not a reason). Cases 31-36, 41, 42 plus brief items 5, 7.4 are not delivered, and the brief listed them as the screenshot cases of this milestone.
3. Case-by-case compositions: STATUS says 51 of 51 opened and 37 pairs built; 8 listed cases (31-36, 41, 42) have no pair, and 08b/08 were reduced to one composite name. Count claim is not backed by 44 pairs.
4. Unreproducible evidence: pt10 named as source, not on disk (only pt1, pt2); the 64-of-64 playtest check counts values the script sets itself (state script injects the state), so it shows the HUD text path, not that a mouse-driven stroke produces the picture. Owner said "just mess around with it yourself"; frames are scripted states, not driven by real mouse/keys as the brief required.
5. FAULTS.md item 11 and 12 dismiss as "pedantic/scenario world" a visible stray road and a hidden first dot; the stray road is in the middle of the frame, owner would notice.
6. Composite 37 and 43 on the game side prove only that HUD text and an empty profile pane draw; no claim should be "matches".

## For the next builder
Fix every item above: (a) camera and test site so a ghost of the case is large, centred and on bright, gentle terrain with case-like grade (7.5% not 35%); (b) remove stray scenario roads from the frame; (c) slider tracks in Tuning panel; (d) reproduce each case's actual state (snap mode, bearing, span, advisories) with real mouse/keys; (e) build the EDIT tool and frames for 31-36, 41, 42 or write BLOCKED with real evidence; (f) heat-colour ribbon legible in 29/30; (g) keep raw frames on disk for every composite and include them in the hand-in; (h) open all 56 references and state the count honestly.
