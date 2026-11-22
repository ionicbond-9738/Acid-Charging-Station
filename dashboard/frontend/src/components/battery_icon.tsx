import { useEffect, useId, useState } from "react";
import { stateData } from "../battery";
import { Box } from "@mui/material";
import ElectricBoltIcon from "@mui/icons-material/ElectricBolt";
import { ChargingState } from "../services/cereal";

export interface BatteryIconProps {
  percentage: number;
  voltage: number;
  state: ChargingState;
}

function useAnimatedNumber(target: number, duration = 500): number {
  const [value, setValue] = useState(target);

  useEffect(() => {
    const startValue = value;
    const difference = target - startValue;

    // Connecting or removing a battery changes the reading by volts, not by
    // noise. Snap to the real value instead of animating through a fake
    // mid-range voltage that looks like a partially charged battery.
    if (Math.abs(difference) < 0.001 || Math.abs(difference) >= 3) {
      setValue(target);
      return;
    }

    let frame: number;
    const startTime = performance.now();

    const animate = (time: number) => {
      const progress = Math.min((time - startTime) / duration, 1);
      const eased = 1 - Math.pow(1 - progress, 3);

      setValue(startValue + difference * eased);

      if (progress < 1) {
        frame = requestAnimationFrame(animate);
      } else {
        setValue(target);
      }
    };

    frame = requestAnimationFrame(animate);

    return () => cancelAnimationFrame(frame);
  }, [target, duration]);

  return value;
}

