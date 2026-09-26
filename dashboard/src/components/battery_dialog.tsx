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

import { getPrecentage, stateData, type BatteryData } from "../battery";
import { BatteryIcon } from "./battery_icon";
import { BatteryStatus, ChargingState } from "../services/cereal";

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
      {data.text}
    </Typography>
  );
}

export function BatteryDialog({
  battery,
  open,
  onClose,
  onForceCharge,
  onStatusChange,
}: {
  battery: BatteryData;
  open: boolean;
  onClose: () => void;
  onForceCharge: () => void;
  onStatusChange: (status: BatteryStatus) => void;
}) {
  const percentage = getPrecentage(battery.voltage);

  return (
    <Dialog
      open={open}
      onClose={onClose}
      fullWidth
      maxWidth="lg"
      slotProps={{
        paper: {
          sx: {
            width: "min(1100px, 95vw)",
            minHeight: "650px",
            borderRadius: 4,
            backgroundColor: "#111111",
            backgroundImage: "none",
            border: "1px solid rgba(255,255,255,0.08)",
            overflow: "hidden",
          },
        },
      }}
    >
      {/* Header */}
      <DialogTitle
        sx={{
          px: 5,
          py: 3.5,
          borderBottom: "1px solid rgba(255,255,255,0.08)",
        }}
      >
        <Box
          sx={{
            display: "flex",
            alignItems: "center",
            justifyContent: "space-between",
          }}
        >
          <Box>
            <Typography
              variant="h3"
              sx={{
                fontWeight: 700,
                fontSize: "2.5rem",
                letterSpacing: "-0.03em",
              }}
            >
              Battery #{battery.id}
            </Typography>

            <Typography
              variant="h6"
              sx={{
                mt: 0.75,
                color: "text.secondary",
                fontWeight: 400,
              }}
            >
              Battery monitoring and controls
            </Typography>
          </Box>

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
            <Close sx={{ fontSize: 34 }} />
          </IconButton>
        </Box>
      </DialogTitle>

      <DialogContent sx={{ p: 5 }}>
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
          {/* Battery visualization */}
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
            <Box
              sx={{
                transform: "scale(1.35)",
                mb: 4,
              }}
            >
              <BatteryIcon
                percentage={percentage}
                voltage={battery.voltage}
                state={battery.state}
              />
            </Box>

            <Box sx={{ mt: 2, textAlign: "center" }}>
              <BatteryStateText state={battery.state} variant="h3" />

              <Typography
                variant="h6"
                sx={{
                  mt: 1,
                  color: "text.secondary",
                  fontWeight: 400,
                }}
              ></Typography>
            </Box>
          </Box>

          {/* Information + controls */}
          <Stack spacing={3}>
            {/* Voltage */}
            <Box
              sx={{
                p: 3.5,
                borderRadius: 4,
                backgroundColor: "#181818",
                border: "1px solid rgba(255,255,255,0.06)",
              }}
            >
              <Typography
                variant="h6"
                sx={{
                  color: "text.secondary",
                  mb: 1,
                  fontWeight: 500,
                }}
              >
                Voltage
              </Typography>

              <Typography
                variant="h1"
                sx={{
                  fontWeight: 700,
                  fontSize: "4rem",
                  lineHeight: 1,
                  letterSpacing: "-0.04em",
                }}
              >
                {battery.voltage.toFixed(2)}
                <Typography
                  component="span"
                  sx={{
                    ml: 1,
                    fontSize: "2rem",
                    color: "text.secondary",
                    fontWeight: 500,
                  }}
                >
                  V
                </Typography>
              </Typography>

              <Typography
                variant="h6"
                sx={{
                  mt: 1.5,
                  color: "text.secondary",
                  fontWeight: 400,
                }}
              >
                {percentage.toFixed(0)}% estimated charge
              </Typography>
            </Box>

            {/* Status */}
            <Box
              sx={{
                p: 3.5,
                borderRadius: 4,
                backgroundColor: "#181818",
                border: "1px solid rgba(255,255,255,0.06)",
              }}
            >
              <Typography
                variant="h6"
                sx={{
                  color: "text.secondary",
                  mb: 1.5,
                  fontWeight: 500,
                }}
              >
                Battery quality
              </Typography>

              <FormControl fullWidth size="medium">
                <InputLabel sx={{ fontSize: "1.1rem" }}>Status</InputLabel>

                <Select
                  value={battery.status}
                  label="Status"
                  onChange={(event) =>
                    onStatusChange(event.target.value as BatteryStatus)
                  }
                  sx={{
                    minHeight: 64,
                    fontSize: "1.2rem",
                    borderRadius: 2,
                  }}
                >
                  <MenuItem
                    value={BatteryStatus.GOOD}
                    sx={{ fontSize: "1.15rem", py: 1.5 }}
                  >
                    Good
                  </MenuItem>

                  <MenuItem
                    value={BatteryStatus.FAIR}
                    sx={{ fontSize: "1.15rem", py: 1.5 }}
                  >
                    Fair
                  </MenuItem>

                  <MenuItem
                    value={BatteryStatus.BAD}
                    sx={{ fontSize: "1.15rem", py: 1.5 }}
                  >
                    Bad
                  </MenuItem>
                </Select>
              </FormControl>
            </Box>

            {/* Force charging */}
            <Box
              sx={{
                p: 3.5,
                borderRadius: 4,
                backgroundColor: "#181818",
                border: "1px solid rgba(255,255,255,0.06)",
              }}
            >
              <Typography
                variant="h6"
                sx={{
                  color: "text.secondary",
                  mb: 1.5,
                  fontWeight: 500,
                }}
              >
                Charger control
              </Typography>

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
              >
                Force Charge
              </Button>

              <Typography
                variant="body1"
                sx={{
                  display: "block",
                  mt: 1.5,
                  color: "text.secondary",
                }}
              >
                Manually assign this battery to a charger.
              </Typography>
            </Box>
          </Stack>
        </Box>
      </DialogContent>
    </Dialog>
  );
}
