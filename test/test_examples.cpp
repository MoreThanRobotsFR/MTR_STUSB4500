// Exécute setup() d'un exemple : la renégociation doit être unique et venir après tous les réglages.
// Compiler avec -DEXAMPLE_INO='"../examples/simple_example/simple_example.ino"'
#include <Arduino.h>
#include <cstdio>
#include <vector>
#include EXAMPLE_INO

int main() {
    setup();
    std::vector<std::vector<uint8_t>> writes;
    for (const auto& e : Wire.log) {
        if (e.type == TwoWireTxLog::END_TX && e.sendStop) writes.push_back(e.data);
    }
    int resets = 0;
    for (const auto& w : writes) {
        if (w[0] == 0x51 || w[0] == 0x1A) ++resets;
    }
    const size_t n = writes.size();
    const bool ok = n > 2 && resets == 2
        && writes[n - 2] == std::vector<uint8_t>{0x51, 0x0D}
        && writes[n - 1] == std::vector<uint8_t>{0x1A, 0x26};
    std::printf("%s   %s : une renégociation, à la fin de setup()\n", ok ? "OK" : "FAIL", EXAMPLE_INO);
    return ok ? 0 : 1;
}
