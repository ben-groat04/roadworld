# FAULTS (tjunction5, builder self-audit; numbers from FIT.md, composites c77..c94 in docs/reference/_compare/tjunction5/)

## Pass 1 (cold read of the nine composites, before touching anything)
- 90 lower corner: render corner far larger than the photo's, kerb trace RMS 5 m class; give-way dashes ran past the island. Fixed: lane row sweeps the turn-in corner by rule, dashes end at the island, trace RMS 1.61 m default after re-registration.
- 90 registration: render lines 2.9 m from the photo lines (lateral profile). Fixed (dl 1.5, dh -5.1): offsets -0.1 / -0.1 / 0.3 m.
- 94 and 80: ladder drawn too wide (1.9 m between rails; photo 0.8 m on 94, 1.5 m on 80). Fixed: styles ladder_narrow and revised ladder_centre / ladder_rails, profiles within 0.3 m.
- 89, 91: minor mouth carried a full new-paint give-way set; photo shows worn marks only. Fixed (unmarked set plus worn row, triangle only under 91).
- 80: registration put the far edge 3 m into the hedge. Fixed (dl 2.2, dh 0.35).

## Pass 2 (after the fixes, same cameras)
- 89 default corner (turn-in tight, opposite to 90, 91, 94): 2.1 m off. Kept as a typed override with reason in spec.json and FIT.md (1 of 3 lane photos disagrees).
- 89 and 91 approach curvature: measured (kap -6.59 and -3.19), kept; 78, 80, 81 straight kept (no gain).
- u2 kerb strips: verified tapering to a tip in u2_kerbed.png; test pins it.
- Tests re-based on rows or photo numbers (FIT.md); ladder rung test threshold fixed after the narrower ladder (0.5 m, not 1.0 m).

## Pass 3 (what a cold reader would still say)
- 78: render corner 1.3 m larger than the photo's (fit wants 13.0/9.6 and 10.4/6.9).
- 79: double give-way dashes read heavier than the photo.
- 91: render lane looks slightly wide.
- 94: ladder box length not separately measured (pitch and mark lengths kept from 80).
- 81 lower corner: trace doubtful (shadow); default sweep kept with IoU 0.849 gamma-lifted box, photo-only 42 m2 lies in the ghost island hatching.

## Residual
- 78 corner 1.3 m too large (one photo, shared row kept).
- 90 default corner trace RMS 1.6 m (free fit 0.62 m would need radii 9.3 / 48.7 m, not a rule).
- 79 give-way dashes heavier; 91 lane slightly wide; 94 ladder box length unmeasured.
- 81 ghost-island pocket and diagonal hatching: owned by the ghost-island round; roundabout items: roundabout3 / roundabout4 rounds.
- Ground, hedges, gravel verges and verge tracks: world cover, not the road builder.
- Whole-view IoUs of 78, 79, 91 are 0.5-0.6 mostly because verge tracks read as asphalt in the photo mask.
- MSVC build not run (disk full, the attempt failed); gcc only.
