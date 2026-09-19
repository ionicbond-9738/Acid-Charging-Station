import { Box, Grid } from "@mui/material";
import "./App.css";
import { BatteryCard } from "./components/battery_card";
import { useBatteries } from "./context";

function Sidebar() {
  return (
    <Box
      sx={{
        position: "sticky",
        top: 0,
        height: "100vh",
        width: "5%",
        display: "flex",
        flexDirection: "column",
        flexShrink: 0,
        borderRight: 0,
        borderColor: "divider",
      }}
    ></Box>
  );
}

function App() {
  const context = useBatteries();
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
          {context.batteries.map((bat) => (
            <BatteryCard key={bat.id} battery={bat} />
          ))}
        </Grid>
      </Box>
    </Box>
  );
}

export default App;
