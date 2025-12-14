#define VERILATE_TESTBENCH

#include <cstdlib>
#include <iostream>
#include <sys/stat.h>
#include <verilated.h>
#include <verilated_vcd_c.h>
#include "Vtb_higgs_top.h"
#include "Vtb_higgs_top__Syms.h"
#include "cpp_utils.hpp"

#define RESET MIB_MASTER_RESET
#include "higgs_helper.hpp"
#include "atan_check.hpp"

VerilatedVcdC* tfp = nullptr;
Vtb_higgs_top* top = new Vtb_higgs_top;
uint64_t main_time = 0;

double sc_time_stamp() {
    return main_time;
}

int main(int argc, char** argv, char** env) {
    STANDARD_TB_START();
    HiggsHelper<Vtb_higgs_top> t(top, &main_time, tfp);
    srand(1);
    preReset(top);
    t.reset(40);
    postReset(top);
    t.tick(500 * 500);
    t.allStreamDump();

    const auto& results = t.outs["ringbusout"]->data;
    const unsigned iterations[] = {4, 8, 10, 12, 14, 15};
    const uint32_t inputs[] = {
        0x00007fff, 0x7fff7fff, 0x7fff0000, 0x7fff8000,
        0x00008000, 0x80008000, 0x80000000, 0x80007fff
    };
    bool passed = results.size() == 15;
    if (!passed) {
        std::cerr << "Expected 15 vectoring report words, received "
                  << results.size() << '\n';
    } else {
        for (unsigned i = 0; i < 6; i++) {
            passed = check_atan(0x80008000, results[i], iterations[i]) && passed;
        }
        if (results[6] != 15) {
            std::cerr << "Missing vectoring iteration marker\n";
            passed = false;
        }
        for (unsigned i = 0; i < 8; i++) {
            passed = check_atan(inputs[i], results[i + 7], 15) && passed;
        }
        if (results[0] == results[5]) {
            std::cerr << "Changing the ATAN iteration operand had no effect\n";
            passed = false;
        }
    }
    if (passed) {
        std::cout << "PASS: ATAN iteration sweep and eight directions on CS20 q-engine\n";
    }

    top->final();
    if (tfp) {
        tfp->close();
    }
    delete top;
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
