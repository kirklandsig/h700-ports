// New Super Mario Bros. Wii (SMNE01, revision 2) on gekko-recomp.
#include "aspect43.hpp"
#include "gcrt/frontend.hpp"
#include <cstdlib>
int main(int argc, char** argv) {
    nsmbw::init_options(argc, argv);
    gcrt::GameInfo game{};
    game.title = "New Super Mario Bros. Wii";
    game.efb_height = 456;
    game.controls = gcrt::Controls::remotes_sideways;
    game.dol_sha1 = "26c5fae84e9a43cf39f101265bf03589e85e3bec";   // the retrace wait below is this one's
    game.disc_name = "New Super Mario Bros. Wii, USA, revision 2";
    const char* rate = std::getenv("TEST_DRAW_RATE");
    game.draw_rate = rate ? unsigned(std::atoi(rate)) : 0;
    // EGG::AsyncDisplay::beginFrame's wait for the retrace.
    game.retrace_wait = 0x802BB6A4;
    game.configure_aspect = nsmbw::configure_aspect;
    game.patch_dol = nsmbw::patch_dol;
    game.patch_module = nsmbw::patch_module;
    game.retrace = nsmbw::on_retrace;
    return gcrt::run_frontend(game, argc, argv);
}
