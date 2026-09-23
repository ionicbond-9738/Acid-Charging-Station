#pragma once

namespace acid::time
{
    class ElapsedTime
    {
    public:
        ElapsedTime();

    public:
        void Reset();

        unsigned long GetElapsedTime() const;
        bool ResetIfElapsed(unsigned long milliseconds);

    private:
        unsigned long m_startTime{0};
    };
}
