namespace acid::hardware
{
    class Relay
    {
    public:
        explicit Relay(uint8_t dataPin);

    public:
        void Set(bool active);

    private:
        uint8_t m_dataPin;
    };
}