import { Box, Grid } from "@mui/material";
import "./App.css";
import { BatteryCard } from "./components/battery_card";
import { Charger } from "./components/charger_button";

function App() {
  return (
    <Box sx={{ display: "flex" }}>
      {/* Sidebar */}
      <Box
        sx={{
          position: "sticky",
          top: 0,
          height: "100vh",
          width: "7%",
          display: "flex",
          flexDirection: "column",
          flexShrink: 0,
          borderRight: 1,
          borderColor: "divider",
        }}
      >
        <Box
          sx={{
            display: "flex",
            flexDirection: "column",
            gap: 1,
            p: 2,
          }}
        >
          <Charger id={1} />
          <Charger id={2} />
          <Charger id={3} />
        </Box>
      </Box>

      {/* Main content */}
      <Box
        sx={{
          flex: 1,
          p: 3,
        }}
      >
        <Grid container spacing={2}>
          <BatteryCard batteryData={{ voltage: 12.4, percentage: 100 }} />
          <BatteryCard batteryData={{ voltage: 12.1, percentage: 75 }} />
          <BatteryCard batteryData={{ voltage: 11.8, percentage: 50 }} />
          <BatteryCard batteryData={{ voltage: 12.6, percentage: 100 }} />
          <BatteryCard batteryData={{ voltage: 11.4, percentage: 25 }} />
          <BatteryCard batteryData={{ voltage: 12.4, percentage: 100 }} />
          <BatteryCard batteryData={{ voltage: 12.1, percentage: 75 }} />
          <BatteryCard batteryData={{ voltage: 11.8, percentage: 50 }} />
          <BatteryCard batteryData={{ voltage: 12.6, percentage: 100 }} />
          <BatteryCard batteryData={{ voltage: 11.4, percentage: 25 }} />
        </Grid>
      </Box>
    </Box>
  );
}

export default App;
