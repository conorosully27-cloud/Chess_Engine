// The app must run the current engine: engine-2/scripts/build_wasm.sh has to be
// run again after every engine release, and this fails until it is.
import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import createEngine2 from '../app/engine2/engine2.js';
import { ENGINE2_NAME } from '../app/engine2/version.js';
import { parseInfo } from '../app/uci-info.js';

test('the app ships the current engine', () => {
  const source = readFileSync(new URL('../../engine-2/src/uci.cpp', import.meta.url), 'utf8');
  const current = /ENGINE_NAME = "(.*)";/.exec(source)[1];
  assert.equal(ENGINE2_NAME, current, 'rebuild the app\'s engine: engine-2/scripts/build_wasm.sh');
});

test('the engine reports several best moves, best first', async () => {
  const infos = [];
  const engine = await createEngine2({ onInfo: (line) => infos.push(parseInfo(line)) });
  engine._engine_init(8);
  const go = engine.cwrap('engine_go', 'string', ['string', 'number', 'number', 'number']);
  const reply = go('e2e4 e7e5', 10000, 8, 5);
  const last = infos.filter((info) => info.depth === 8);
  assert.deepEqual(last.map((info) => info.rank), [1, 2, 3, 4, 5]);
  assert.equal(new Set(last.map((info) => info.bestMove)).size, 5);
  assert.deepEqual(last.map((info) => info.score), last.map((info) => info.score).sort((a, b) => b - a));
  assert.equal(reply, `bestmove ${last[0].bestMove}`);
});
