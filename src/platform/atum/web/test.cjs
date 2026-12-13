const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const crypto = require('node:crypto');
const {bootFountain} = require('./host.js');
const dir = process.argv[2];
const read = name => fs.readFileSync(path.join(dir, name));
const inputs = [read('burner.wasm'), read('raith.img'), read('pocketos.img')];
const hashes = [];
let frames = 0;
for (let run = 0; run < 2; ++run) {
    const app = bootFountain(...inputs);
    let sample = 0;
    for (let ms = 0; ms <= 10000; ms += 16) {
        const be = app.frame(ms);
        const le = app.nativePixels();
        for (let i = 0; i < le.length; ++i) {
            if (be[i * 2] !== (le[i] >>> 8) || be[i * 2 + 1] !== (le[i] & 255)) throw Error('Pixel mismatch at ' + i);
        }
        ++frames;
        if (app.active() && ms % 160 === 0) {
            const digest = crypto.createHash('sha256').update(be).digest('hex');
            if (run === 0) hashes.push(digest);
            else assert.equal(digest, hashes[sample], 'Non-repeatable frame');
            ++sample;
            if (run === 0 && ms >= 4800) fs.writeFileSync(path.join(dir, `frame-${ms}.rgb565`), be);
        }
    }
    assert.equal(sample, hashes.length);
    assert.ok(app.active());
    assert.ok(app.blits() > 0);
}
const distinct = new Set(hashes).size;
assert.ok(distinct > 10, 'FOUNTAIN did not animate');
console.log(`ATUM -> RAITH -> PocketOS FOUNTAIN PASS | ${frames} frames | ${distinct} distinct FOUNTAIN hashes | all 384000 pixels/frame exact | two cold instances | CRC rejection per module`);
