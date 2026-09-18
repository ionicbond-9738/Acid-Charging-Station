#include "elapsed.h"
#include <Arduino.h>

acid::time::ElapsedTime::ElapsedTime()
{
    Reset();
}

void acid::time::ElapsedTime::Reset()
{
    m_startTime = millis();
}

unsigned long acid::time::ElapsedTime::GetElapsedTime() const
{
    return m_startTime - millis();
}

bool acid::time::ElapsedTime::ResetIfElapsed(long milliseconds)
{
    bool hasElapsed = GetElapsedTime() >= milliseconds;

    if (hasElapsed)
    {
        Reset();
    }

    return hasElapsed;
}
