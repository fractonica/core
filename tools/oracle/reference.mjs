/**
 * reference.mjs - the frozen JavaScript reference, read with the factor sequence of SPEC 3.0.0.
 *
 * The reference (reference/js: fractonica.js 2.0.0 and its src/core) is frozen and read-only. It was
 * written for SPEC 2.x, whose factor sequence is S = [5, 13, 5, 5, 7, 11, 9, 4]. SPEC 3.0.0 moves the 13
 * from the second place to the fourth: S = [5, 5, 5, 13, 7, 11, 9, 4] (a Beta holds 5 Gammas and a Delta
 * 13 Nuclides; repeating, a kappa holds 5 Flavons and a mu 13 Blinks). Every generator imports the
 * reference through this module, which reads each source file, changes in memory the few places that
 * spell the sequence out, and imports the result from a data: URL. Nothing is written anywhere.
 *
 * The changes, all of them:
 *   fractonica.js      DEFAULT_SEQUENCE, which every clock, scale and calendar of the library starts from
 *                      (F.create, F.defaults.sequence, F.createScale, F.period, F.frequency, F.length ...).
 *                      Nothing else in the library spells a factor out.
 *   src/core/pure.js   the two mixed-radix digits of the pure clock that are written as numbers: the Flavon
 *                      count in its Preon (kappa.local * 5 + lambda.local, 0..24) and the Blink count in its
 *                      Flavon (mu.local * 13 + nu.local, 0..64); and the two time-lapse presets that are a
 *                      whole cycle of the level between two units: 13 Blinks (a mu) and 5 Flavons (a kappa),
 *                      ids nu13 and lambda5. The Delta's ordinal in its Gamma (% 5) stays: S[2] is 5 in both.
 *   src/core/model.js  nothing: it reads F.defaults.sequence.
 * Each change must match exactly once, so a reference other than the frozen one stops the run instead of
 * being half adapted.
 */
import fs from 'node:fs';
import path from 'node:path';

/** SPEC 3.0.0 S3.1. */
export const SEQUENCE = Object.freeze([5, 5, 5, 13, 7, 11, 9, 4]);

const PATCHES = {
  'fractonica.js': [
    ['const DEFAULT_SEQUENCE=[5,13,5,5,7,11,9,4];', 'const DEFAULT_SEQUENCE=[5,5,5,13,7,11,9,4];'],
  ],
  'pure.js': [
    ['      lambda: ka.local * 13 + la.local,', '      lambda: ka.local * 5 + la.local,'],
    ['      nu: mu.local * 5 + nu.local,', '      nu: mu.local * 13 + nu.local,'],
    ["['nu5', 'nu', 5], ['lambda', 'lambda', 1], ['lambda13', 'lambda', 13],",
      "['nu13', 'nu', 13], ['lambda', 'lambda', 1], ['lambda5', 'lambda', 5],"],
  ],
  'model.js': [],
};

/**
 * Imports one file of the reference (fractonica.js, src/core/model.js or src/core/pure.js) with the
 * sequence of SPEC 3.0.0. fractonica.js installs globalThis.Fractonica; the others return their exports.
 */
export async function importReference(file) {
  const name = path.basename(file);
  const patches = PATCHES[name];
  if (!patches) throw new Error(`reference.mjs: no adaptation known for ${name}`);
  let source = fs.readFileSync(file, 'utf8');
  for (const [from, to] of patches) {
    const count = source.split(from).length - 1;
    if (count !== 1)
      throw new Error(`reference.mjs: ${file} holds ${JSON.stringify(from)} ${count} times, not once: not the frozen reference`);
    source = source.replace(from, () => to);
  }
  const module = await import(`data:text/javascript;base64,${Buffer.from(source, 'utf8').toString('base64')}`);
  if (name === 'fractonica.js') {
    const F = globalThis.Fractonica;
    if (!F || JSON.stringify(F.defaults.sequence) !== JSON.stringify(SEQUENCE))
      throw new Error('reference.mjs: the reference did not take the sequence of SPEC 3.0.0');
  }
  return module;
}
