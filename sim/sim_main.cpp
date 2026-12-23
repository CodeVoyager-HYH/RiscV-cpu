#include <memory>
#include "verilated.h"
#include "Vsmoke.h"


int main(int argc, char** argv) {
    auto contextp = std::make_unique<VerilatedContext>();
    contextp->commandArgs(argc, argv);

    auto top = std::make_unique<Vsmoke>(contextp.get());
    while (!contextp->gotFinish()) {
        top->eval();
    }
    top->final();

    return 0;
}