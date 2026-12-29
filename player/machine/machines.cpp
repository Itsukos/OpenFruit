// Which machines we have.
#include "machine.h"
std::unique_ptr<Machine> make_machine(const Game &game, std::string &why) {
    if (game.system == "MPU4") return make_mpu4(game);
    if (game.system == "MPU4VIDEO") return make_mpu4_video(game);
    if (game.system == "MPU4PLASMA") return make_mpu4_plasma(game);
    if (game.system == "PLUTO5") return make_pluto5(game);
    if (game.system == "M1VIDEO") return make_m1_video(game);
    if (game.system == "ACEVIDEO") return make_ace_video(game);
    if (game.system == "PCLMAXI") return make_pcl_maxi(game);
    if (game.system == "MPU5") return make_mpu5(game);
    if (game.system == "SCORPION4") return make_scorpion4(game);
    if (game.system == "SCORPION5" || game.system == "ADDER5") return make_scorpion5(game);
    if (game.system == "EPOCH") return make_epoch(game);
    if (game.system == "IMPACT") return make_impact(game);
    if (game.system == "MPS2") return make_mps2(game);
    if (game.system == "SCORPION2") return make_scorpion2(game);
    if (game.system == "SCORPION1") return make_scorpion1(game);
    if (game.system == "SYSTEM80") return make_system80(game);
    if (game.system == "SRU") return make_sru(game);
    if (game.system == "SYS5") return make_system5(game);
    if (game.system == "ASTRASYSA1") return make_astra1(game);
    if (game.system == "ELECTROCOIN") return make_electrocoin(game);
    if (game.system == "SYS1") return make_ace1(game);
    if (game.system == "spACE") return make_space(game);
    if (game.system == "SYS85") return make_system85(game);
    if (game.system == "MMM") return make_mmm(game);
    if (game.system == "SYS83") return make_system83(game);
    if (game.system == "PHOENIX" || game.system == "PHOENIX2") return make_phoenix(game);
    if (game.system == "MPU2") return make_mpu2(game);
    if (game.system == "BLACKBOX") return make_blackbox(game);
    if (game.system == "MPU3") return make_mpu3(game);
    if (game.system == "M1AB") return make_m1(game);
    if (game.system == "PROCONN") return make_proconn(game);
    if (game.system == "INDER") return make_inder(game);
    if (game.system == "COINMASTER") return make_coinmaster(game);
    if (game.system == "ELECTRO") return make_electro(game);
    if (game.system == "IGTS+") return make_igt_splus(game);
    if (game.system == "IGTS2000") return make_igt_s2000(game);
    if (game.system == "MACH2000A") return make_mach2000a(game);
    if (game.system == "MACH2000E" || game.system == "MACH2000S") return make_mach2000e(game);
    why = game.system.empty() ? "The game does not say which machine it is for." : "This game is for the machine \"" + game.system + "\". OpenFruit has no board for it yet."; return nullptr;
}
