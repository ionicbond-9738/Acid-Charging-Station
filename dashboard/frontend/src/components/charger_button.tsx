import { Memory } from "@mui/icons-material";
import { Box } from "@mui/material";

export function Charger({ id }: { id: number }) {
  return (
    <Box>
      {" "}
      <Memory sx={{ fontSize: "5rem" }} />
      <p className="font-bold">Charger {id}</p>
    </Box>
  );
}
