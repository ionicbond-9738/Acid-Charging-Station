import { Info } from "@mui/icons-material";
import { Box, Card, CardContent, IconButton, Typography } from "@mui/material";
import { useState } from "react";
import { getPrecentage, stateData, type BatteryData } from "../battery";
import { BatteryDialog } from "./battery_dialog";
import { BatteryIcon } from "./battery_icon";
import { ChargingState } from "../services/cereal";

function BatteryStateText({ state }: { state: ChargingState }) {
  const data = stateData[state] ?? stateData[ChargingState.DISCONNECTED];

  return (
    <Typography
      variant="h4"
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
  const [open, setOpen] = useState(false);
  const percentage = getPrecentage(battery.voltage);

  const handleOpen = () => {
    setOpen(true);
  };

  const handleClose = () => {
    setOpen(false);
  };

  return (
    <>
      <Card
        sx={{
          width: "24.5%",
          borderRadius: 3,
        }}
      >
        <CardContent>
          {/* Battery icon */}
          <Box
            onClick={handleOpen}
            role="button"
            tabIndex={0}
            onKeyDown={(event) => {
              if (event.key === "Enter" || event.key === " ") {
                event.preventDefault();
                handleOpen();
              }
            }}
            sx={{
              cursor: "pointer",
              borderRadius: 2,
              transition: "background-color 150ms ease",
              "&:hover": {
                backgroundColor: "action.hover",
              },
              "&:focus-visible": {
                outline: "2px solid",
                outlineColor: "primary.main",
                outlineOffset: 2,
              },
            }}
          >
            <BatteryIcon
              percentage={percentage}
              voltage={battery.voltage}
              state={battery.state}
            />
          </Box>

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

            <BatteryStateText state={battery.state} />

            {/* Info button */}
            <IconButton
              aria-label={`View information for battery ${battery.id}`}
              onClick={handleOpen}
              sx={{
                color: "primary.main",
              }}
            >
              <Info
                sx={{
                  fontSize: "2.5rem",
                }}
              />
            </IconButton>
          </Box>
        </CardContent>

        <BatteryDialog
          battery={battery}
          open={open}
          onClose={handleClose}
          onStatusChange={() => {}}
          onForceCharge={() => {}}
        />
      </Card>
    </>
  );
}
