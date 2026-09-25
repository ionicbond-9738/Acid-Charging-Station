import { createTheme } from "@mui/material";

export const theme = createTheme({
  palette: {
    mode: "dark",
    primary: {
      main: "#ff66c4",
    },
    background: {
      default: "#141414",
      paper: "#141414",
    },
    text: {
      primary: "#ff66c4",
      secondary: "#ff66c4",
    },
  },
  components: {
    MuiCssBaseline: {
      styleOverrides: {
        body: {
          color: "#ff66c4",
          backgroundColor: "#141414",
        },
      },
    },
  },
});
