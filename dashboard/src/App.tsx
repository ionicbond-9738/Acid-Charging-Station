import { Box, Grid, Typography } from "@mui/material";
import "./App.css";
import { BatteryCard } from "./components/battery_card";
import { useBatteries } from "./context";
import { BatteryAlertIcon } from "./components/battery_icon";

function EmptyState() {
  return (
    <Box
      sx={{
        minHeight: "calc(100vh - 48px)",
        display: "flex",
        alignItems: "center",
        justifyContent: "center",
      }}
    >
      <div className="text-center">
        <BatteryAlertIcon size={360} />

        <Typography variant="h2">No batteries connected</Typography>

        <Typography variant="h3" color="text.secondary">
          Connect to a charger to start charging.
        </Typography>
      </div>
    </Box>
  );
}

function App() {
  const context = useBatteries();

  const batteries = [...context.batteries.values()].sort((a, b) => a.id - b.id);

  return (
    <Box sx={{ display: "flex", flex: 1, p: 3 }}>
      <Box
        sx={{
          width: "100%",
          boxSizing: "border-box",
        }}
      >
        {batteries.length === 0 ? (
          <EmptyState />
        ) : (
          <Grid container spacing={1.5}>
            {batteries.map((battery) => (
              <BatteryCard key={battery.id} battery={battery} />
            ))}
          </Grid>
        )}
      </Box>
    </Box>
  );
}

export default App;
