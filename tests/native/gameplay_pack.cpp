// Link as the console entry point with the game's objects. Run from the repo root
// once per mode (stock, gloves, bare) since the pack and hands latch at startup.
#undef NDEBUG
#include <rex/cvar.h>
#include <rex/ppc/context.h>
#include <windows.h>
#include "native/ufc_settings_file.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <string_view>

void ufc3_bk_glove(PPCRegister&);
void ufc3_cut_meter(PPCRegister&, PPCRegister&);
void ufc3_blood_level(PPCRegister&, PPCRegister&, PPCRegister&);
REX_EXTERN(sub_82C72858);
REX_EXTERN(sub_82C71A70);

int main(int argc, char** argv) {
  assert(argc == 2);
  const std::string_view mode = argv[1];
  const bool pack = mode != "stock", bare = mode == "bare";
  assert(!pack || bare || mode == "gloves");
  using namespace rex::cvar;
  assert(SetFlagByName("mods_root", "packs/gameplay/mods"));
  assert(SetFlagByName("mods_enabled", pack ? "true" : "false"));
  assert(SetFlagByName("ufc3_bare_knuckle", mode == "gloves" ? "off" : "bare"));
  assert(SetFlagByName("ufc3_rematch_clear", "false"));  // No live match clock.
  assert(GetFlagByName("ufc3_disable_blood") == "false");
  PPCRegister glove{}, zone{}, dmg{}, meter{}, level{};
  glove.u64 = 1;
  ufc3_bk_glove(glove);
  assert(glove.u64 == (bare ? 0 : 1));
  auto file = std::filesystem::temp_directory_path() / ("ufc3-blood-" + std::to_string(GetCurrentProcessId()) + ".toml");
  assert(!exists(file));
  for (bool disable : {false, true, false}) {
    ufc3_settings_menu::toml_lines::Lines settings;
    std::string error;
    assert(settings.Load(file));
    settings.Set("ufc3_disable_blood", disable ? "true" : "false");
    assert(settings.Save(file, &error));
    LoadConfig(file);
    assert(GetFlagByName("ufc3_disable_blood") == (disable ? "true" : "false"));
    meter.f64 = 1.0;
    level.f64 = 0.5;
    ufc3_cut_meter(meter, zone);
    ufc3_blood_level(level, dmg, zone);
    const double rate = !pack ? 1.0 : (bare ? 5.0 : 2.5);
    assert(meter.f64 == (pack && disable ? 0.0 : rate));
    assert((level.f64 == 0.0) == (pack && disable));

    // A blocked strike returns after the guest stack write. Disabled cuts skip even that write.
    for (auto cut : {sub_82C72858, sub_82C71A70}) {
      PPCContext ctx{};
      std::array<uint8_t, 1024> memory{};
      ctx.r1.u32 = memory.size();
      ctx.r5.u32 = 32;
      memory[ctx.r5.u32 + 100] = 1;
      const auto before = memory;
      cut(ctx, memory.data());
      assert((memory == before) == (pack && disable));
    }
  }
  assert(remove(file));
  puts("Gameplay pack checks passed");
}