export function BatteryIcon({ percentage, voltage, state }: BatteryIconProps) {
  const clipId = useId();

  const [isHovered, setIsHovered] = useState(false);

  if (state == ChargingState.DISCONNECTED) {
    voltage = 0;
    percentage = 0;
  }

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

  const color = (stateData[state] ?? stateData[ChargingState.DISCONNECTED])
    .color;

  const animatedVoltage = useAnimatedNumber(voltage, 700);

  const [liquidPercentage, setLiquidPercentage] = useState(percentage);

  /*
   * Animate the actual battery level when the percentage changes.
   */
  useEffect(() => {
    const start = liquidPercentage;
    const difference = percentage - start;

    if (Math.abs(difference) < 0.01) {
      setLiquidPercentage(percentage);
      return;
    }

    let frame: number;
    const startTime = performance.now();
    const duration = 1000;

    const animate = (time: number) => {
      const progress = Math.min((time - startTime) / duration, 1);

      const eased =
        progress < 0.5
          ? 4 * progress * progress * progress
          : 1 - Math.pow(-2 * progress + 2, 3) / 2;

      /*
       * Small overshoot gives the liquid some inertia.
       */
      const overshoot = difference * 0.035 * Math.sin(progress * Math.PI);

      setLiquidPercentage(start + difference * eased + overshoot);

      if (progress < 1) {
        frame = requestAnimationFrame(animate);
      } else {
        setLiquidPercentage(percentage);
      }
    };

    frame = requestAnimationFrame(animate);

    return () => cancelAnimationFrame(frame);
  }, [percentage]);

  const fill = Math.max(0, Math.min(100, liquidPercentage));

  const fillHeight = inner.height * (fill / 100);
  const fillY = inner.y + inner.height - fillHeight;

  const isCharging = state === ChargingState.CHARGING;

  return (
    <Box
      sx={{
        width: "100%",
        cursor: "pointer",

        /*
         * Put the state color here so that changing states
         * smoothly transitions the entire SVG.
         */
        color,

        transform: isHovered ? "scale(1.03)" : "scale(1)",
        transition: "color 400ms ease, transform 180ms ease",
      }}
      onMouseEnter={() => setIsHovered(true)}
      onMouseLeave={() => setIsHovered(false)}
    >
      <svg
        viewBox="0 0 200 160"
        width="100%"
        style={{
          display: "block",
          overflow: "visible",
        }}
      >
        <defs>
          {/* ================= CLIP ================= */}

          <clipPath id={clipId}>
            <rect
              x={inner.x}
              y={inner.y}
              width={inner.width}
              height={inner.height}
              rx="7"
            />
          </clipPath>

          {/* ================= LIQUID SHINE ================= */}

          <linearGradient id={`${clipId}-shine`} x1="0" y1="0" x2="1" y2="0">
            <stop offset="0%" stopColor="white" stopOpacity="0" />

            <stop offset="45%" stopColor="white" stopOpacity="0" />

            <stop
              offset="50%"
              stopColor="white"
              stopOpacity={isHovered ? "0.2" : "0.12"}
            />

            <stop offset="55%" stopColor="white" stopOpacity="0" />

            <stop offset="100%" stopColor="white" stopOpacity="0" />

            <animateTransform
              attributeName="gradientTransform"
              type="translate"
              from="-1 0"
              to="1 0"
              dur="4s"
              repeatCount="indefinite"
            />
          </linearGradient>

          {/* ================= HOVER GLOW ================= */}

          <filter
            id={`${clipId}-glow`}
            x="-50%"
            y="-50%"
            width="200%"
            height="200%"
          >
            <feGaussianBlur
              stdDeviation={isHovered ? "4" : "0"}
              result="blur"
            />

            <feMerge>
              <feMergeNode in="blur" />
              <feMergeNode in="SourceGraphic" />
            </feMerge>
          </filter>
        </defs>

        {/* ================= LIQUID ================= */}

        <g clipPath={`url(#${clipId})`}>
          {/* Main liquid body */}

          <rect
            x={inner.x}
            y={fillY}
            width={inner.width}
            height={inner.height - (fillY - inner.y)}
            fill="currentColor"
            opacity={isHovered ? 0.28 : 0.2}
            style={{
              transition: "opacity 250ms ease",
            }}
          />

          {/* ================= CHARGING ANIMATION ================= */}

          <g
            style={{
              opacity: isCharging ? 1 : 0,
              transition: "opacity 500ms ease",
              pointerEvents: "none",
            }}
          >
            {/* ================= MAIN LIQUID SURFACE ================= */}

            <path
              fill="currentColor"
              opacity={isHovered ? 0.32 : 0.2}
              d={`
                M ${inner.x - 10} ${fillY}

                C
                  ${inner.x + 15} ${fillY - 3}
                  ${inner.x + 30} ${fillY + 3}
                  ${inner.x + 55} ${fillY}

                S
                  ${inner.x + 95} ${fillY - 3}
                  ${inner.x + 120} ${fillY}

                S
                  ${inner.x + 155} ${fillY + 3}
                  ${inner.x + inner.width + 10} ${fillY}

                L ${inner.x + inner.width + 10}
                  ${inner.y + inner.height}

                L ${inner.x - 10}
                  ${inner.y + inner.height}

                Z
              `}
            >
              <animateTransform
                attributeName="transform"
                type="translate"
                values="
                  -8 0;
                  4 1;
                  -5 -1;
                  8 0;
                  -8 0
                "
                dur="6s"
                repeatCount="indefinite"
                calcMode="spline"
                keySplines="
                  .4 0 .6 1;
                  .4 0 .6 1;
                  .4 0 .6 1;
                  .4 0 .6 1
                "
              />
            </path>

            {/* ================= SECONDARY WAVE ================= */}

            <path
              fill="currentColor"
              opacity={isHovered ? 0.11 : 0.07}
              d={`
                M ${inner.x - 20} ${fillY + 3}

                C
                  ${inner.x + 20} ${fillY - 1}
                  ${inner.x + 45} ${fillY + 6}
                  ${inner.x + 75} ${fillY + 2}

                S
                  ${inner.x + 125} ${fillY - 2}
                  ${inner.x + inner.width + 20} ${fillY + 3}

                L ${inner.x + inner.width + 20}
                  ${inner.y + inner.height}

                L ${inner.x - 20}
                  ${inner.y + inner.height}

                Z
              `}
            >
              <animateTransform
                attributeName="transform"
                type="translate"
                values="
                  10 0;
                  -5 1;
                  10 0
                "
                dur="8s"
                repeatCount="indefinite"
              />
            </path>

            {/* ================= MOVING REFLECTION ================= */}

            <rect
              x={inner.x - inner.width}
              y={fillY}
              width={inner.width}
              height={fillHeight}
              fill={`url(#${clipId}-shine)`}
              opacity={isHovered ? 1 : 0.8}
              style={{
                transition: "opacity 250ms ease",
              }}
            >
              <animateTransform
                attributeName="transform"
                type="translate"
                from="0 0"
                to={`${inner.width * 2} 0`}
                dur="5s"
                repeatCount="indefinite"
              />
            </rect>
          </g>
        </g>

        {/* ================= BATTERY BODY ================= */}

        <rect
          x={battery.x}
          y={battery.y}
          width={battery.width}
          height={battery.height}
          rx="10"
          fill="none"
          stroke="currentColor"
          strokeWidth={isHovered ? 7 : battery.borderWidth}
          filter={isHovered ? `url(#${clipId}-glow)` : undefined}
          style={{
            transition: "stroke-width 200ms ease, filter 250ms ease",
          }}
        />

        {/* ================= NEGATIVE TERMINAL ================= */}

        <rect
          x="50"
          y="15"
          width="20"
          height="15"
          rx="3"
          fill="currentColor"
          style={{
            transformBox: "fill-box",
            transformOrigin: "center",
            transition: "transform 180ms ease",
            transform: isHovered ? "translateY(-2px)" : "translateY(0)",
          }}
        />

        {/* ================= POSITIVE TERMINAL ================= */}

        <rect
          x="130"
          y="15"
          width="20"
          height="15"
          rx="3"
          fill="currentColor"
          style={{
            transformBox: "fill-box",
            transformOrigin: "center",
            transition: "transform 180ms ease",
            transform: isHovered ? "translateY(-2px)" : "translateY(0)",
          }}
        />

        {/* ================= VOLTAGE ================= */}

        <text
          x="100"
          y="82"
          textAnchor="middle"
          dominantBaseline="middle"
          fontSize="28"
          fontWeight="bold"
          fill="currentColor"
          style={{
            transformBox: "fill-box",
            transformOrigin: "center",
            transform: isHovered ? "translateY(-2px)" : "translateY(0)",
            transition: "transform 200ms ease",
          }}
        >
          {voltage === 0 ? "--" : `${animatedVoltage.toFixed(2)}V`}
        </text>

        {/* ================= CHARGING BOLT ================= */}

        <foreignObject
          x="86"
          y="102"
          width="28"
          height="28"
          style={{
            opacity: isCharging ? 1 : 0,
            transform: isCharging ? "scale(1)" : "scale(0.6)",
            transformOrigin: "100px 116px",
            transition: "opacity 350ms ease, transform 350ms ease",
            pointerEvents: "none",
          }}
        >
          <Box
            sx={{
              width: "100%",
              height: "100%",
              display: "flex",
              alignItems: "center",
              justifyContent: "center",
              color: "inherit",

              animation: isCharging
                ? "battery-pulse 1.8s infinite ease-in-out"
                : "none",

              "@keyframes battery-pulse": {
                "0%, 100%": {
                  opacity: 0.5,
                  transform: "scale(0.95)",
                },
                "50%": {
                  opacity: 1,
                  transform: "scale(1.1)",
                },
              },
            }}
          >
            <ElectricBoltIcon
              sx={{
                fontSize: "24px",
                color: "inherit",
              }}
            />
          </Box>
        </foreignObject>
      </svg>
    </Box>
  );
}

