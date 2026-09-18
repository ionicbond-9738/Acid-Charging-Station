import {
  Box,
  Button,
  Dialog,
  DialogActions,
  DialogContent,
  DialogTitle,
  IconButton,
  Typography,
  type TypographyProps,
} from "@mui/material";
import {
  getPrecentage,
  stateData,
  type BatteryData,
  type BatteryState,
} from "../battery";
import { BatteryIcon } from "./battery_icon";
import { Cancel } from "@mui/icons-material";

export function BatteryState({
  state,
  variant = "h6",
}: {
  state: BatteryState;
  variant?: TypographyProps["variant"];
}) {
  const data = stateData[state];

  return (
    <Typography
      variant={variant}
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

export function BatteryDialog({
  battery,
  open,
  onClose,
}: {
  battery: BatteryData;
  open: boolean;
  onClose: () => void;
}) {
  const percentage = getPrecentage(battery.voltage);
  return (
    <Dialog
      open={open}
      onClose={onClose}
      fullWidth
      maxWidth="md"
      sx={{
        height: "90vh",
        maxHeight: "90vh",
      }}
      slotProps={{
        paper: {
          sx: {
            borderRadius: 4,
            backgroundColor: "#000000",
          },
        },
      }}
    >
      <DialogTitle>
        <span className="text-5xl">Battery #{battery.id}</span>
        <p className="text-3xl">Status: {battery.status}</p>
      </DialogTitle>

      <DialogContent>
        <Box
          sx={{
            display: "flex",
            flexDirection: "column",
            gap: 2,
            pt: 1,
          }}
        >
          <div className="flex flex-row gap-10">
            <div className="flex flex-col items-center justify-center">
              <BatteryIcon
                percentage={percentage}
                voltage={battery.voltage}
                state={battery.state}
              />
              <BatteryState state={battery.state} variant={"h3"} />
            </div>
          </div>
        </Box>
      </DialogContent>

      <DialogActions>
        <IconButton onClick={onClose}>
          <Cancel sx={{ fontSize: "5rem", color: "primary.main" }} />
        </IconButton>
      </DialogActions>
    </Dialog>
  );
}
