// svr2007-nx (2026-12-26): this game's own rows on the game menu's Settings tab (hold -), before the base's.
#include "game_menu.h"

namespace {
void Rows(std::vector<blur::GameMenuDialog::Setting>& settings, int, const std::string&) {
  blur::GameMenuDialog::Setting blur_row;
  blur_row.label = "Background blur";
  blur_row.key = "svr_depth_of_field";
  blur_row.help = "Off keeps the crowd and the arena behind the wrestlers sharp. On blurs them, as on the Xbox 360.";
  blur_row.always_in_file = false;
  blur_row.choices = {{"Off", "false", "false"}, {"On", "true", "true"}};
  settings.insert(settings.begin(), blur_row);
  blur::GameMenuDialog::Setting speed_row;
  speed_row.label = "Keep game speed";
  speed_row.key = "svr_keep_speed";
  speed_row.help = "On: when the console cannot draw every frame, matches and entrances skip a picture and keep their speed. "
                   "Off: they slow down.";
  speed_row.always_in_file = false;
  speed_row.choices = {{"Off", "false", "false"}, {"On", "true", "true"}};
  settings.insert(settings.begin(), speed_row);
  blur::GameMenuDialog::Setting aniso_row;
  aniso_row.label = "Texture filtering";
  aniso_row.key = "renut_anisotropic_filtering";
  aniso_row.help = "Anisotropic filtering: the mat, the floor and the ramp stay sharp when seen at a low angle. Higher is sharper "
                   "and costs graphics time. Game: as on the Xbox 360.";
  aniso_row.always_in_file = false;
  aniso_row.choices = {{"Game", "Game", "\"Game\""}, {"2x", "2x", "\"2x\""}, {"4x", "4x", "\"4x\""}, {"8x", "8x", "\"8x\""},
                       {"16x", "16x", "\"16x\""}};
  settings.insert(settings.begin(), aniso_row);
  blur::GameMenuDialog::Setting pyro_row;
  pyro_row.label = "Pyro resolution";
  pyro_row.key = "svr_particle_half";
  pyro_row.help = "Half: large pyro and smoke effects are drawn softer, which keeps entrances fast. Full: always sharp, slower.";
  pyro_row.always_in_file = false;
  pyro_row.choices = {{"Full", "0", "0"}, {"Half", "1", "1"}};
  settings.insert(settings.begin(), pyro_row);
}
const bool g_set = (blur::SetGameMenuRows(&Rows), true);
}  // namespace
