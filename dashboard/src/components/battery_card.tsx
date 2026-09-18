import { Info } from "@mui/icons-material";
import { Card, CardContent, IconButton, Typography, Box } from "@mui/material";
import { useId } from "react";

export interface BatteryData {
  id: number;
  voltage: number;
  percentage: number;
  status: BatteryStatus;
}

export type BatteryStatus =
  | "connected"
  | "charging"
  | "full"
  | "disconnected"
  | "error";

interface BatteryIconProps {
  percentage: number;
  voltage: number;
}

interface BatteryStatusProps {
  status: BatteryStatus;
}

function BatteryIcon({ percentage, voltage }: BatteryIconProps) {
  const clipId = useId();

  const battery = {
    x: 20,
    y: 30,
    width: 160,
    height: 110,
    borderWidth: 6,
  };

  const inner = {
    x: battery.x + battery.borderWidth / 2,
    y: battery.y + battery.borderWidth / 2,
    width: battery.width - battery.borderWidth,
    height: battery.height - battery.borderWidth,
  };

  const fill = Math.max(0, Math.min(100, percentage));
  const fillHeight = inner.height * (fill / 100);
  const fillY = inner.y + inner.height - fillHeight;

  return (
    <Box sx={{ width: "100%" }}>
      <svg viewBox="0 0 200 160" width="100%" style={{ display: "block" }}>
        <defs>
          <clipPath id={clipId}>
            <rect
              x={inner.x}
              y={inner.y}
              width={inner.width}
              height={inner.height}
              rx="7"
            />
          </clipPath>
        </defs>

        {/* Battery fill */}
        <rect
          x={inner.x}
          y={fillY}
          width={inner.width}
          height={fillHeight}
          fill="currentColor"
          clipPath={`url(#${clipId})`}
          opacity={0.2}
        />

        {/* Battery body */}
        <rect
          x={battery.x}
          y={battery.y}
          width={battery.width}
          height={battery.height}
          rx="10"
          fill="none"
          stroke="currentColor"
          strokeWidth={battery.borderWidth}
        />

        {/* Negative terminal */}
        <rect x="50" y="15" width="20" height="15" rx="3" fill="currentColor" />

        {/* Positive terminal */}
        <rect
          x="130"
          y="15"
          width="20"
          height="15"
          rx="3"
          fill="currentColor"
        />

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
    </Box>
  );
}

function BatteryStatus({ status }: BatteryStatusProps) {
  const statusText = {
    connected: "CONNECTED",
    charging: "CHARGING",
    full: "FULL",
    disconnected: "DISCONNECTED",
    error: "ERROR",
  }[status];

  return (
    <Typography
      variant="h6"
      sx={{
        fontWeight: 600,
        color: status === "error" ? "error.main" : "text.secondary",
      }}
    >
      {statusText}
    </Typography>
  );
}

export function BatteryCard({ battery }: { battery: BatteryData }) {
  return (
    <Card
      sx={{
        width: "23%",
        borderRadius: 3,
      }}
    >
      <CardContent>
        <BatteryIcon
          percentage={battery.percentage}
          voltage={battery.voltage}
        />

        <Box
          sx={{
            display: "flex",
            alignItems: "center",
            justifyContent: "space-between",
            gap: 1,
            mt: 1,
          }}
        >
          <Typography
            variant="h4"
            component="h3"
            sx={{
              fontWeight: 700,
              color: "primary.main",
            }}
          >
            #{battery.id}
          </Typography>

          <BatteryStatus status={battery.status} />

          <IconButton
            aria-label={`View information for battery ${battery.id}`}
            sx={{
              color: "primary.main",
            }}
          >
            <Info sx={{ fontSize: "2.5rem" }} />
          </IconButton>
        </Box>
      </CardContent>
    </Card>
  );
}
