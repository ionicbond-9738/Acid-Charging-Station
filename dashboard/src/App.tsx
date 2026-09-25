import { Box, Grid } from "@mui/material";
import "./App.css";
import { BatteryCard } from "./components/battery_card";
import { useBatteries } from "./context";

function App() {
  const context = useBatteries();

  return (
    <Box sx={{ display: "flex", flex: 1, p: 3 }}>
      <Box
        sx={{
          width: "100%",
          boxSizing: "border-box",
        }}
      >
        <Grid container spacing={1.5}>
          {[...context.batteries.values()]
            .sort((a, b) => a.id - b.id)
            .map((bat) => (
              <BatteryCard key={bat.id} battery={bat} />
            ))}
        </Grid>
      </Box>
    </Box>
  );
}

export default App;
