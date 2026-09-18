import { Box, Grid } from "@mui/material";
import "./App.css";
import { BatteryCard } from "./components/battery_card";
import { Charger } from "./components/charger_button";

function Sidebar() {
  return (
    <Box
      sx={{
        position: "sticky",
        top: 0,
        height: "100vh",
        width: "7%",
        display: "flex",
        flexDirection: "column",
        flexShrink: 0,
        borderRight: 5,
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
  );
}

function App() {
  return (
    <Box sx={{ display: "flex" }}>
      <Sidebar />
      <Box
        sx={{
          flex: 1,
          p: 3,
        }}
      >
        <Grid container spacing={2}>
          <BatteryCard
            battery={{ id: 1, voltage: 12.4, percentage: 100, status: "full" }}
          />
          <BatteryCard
            battery={{
              id: 2,
              voltage: 12.1,
              percentage: 75,
              status: "charging",
            }}
          />
          <BatteryCard
            battery={{
              id: 3,
              voltage: 11.8,
              percentage: 50,
              status: "connected",
            }}
          />
          <BatteryCard
            battery={{ id: 4, voltage: 12.6, percentage: 100, status: "full" }}
          />
          <BatteryCard
            battery={{
              id: 5,
              voltage: 11.4,
              percentage: 25,
              status: "connected",
            }}
          />
          <BatteryCard
            battery={{
              id: 6,
              voltage: 12.4,
              percentage: 100,
              status: "disconnected",
            }}
          />
          <BatteryCard
            battery={{
              id: 7,
              voltage: 12.1,
              percentage: 75,
              status: "charging",
            }}
          />
          <BatteryCard
            battery={{
              id: 8,
              voltage: 11.8,
              percentage: 50,
              status: "connected",
            }}
          />
          <BatteryCard
            battery={{ id: 9, voltage: 12.6, percentage: 100, status: "full" }}
          />
          <BatteryCard
            battery={{ id: 10, voltage: 11.4, percentage: 25, status: "error" }}
          />
        </Grid>
      </Box>
    </Box>
  );
}

export default App;