export interface BatteryAlertIconProps {
  size?: number;
}

export function BatteryAlertIcon({ size = 160 }: BatteryAlertIconProps) {
  const [isHovered, setIsHovered] = useState(false);

  const battery = {
    x: 20,
    y: 30,
    width: 160,
    height: 110,
    borderWidth: 6,
  };

  return (
    <Box
      sx={{
        width: size,
        height: size * 0.8,
        mx: "auto",
        cursor: "pointer",
        transform: isHovered ? "scale(1.03)" : "scale(1)",
        transition: "transform 180ms ease",
      }}
      onMouseEnter={() => setIsHovered(true)}
      onMouseLeave={() => setIsHovered(false)}
    >
      <svg
        viewBox="0 0 200 160"
        width="100%"
        height="100%"
        style={{
          display: "block",
          color: "inherit",
          overflow: "visible",
        }}
      >
        <defs>
          <filter
            id="battery-alert-glow"
            x="-50%"
            y="-50%"
            width="200%"
            height="200%"
          >
            <feGaussianBlur stdDeviation={isHovered ? 4 : 0} result="blur" />

            <feMerge>
              <feMergeNode in="blur" />
              <feMergeNode in="SourceGraphic" />
            </feMerge>
          </filter>
        </defs>

        {/* BATTERY BODY */}

        <rect
          x={battery.x}
          y={battery.y}
          width={battery.width}
          height={battery.height}
          rx="10"
          fill="none"
          stroke="currentColor"
          strokeWidth={isHovered ? 7 : battery.borderWidth}
          filter={isHovered ? "url(#battery-alert-glow)" : undefined}
          style={{
            transition: "stroke-width 200ms ease, filter 250ms ease",
          }}
        />

        {/* NEGATIVE TERMINAL */}

        <rect
          x="50"
          y="15"
          width="20"
          height="15"
          rx="3"
          fill="currentColor"
          style={{
            transformBox: "fill-box",
            transformOrigin: "center",
            transition: "transform 180ms ease",
            transform: isHovered ? "translateY(-2px)" : "translateY(0)",
          }}
        />

        {/* POSITIVE TERMINAL */}

        <rect
          x="130"
          y="15"
          width="20"
          height="15"
          rx="3"
          fill="currentColor"
          style={{
            transformBox: "fill-box",
            transformOrigin: "center",
            transition: "transform 180ms ease",
            transform: isHovered ? "translateY(-2px)" : "translateY(0)",
          }}
        />

        {/* WARNING */}

        <g
          style={{
            transformBox: "fill-box",
            transformOrigin: "center",
            transform: isHovered ? "scale(1.04)" : "scale(1)",
            transition: "transform 180ms ease",
          }}
        >
          <path
            d="
              M 100 48
              L 136 108
              Q 139 114 132 114
              L 68 114
              Q 61 114 64 108
              Z
            "
            fill="currentColor"
            opacity={isHovered ? 0.28 : 0.2}
            style={{
              transition: "opacity 180ms ease",
            }}
          />

          <path
            d="
              M 100 48
              L 136 108
              Q 139 114 132 114
              L 68 114
              Q 61 114 64 108
              Z
            "
            fill="none"
            stroke="currentColor"
            strokeWidth="5"
            strokeLinejoin="round"
          />

          {/* EXCLAMATION MARK */}

          <line
            x1="100"
            y1="68"
            x2="100"
            y2="91"
            stroke="currentColor"
            strokeWidth="6"
            strokeLinecap="round"
          />

          <circle cx="100" cy="102" r="3.5" fill="currentColor" />
        </g>
      </svg>
    </Box>
  );
}
