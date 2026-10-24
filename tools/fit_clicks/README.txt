fit_clicks: finds click positions that reproduce a prototype screenshot's HUD numbers (m3ui-r3 phase 1b).
Build (from the repo root, gcc):
  g++ -std=c++20 -O2 -Isim_core/include -Ithird_party/clipper2/include -Ithird_party/nlohmann tools/fit_clicks/fit_clicks.cpp sim_core/libsim_core.a -o fit_clicks.exe
(link line may need the Clipper2 library from the same build dir as libsim_core.a).
Run:  fit_clicks.exe data c13|c15|c16|c17|c18|eval
Output: for each candidate the DrawSession HUD lines, so the numbers can be compared with the screenshot by eye.
