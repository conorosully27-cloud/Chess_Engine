// Keeps the screen on while a board is in use, so it doesn't go dark while
// you or the engine think. It lets go after a few minutes without a move or
// a press. Where the browser doesn't offer this, nothing happens.

const IDLE_MS = 5 * 60 * 1000;
let lock = null;
let requesting = false;
let idleTimer = 0;

export async function keepAwake() {
  clearTimeout(idleTimer);
  idleTimer = setTimeout(letSleep, IDLE_MS);
  // The browser drops the lock itself when the page is hidden.
  if ((lock && !lock.released) || requesting || document.visibilityState !== 'visible') return;
  requesting = true;
  try {
    lock = await navigator.wakeLock?.request('screen') ?? null;
    if (idleTimer === 0) letSleep(); // let go of while it was being asked for
  } catch {
    // Refused (battery saver, for example).
  }
  requesting = false;
}

export function letSleep() {
  clearTimeout(idleTimer);
  idleTimer = 0;
  lock?.release().catch(() => {});
  lock = null;
}
