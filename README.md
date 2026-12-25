# Chess engine

- [`engine-1/`](engine-1/): the chess app (browser and Android), which runs
  ChessMcEngineFace on the device. Named after the JavaScript engine it began
  with, removed in December 2026 (last version: commit `1576297`).
- [`engine-2/`](engine-2/): the C++ engine, named
  **ChessMcEngineFace** since 5.3.

Run the app from inside its folder: `cd engine-1 && npm start`. To pick up
the work in a new session, start with `engine-2/HANDOFF.md`. Everything about
the neural network and its training: [`engine-2/NETWORK.md`](engine-2/NETWORK.md).
