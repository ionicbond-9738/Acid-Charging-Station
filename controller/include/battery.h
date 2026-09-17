namespace acid::hardware
{
    class Battery
    {
    public:
        explicit Battery(uint8_t id, uint8_t measurePin);


        float GetLastVoltage() const;
        float Measure();
        uint8_t GetID() const;
        float GetWeight();
        bool IsCharged();
        void SetStatus(BatteryStatus status);
        BatteryStatus GetStatus();
    private:
        float m_lastVoltage;
        uint8_t m_id, m_measurePin;
        BatteryStatus m_status;

    };
    
    struct BatteryStatus
    {
    public:
        float weight;
    };
    
    static BatteryStatus GOOD{1};
    static BatteryStatus FAIR{0.5};
    static BatteryStatus BAD{0.25};
}