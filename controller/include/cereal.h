#pragma once

#include <vector>

namespace acid::cereal
{
    using byte = uint8_t;
    
    void Begin();
    void Send(byte data[]);
    std::vector<byte> Read();
}
