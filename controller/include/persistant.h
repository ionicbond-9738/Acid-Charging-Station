#pragma once
#include <stdint.h>

namespace acid::data
{
    void SaveData(uint8_t addr, uint8_t data);
    uint8_t LoadData(uint8_t addr);
}
