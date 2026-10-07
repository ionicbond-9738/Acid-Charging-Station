import {
  Box,
  Button,
  Dialog,
  DialogContent,
  DialogTitle,
  FormControl,
  IconButton,
  InputLabel,
  MenuItem,
  Select,
  Stack,
  Typography,
} from "@mui/material";
import { Close, FlashOn } from "@mui/icons-material";
import {
  LineChart,
  Line,
  XAxis,
  YAxis,
  Tooltip,
  CartesianGrid,
  ResponsiveContainer,
} from "recharts";
import { getPrecentage, stateData, type BatteryData } from "../battery";
import { BatteryIcon } from "./battery_icon";
import { BatteryStatus, ChargingState } from "../services/cereal";
import {
  estimateChargeTime,
  getEstimatePoints,
  type BatteryHistory,
} from "../services/charge_history.ts";

const TARGET_VOLTAGE = 13.2;

export function BatteryStateText({
  state,
  variant = "h6",
}: {
  state: ChargingState;
  variant?: "h1" | "h2" | "h3" | "h4" | "h5" | "h6";
}) {
  const data = stateData[state];
  return (
    <Typography
      variant={variant}
      sx={{
        fontWeight: 700,
        color: data.color,
        transition: "color 300ms ease",
      }}
    >
      {" "}
      {data.text}{" "}
    </Typography>
  );
}
export function BatteryDialog({
  battery,
  history,
  open,
  onClose,
  onForceCharge,
  onStatusChange,
}: {
  battery: BatteryData;
  history: BatteryHistory;
  open: boolean;
  onClose: () => void;
  onForceCharge: () => void;
  onStatusChange: (status: BatteryStatus) => void;
}) {
  const percentage = getPrecentage(battery.voltage);
  const statusColors: Record<BatteryStatus, string> = {
    [BatteryStatus.GOOD]: "#22c55e",
    [BatteryStatus.FAIR]: "#facc15",
    [BatteryStatus.BAD]: "#ef4444",
  };

  const estimatePoints = history
    ? getEstimatePoints(history.sessions, TARGET_VOLTAGE)
    : [];

  const currentEstimate = estimateChargeTime(estimatePoints, battery.voltage);

  const graphData =
    currentEstimate !== null
      ? Array.from({ length: 50 }, (_, index) => {
          const voltage =
            battery.voltage + ((TARGET_VOLTAGE - battery.voltage) * index) / 49;

          const remainingTime = estimateChargeTime(estimatePoints, voltage);

          if (remainingTime === null) {
            return null;
          }

          return {
            voltage,
            time: currentEstimate - remainingTime,
          };
        }).filter(
          (point): point is { voltage: number; time: number } => point !== null,
        )
      : [];

  const estimatedChargeTime = estimateChargeTime(
    estimatePoints,
    battery.voltage,
  ); // in minutes

  return (
    <Dialog
      open={open}
      onClose={onClose}
      fullWidth
      maxWidth="lg"
      slotProps={{
        paper: {
          sx: {
            width: "min(1500px, 95vw)",
            minHeight: "90%",
            borderRadius: 4,
            backgroundColor: "#111111",
            backgroundImage: "none",
            border: "1px solid rgba(255,255,255,0.08)",
            overflow: "hidden",
          },
        },
      }}
    >
      {" "}
      <DialogTitle sx={{ px: 5, py: 3.5 }}>
        {" "}
        <Box
          sx={{
            display: "flex",
            alignItems: "center",
            justifyContent: "space-between",
          }}
        >
          {" "}
          <Box>
            {" "}
            <Typography
              variant="h3"
              sx={{
                fontWeight: 700,
                fontSize: "2.5rem",
                letterSpacing: "-0.03em",
              }}
            >
              {" "}
              Battery #{battery.id}{" "}
            </Typography>{" "}
          </Box>{" "}
          <IconButton
            onClick={onClose}
            size="large"
            sx={{
              width: 56,
              height: 56,
              color: "text.secondary",
              "&:hover": {
                color: "text.primary",
                backgroundColor: "rgba(255,255,255,0.06)",
              },
            }}
          >
            {" "}
            <Close sx={{ fontSize: 34 }} />{" "}
          </IconButton>{" "}
        </Box>{" "}
      </DialogTitle>{" "}
      <DialogContent sx={{ p: 5 }}>
        {" "}
        <Box
          sx={{
            display: "grid",
            gridTemplateColumns: {
              xs: "1fr",
              md: "minmax(350px, 0.9fr) minmax(400px, 1.1fr)",
            },
            gap: 4,
          }}
        >
          {" "}
          {/* Battery visualization */}{" "}
          <Box
            sx={{
              minHeight: 500,
              display: "flex",
              flexDirection: "column",
              alignItems: "center",
              justifyContent: "center",
              borderRadius: 4,
              backgroundColor: "#181818",
              border: "1px solid rgba(255,255,255,0.06)",
              p: 5,
            }}
          >
            {" "}
            <Box sx={{ transform: "scale(1.35)", mb: 4 }}>
              {" "}
              <BatteryIcon
                percentage={percentage}
                voltage={battery.voltage}
                state={battery.state}
              />{" "}
            </Box>{" "}
            <Box sx={{ mt: 2, textAlign: "center" }}>
              {" "}
              <BatteryStateText state={battery.state} variant="h3" />{" "}
              <Typography
                variant="h6"
                sx={{ mt: 1, color: "text.secondary", fontWeight: 400 }}
              />{" "}
            </Box>{" "}
          </Box>{" "}
          {/* Information + controls */}{" "}
          <Stack spacing={1}>
            {/* Charge estimate graph */}{" "}
            <Box
              sx={{
                p: 3.5,
                borderRadius: 4,
                backgroundColor: "#181818",
                border: "1px solid rgba(255,255,255,0.06)",
              }}
            >
              {" "}
              <Typography
                variant="h6"
                sx={{ color: "text.secondary", mb: 2, fontWeight: 700 }}
              >
                {" "}
                Charge Time Estimate{" "}
                {estimatedChargeTime !== null && (
                  <Typography>
                    {Math.round(estimatedChargeTime / 60)} minutes
                  </Typography>
                )}
              </Typography>{" "}
              {estimatePoints.length >= 2 ? (
                <Box sx={{ width: "100%", height: 260 }}>
                  {" "}
                  <ResponsiveContainer width="100%" height="100%">
                    {" "}
                    <LineChart
                      data={graphData}
                      margin={{ top: 10, right: 15, bottom: 10, left: 10 }}
                    >
                      <CartesianGrid
                        stroke="rgba(255,255,255,0.08)"
                        vertical={false}
                      />

                      <XAxis
                        dataKey="time"
                        type="number"
                        domain={["dataMin", "dataMax"]}
                        tickFormatter={(value) =>
                          `${Math.round(Number(value) / 60)}m`
                        }
                        tick={{ fill: "#888" }}
                        axisLine={{ stroke: "rgba(255,255,255,0.12)" }}
                        tickLine={false}
                      />

                      <YAxis
                        dataKey="voltage"
                        type="number"
                        domain={[battery.voltage, TARGET_VOLTAGE]}
                        tickFormatter={(value) =>
                          `${Number(value).toFixed(1)}V`
                        }
                        tick={{ fill: "#888" }}
                        axisLine={false}
                        tickLine={false}
                      />

                      <Tooltip
                        contentStyle={{
                          backgroundColor: "#222",
                          border: "1px solid rgba(255,255,255,0.1)",
                          borderRadius: 8,
                        }}
                        labelFormatter={(value) =>
                          `Time remaining: ${Math.round(Number(value) / 60)} min`
                        }
                        formatter={(value) => [
                          `${Number(value).toFixed(2)} V`,
                          "Voltage",
                        ]}
                      />

                      <Line
                        type="monotone"
                        dataKey="voltage"
                        stroke="#ff66c4"
                        strokeWidth={3}
                        dot={false}
                        activeDot={{ r: 6 }}
                      />
                    </LineChart>
                  </ResponsiveContainer>{" "}
                </Box>
              ) : (
                <Box
                  sx={{
                    height: 220,
                    display: "flex",
                    alignItems: "center",
                    justifyContent: "center",
                  }}
                >
                  {" "}
                  <Typography color="text.secondary">
                    {" "}
                    Not enough charging history yet{" "}
                  </Typography>{" "}
                </Box>
              )}{" "}
              <Typography
                variant="body2"
                sx={{ mt: 1, color: "text.secondary", textAlign: "center" }}
              >
                {" "}
                Estimated time to {TARGET_VOLTAGE.toFixed(1)} V{" "}
              </Typography>{" "}
            </Box>{" "}
            {/* Status */}{" "}
            <Box
              sx={{
                p: 3.5,
                borderRadius: 4,
                backgroundColor: "#181818",
                border: "1px solid rgba(255,255,255,0.06)",
              }}
            >
              {" "}
              <Typography
                variant="h6"
                sx={{ color: "text.secondary", mb: 1.5, fontWeight: 700 }}
              >
                {" "}
                Battery Quality{" "}
              </Typography>{" "}
              <FormControl fullWidth size="small">
                {" "}
                <InputLabel sx={{ fontSize: "1.2rem" }}>
                  {" "}
                  Status{" "}
                </InputLabel>{" "}
                <Select
                  value={battery.status}
                  label="Status"
                  onChange={(event) =>
                    onStatusChange(event.target.value as BatteryStatus)
                  }
                  sx={{
                    minHeight: 64,
                    fontSize: "2rem",
                    borderRadius: 2,
                    color: statusColors[battery.status],
                    "& .MuiOutlinedInput-notchedOutline": {
                      borderColor: statusColors[battery.status],
                    },
                    "&:hover .MuiOutlinedInput-notchedOutline": {
                      borderColor: statusColors[battery.status],
                    },
                    "&.Mui-focused .MuiOutlinedInput-notchedOutline": {
                      borderColor: statusColors[battery.status],
                    },
                    "& .MuiSvgIcon-root": {
                      color: statusColors[battery.status],
                    },
                  }}
                >
                  {" "}
                  <MenuItem
                    value={BatteryStatus.GOOD}
                    sx={{
                      fontSize: "1.5rem",
                      py: 1.5,
                      color: statusColors[BatteryStatus.GOOD],
                    }}
                  >
                    {" "}
                    Good{" "}
                  </MenuItem>{" "}
                  <MenuItem
                    value={BatteryStatus.FAIR}
                    sx={{
                      fontSize: "1.5rem",
                      py: 1.5,
                      color: statusColors[BatteryStatus.FAIR],
                    }}
                  >
                    {" "}
                    Fair{" "}
                  </MenuItem>{" "}
                  <MenuItem
                    value={BatteryStatus.BAD}
                    sx={{
                      fontSize: "1.5rem",
                      py: 1.5,
                      color: statusColors[BatteryStatus.BAD],
                    }}
                  >
                    {" "}
                    Bad{" "}
                  </MenuItem>{" "}
                </Select>{" "}
              </FormControl>{" "}
            </Box>{" "}
            {/* Force charging */}{" "}
            <Box
              sx={{
                p: 3.5,
                borderRadius: 4,
                backgroundColor: "#181818",
                border: "1px solid rgba(255,255,255,0.06)",
              }}
            >
              {" "}
              <Button
                fullWidth
                variant="contained"
                size="large"
                startIcon={<FlashOn sx={{ fontSize: 28 }} />}
                onClick={onForceCharge}
                sx={{
                  minHeight: 68,
                  borderRadius: 2.5,
                  fontSize: "1.25rem",
                  fontWeight: 700,
                  textTransform: "none",
                }}
                disabled={battery.state != ChargingState.IDLE}
              >
                {" "}
                Force Charge{" "}
              </Button>{" "}
            </Box>{" "}
          </Stack>{" "}
        </Box>{" "}
      </DialogContent>{" "}
    </Dialog>
  );
}
