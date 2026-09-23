#pragma once

namespace acid::cereal
{
    void Begin();
    void Send(void *data);
    void *Read();
}
