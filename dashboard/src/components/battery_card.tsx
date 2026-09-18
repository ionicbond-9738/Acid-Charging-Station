import { Card, CardContent } from "@mui/material";

interface BatteryIconProps {
  percentage: number;
  voltage: number;
}

export function BatteryIcon({ percentage, voltage }: BatteryIconProps) {
  const batteryX = 20;
  const batteryY = 30;
  const batteryWidth = 160;
  const batteryHeight = 110;
  const borderWidth = 6;

  const innerX = batteryX + borderWidth / 2;
  const innerY = batteryY + borderWidth / 2;
  const innerWidth = batteryWidth - borderWidth;
  const innerHeight = batteryHeight - borderWidth;

  const fill = Math.max(0, Math.min(100, percentage));
  const fillHeight = innerHeight * (fill / 100);
  const fillY = innerY + innerHeight - fillHeight;

  return (
    <svg viewBox="0 0 200 160" width="100%" height="100%">
      <defs>
        <clipPath id="batteryClip">
          <rect
            x={innerX}
            y={innerY}
            width={innerWidth}
            height={innerHeight}
            rx="7"
          />
        </clipPath>
      </defs>

      {/* Battery fill */}
      <rect
        x={innerX}
        y={fillY}
        width={innerWidth}
        height={fillHeight}
        fill="currentColor"
        clipPath="url(#batteryClip)"
        opacity={0.2}
      />

      {/* Battery body */}
      <rect
        x={batteryX}
        y={batteryY}
        width={batteryWidth}
        height={batteryHeight}
        rx="10"
        fill="none"
        stroke="currentColor"
        strokeWidth={borderWidth}
      />

      {/* Negative terminal */}
      <rect x="50" y="15" width="20" height="15" rx="3" fill="currentColor" />

      {/* Positive terminal */}
      <rect x="130" y="15" width="20" height="15" rx="3" fill="currentColor" />

      {/* Voltage */}
      <text
        x="100"
        y="85"
        textAnchor="middle"
        dominantBaseline="middle"
        fontSize="28"
        fontWeight="bold"
        fill="currentColor"
      >
        {voltage.toFixed(2)}V
      </text>
    </svg>
  );
}

export function BatteryCard({
  batteryData,
}: {
  batteryData: BatteryIconProps;
}) {
  return (
    <Card
      sx={{
        width: "23%",
        height: "23%",
        borderRadius: 3,
      }}
    >
      <CardContent>
        <BatteryIcon
          percentage={batteryData.percentage}
          voltage={batteryData.voltage}
        />
        <div className="flex-row flex gap-4">
          <h3 color="primary" className="text-5xl">
            #ID
          </h3>
          <h3 color="primary" className="text-5xl">
            CHARGING
          </h3>
        </div>
      </CardContent>
    </Card>
  );
}
