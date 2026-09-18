import { Info } from "@mui/icons-material";
import { Card, CardContent, IconButton, Typography, Box } from "@mui/material";
import { useEffect, useId, useState } from "react";

export interface BatteryData {
  id: number;
  voltage: number;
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
  status: BatteryStatus;
}

interface BatteryStatusProps {
  status: BatteryStatus;
}

const statusData: Record<
  BatteryStatus,
  {
    text: string;
    color: string;
  }
> = {
  connected: {
    text: "CONNECTED",
    color: "#60a5fa",
  },
  charging: {
    text: "CHARGING",
    color: "#facc15",
  },
  full: {
    text: "FULL",
    color: "#22c55e",
  },
  disconnected: {
    text: "DISCONNECTED",
    color: "#94a3b8",
  },
  error: {
    text: "ERROR",
    color: "#ef4444",
  },
};

function useAnimatedNumber(target: number, duration: number = 500): number {
  const [value, setValue] = useState(target);

  useEffect(() => {
    const startValue = value;
    const difference = target - startValue;

    if (Math.abs(difference) < 0.001) {
      setValue(target);
      return;
    }

    let animationFrame: number;
    const startTime = performance.now();

    const animate = (currentTime: number) => {
      const elapsed = currentTime - startTime;
      const progress = Math.min(elapsed / duration, 1);

      // Smooth ease-out
      const easedProgress = 1 - Math.pow(1 - progress, 3);

      setValue(startValue + difference * easedProgress);

      if (progress < 1) {
        animationFrame = requestAnimationFrame(animate);
      } else {
        setValue(target);
      }
    };

    animationFrame = requestAnimationFrame(animate);

    return () => cancelAnimationFrame(animationFrame);
  }, [target]);

  return value;
}

function BatteryIcon({ percentage, voltage, status }: BatteryIconProps) {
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

  const color = statusData[status].color;

  const animatedVoltage = useAnimatedNumber(voltage, 700);

  const [liquidPercentage, setLiquidPercentage] = useState(percentage);
  const [waveAmplitude, setWaveAmplitude] = useState(0);
  const [animationKey, setAnimationKey] = useState(0);

  useEffect(() => {
    const startPercentage = liquidPercentage;
    const difference = percentage - startPercentage;

    if (Math.abs(difference) < 0.01) {
      return;
    }

    setAnimationKey((key) => key + 1);

    let frame: number;
    const startTime = performance.now();

    const duration = 900;

    const animate = (time: number) => {
      const elapsed = time - startTime;
      const progress = Math.min(elapsed / duration, 1);

      /*
       * Spring-like movement.
       *
       * The liquid overshoots the target and then settles.
       */
      const damping = Math.exp(-5 * progress);
      const oscillation = Math.cos(progress * Math.PI * 3);

      const overshoot = difference * 0.08 * (1 - damping) * oscillation;

      const easedProgress = 1 - Math.pow(1 - progress, 3);

      const value = startPercentage + difference * easedProgress + overshoot;

      setLiquidPercentage(value);

      /*
       * Wave gets stronger during the movement and
       * disappears as the liquid settles.
       */
      const wave = Math.sin(progress * Math.PI) * 5 * (1 - progress);

      setWaveAmplitude(wave);

      if (progress < 1) {
        frame = requestAnimationFrame(animate);
      } else {
        setLiquidPercentage(percentage);
        setWaveAmplitude(0);
      }
    };

    frame = requestAnimationFrame(animate);

    return () => cancelAnimationFrame(frame);
  }, [percentage]);

  const fill = Math.max(0, Math.min(100, liquidPercentage));

  const fillHeight = inner.height * (fill / 100);
  const fillY = inner.y + inner.height - fillHeight;

  /*
   * Create a curved liquid surface.
   *
   * Instead of:
   *
   * ─────────────
   *
   * we get:
   *
   *    ~~~~~~~~
   *  ~~~~~~~~~~~
   */
  const wave = waveAmplitude;

  const path = `
    M ${inner.x} ${fillY + wave}
    Q ${inner.x + inner.width * 0.25} ${fillY - wave}
      ${inner.x + inner.width * 0.5} ${fillY}
    Q ${inner.x + inner.width * 0.75} ${fillY + wave}
      ${inner.x + inner.width} ${fillY - wave}
    L ${inner.x + inner.width} ${inner.y + inner.height}
    L ${inner.x} ${inner.y + inner.height}
    Z
  `;

  return (
    <Box
      sx={{
        width: "100%",
      }}
    >
      <svg
        viewBox="0 0 200 160"
        width="100%"
        style={{
          display: "block",
          color,
        }}
      >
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

        {/* Liquid */}
        <path
          key={animationKey}
          d={path}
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
          y="82"
          textAnchor="middle"
          dominantBaseline="middle"
          fontSize="28"
          fontWeight="bold"
          fill="currentColor"
        >
          {animatedVoltage.toFixed(2)}V
        </text>

        {/* Charging indicator */}
        {status === "charging" && (
          <text
            x="100"
            y="115"
            textAnchor="middle"
            dominantBaseline="middle"
            className="select-none"
            fontSize="28"
            fontWeight="bold"
            fill="currentColor"
            style={{
              transformBox: "fill-box",
              transformOrigin: "center",
              animation: "chargingPulse 1.2s ease-in-out infinite",
            }}
          >
            ⚡
          </text>
        )}
      </svg>
    </Box>
  );
}

function BatteryStatus({ status }: BatteryStatusProps) {
  const data = statusData[status];

  return (
    <Typography
      variant="h6"
      sx={{
        fontWeight: 600,
        color: data.color,
        transition: "color 300ms ease",
      }}
    >
      {data.text}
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
          percentage={(battery.voltage / 13) * 100}
          voltage={battery.voltage}
          status={battery.status}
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
