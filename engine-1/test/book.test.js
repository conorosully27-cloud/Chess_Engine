import test from 'node:test';
import assert from 'node:assert/strict';
import { BOOK_LINES, bookMove, positionFromHistory } from '../app/book.js';

test('every book line is legal', () => {
  for (const line of BOOK_LINES) assert.equal(positionFromHistory(line).ply, line.length);
});

test('follows a line while the game is in the book, then stops', () => {
  assert.equal(bookMove([], () => 0), BOOK_LINES[0][0]);
  assert.equal(bookMove(['e2e4', 'd7d5']), 'e4d5');
  assert.equal(bookMove(['a2a3']), null);
  assert.equal(bookMove(BOOK_LINES[0]), null);
});

test('a history that is not legal is refused', () => {
  assert.throws(() => positionFromHistory(['e2e5']), /Illegal move/);
});
