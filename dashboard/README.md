# ACID dashboard

One Python package that serves the built React dashboard and bridges it to the
Arduino on a single HTTP/WebSocket port.

## Build and install

```sh
cd dashboard
python -m pip install build
python package.py --wheel
python -m pip install dist/acid-*.whl
```

`package.py` runs `npm run build` and copies `frontend/dist` into
`src/acid/frontend`, so the wheel always contains the current site. Use
`python package.py --check` in CI to verify the committed copy is current.

## Run

```sh
acid --host 0.0.0.0 --port 8000
# or: python -m acid --port 8000
```

Open <http://localhost:8000>. The page and its `/ws` bridge are served by the
same process, so there is no second server to start.

Useful options:

- `--frontend PATH` serve a different static directory (useful for development)
- `--baud RATE` override the serial baud rate
- `--headless` run only the legacy standalone bridge on port 8765, without the
  dashboard

For frontend development, run `npm run dev` in `frontend`. Vite proxies `/ws`
to `localhost:8000`, so start `acid --port 8000` first.
