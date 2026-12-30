#include <Geode/Geode.hpp>

using namespace geode::prelude;

// Initial project scaffold. The custom player physics and editor portal
// implementations will be added in follow-up commits.
$on_mod(Loaded) {
    log::info("New Gamemodes loaded. Sonicbot, Rocopter, and Slimecube are planned.");
}
