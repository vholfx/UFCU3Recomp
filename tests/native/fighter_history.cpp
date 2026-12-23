#include "fighter_history.h"
#include <cassert>

using namespace ufc3_history;

int main() {
  History h;
  auto sample = [&](float tick, int red, int blue, int bottom = 1, bool paused = false, unsigned round = 0,
                    uint32_t first = 100) {
    auto pos = [](int n) { return Position{n, PositionName(n, n == 236 ? "M05" : "C07")}; };
    h.Update(1, round, tick, paused, {first, 200}, {301, 301}, {pos(red), pos(blue)},
             {bottom == 0 ? 1 : -1, bottom == 1 ? 0 : -1});
  };
  sample(1, 0, 0);
  auto& red = h.fighters[0];
  auto& blue = h.fighters[1];
  assert(blue.previous.code == -1 && blue.current.name == "Standing");
  assert(PositionName(202, "???").empty() && PositionName(5, "A00").empty());
  blue.Motion("00000", true, 0);
  blue.Motion("00000", true, 2);  // Connected variant.
  blue.Motion("00000", false, 0); // Blend.
  blue.Motion("AK012", true, 0);
  blue.Motion("00000", true, 0);
  assert(blue.moves[0] == "Jab" && blue.moves[1] == "Jab" && blue.moves[2].empty());
  assert(red.moves[0].empty());
  sample(2, 236, 236);
  blue.Motion("HR220", false, 10);
  red.Motion("HR220", true, 0);
  blue.Motion("HR220", true, 0);
  assert(blue.moves[0] == "Pull guard" && blue.moves[1] == "Jab" && red.moves[0].empty());
  sample(3, 236, 202);
  assert(red.current.name == "Sprawl" && blue.current.name == "Open Guard Clinch");
  sample(4, 202, 202);
  sample(5, 202, 202);
  assert(blue.previous.code == 236 && red.previous.code == 236 && red.role == "Top");
  for (int v : {2, 0, 0, 1}) blue.Motion("HB065", false, v);
  blue.Motion("28550", false, 0);
  blue.Motion("28550", false, 0);
  assert(blue.moves[1] == "Guard punch" && blue.moves[2] == "Close guard");
  assert(blue.moves[3] == "Pull guard" && blue.moves[4] == "Jab");
  sample(6, 202, 202, 0);
  assert(red.role == "Bottom" && blue.role == "Top" && blue.previous.code == 236);
  sample(7, -1, -1);
  assert(red.current.code == 202 && red.role.empty());
  sample(7, 0, 0, 0, true);
  assert(!h.live && red.current.code == 202 && !blue.moves[0].empty());
  sample(1, 0, 0);
  assert(h.live && blue.moves[0].empty() && blue.previous.code == -1);
  red.Motion("AK300", false, 0);
  red.Motion("AK100", false, 0);
  red.Motion("AK300", false, 0);
  assert(red.moves[0] == "Guard" && red.moves[1].empty());
  sample(2, 0, 0, 1, false, 1);
  assert(red.moves[0].empty());
  red.Motion("00104", true, 0);
  assert(red.moves[0] == "Punch 00104");
  sample(3, 0, 0, 1, false, 1, 300);
  assert(red.moves[0].empty());
}
