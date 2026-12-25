# App handoff

This folder is the chess app; the engine work is in `../engine-2` (start with
its `HANDOFF.md`, which also has the owner's testing rules). `README.md` here
covers what the app does and where things are.

The JavaScript engine (1.0 to 1.6) that this folder was made for is gone, at
the owner's request (Dec 24, 2026): the app only ever offers the current
ChessMcEngineFace. The old engine, its match and tuning scripts and the full
old handoff are at commit `1576297` and in the history before this change.

## Updating the app

1. After an engine release run `../engine-2/scripts/build_wasm.sh`
   (Emscripten). `npm test` fails while the app's engine is older than
   `../engine-2/src/uci.cpp`. Check `node ../engine-2/scripts/wasm_bench.mjs`
   against the native bench.
2. **Android:** raise `versionCode` in `mobile/android/app/build.gradle`
   (`versionName` is the engine's version), then in `mobile/`: `npm ci`,
   `npm run sync`, and in `mobile/android/`:
   `./gradlew --max-workers=1 :app:assembleDebug` (needs the Android SDK, 36).
   It must be signed with `keys/debug.keystore` (SHA-256
   `45c53a1f...a36bb`) to install over the owner's app. Send them the APK.
3. **Web:** a private claude.ai artifact,
   https://claude.ai/artifact/PT7svYxyEeGvaDLofYkmBL. Publish `index.html`,
   `app/` and `src/` to the same artifact.

## How the owner works (carried over from the old handoff)

- A strong chess player who tests by playing, including relaying moves
  against chess.com bots. Likes chess explanations of what the engine does,
  short status updates and honest reads of noisy results.
- The app plays at full strength; ask before adding weaker levels.
- **Engine work:** the only goal is beating the current best engine by SPRT;
  don't tune by games against bots. The owner starts the final full test of a
  release candidate: get it ready, then stop and tell them. Every rejected
  change goes in `FAILED_EXPERIMENTS.md`. `../engine-2/HANDOFF.md` has the
  current testing policy, which wins over this.
- **Long matches:** the cloud session sleeps a while after Claude's turn ends
  unless a tracked background task runs, and that kills detached matches, so
  run a watcher beside each. Say which experiment a log belongs to.
- **Windows PC:** the folder `C:\Users\conor\ClaudeNShit` has a `.git` of its
  own with unrelated and private files; never run `git add .` there.
