#include <iostream>
#include <immintrin.h>

int main() {
    uint64_t a = 0x0F0F0F0F0F0F0F0F;
    uint64_t mask = 0x00FF00FF00FF00FF;
    uint64_t res = _pext_u64(a, mask); // 尝试使用BMI2指令
    std::cout << "PEXT result: " << std::hex << res << std::endl;
    return 0;
}