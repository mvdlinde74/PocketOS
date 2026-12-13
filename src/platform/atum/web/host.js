// A RAM-only ATUM storage adapter; no install, network, or browser storage.
// All graphics are from the actual PocketOS and RAITH WASM modules.
function bootFountain(burner, raithImage, pocketImage) {
    const memory = new Uint8Array(1024 * 1024);
    const pocketAddress = 4096;
    if (raithImage.length > pocketAddress || pocketImage.length > memory.length - pocketAddress)
        throw Error('BOOT image exceeds storage');
    memory.set(raithImage, 0);
    memory.set(pocketImage, pocketAddress);
    let loader, raith, pocket, which = '', calls = 0;
    const imports = {atum: {
        capacity: () => memory.length,
        read: a => a < memory.length ? memory[a] : -1,
        write: () => 0,
        execute(ptr, size, resultPtr) {
            try {
                ++calls;
                const bytes = new Uint8Array(loader.memory.buffer, ptr, size).slice();
                const module = new WebAssembly.Module(bytes);
                let instance, result;
                if (which === 'raith') {
                    const required = WebAssembly.Module.imports(module);
                    if (required.length !== 1 || required[0].module !== 'raith' || required[0].name !== 'render' || required[0].kind !== 'function') throw Error('RAITH ABI');
                    instance = new WebAssembly.Instance(module, {raith: {render(seconds, output, count) {
                        if (!pocket || count !== 800 * 480 || pocket.pocket_frame(Math.round(seconds * 1000))) return 1;
                        new Uint16Array(raith.memory.buffer, output, count).set(new Uint16Array(pocket.memory.buffer, pocket.pocket_pixels(), count));
                        return 0;
                    }}});
                    result = instance.exports.kernel();
                    if (result !== 0 || instance.exports.raith_width() !== 800 || instance.exports.raith_height() !== 480) return 0;
                    raith = instance.exports;
                } else if (which === 'pocket') {
                    if (WebAssembly.Module.imports(module).length) throw Error('PocketOS imports');
                    instance = new WebAssembly.Instance(module, {});
                    instance.exports.__wasm_call_ctors();
                    result = instance.exports.kernel();
                    if (result !== 0x1337) return 0;
                    pocket = instance.exports;
                } else return 0;
                new DataView(loader.memory.buffer).setInt32(resultPtr, result, true);
                return 1;
            } catch (_) { return 0; }
        }
    }};
    loader = new WebAssembly.Instance(new WebAssembly.Module(burner), imports).exports;
    // Prove CRC rejection before executing either module; restore trusted bytes.
    for (const address of [0, pocketAddress]) {
        const original = memory[address + 20];
        memory[address + 20] ^= 1;
        if (loader.burner_boot(address) || calls) throw Error('ATUM CRC rejection failed');
        memory[address + 20] = original;
    }
    which = 'raith';
    if (!loader.burner_boot(0) || loader.burner_result() !== 0) throw Error('ATUM -> RAITH failed');
    which = 'pocket';
    if (!loader.burner_boot(pocketAddress) || loader.burner_result() !== 0x1337 || calls !== 2) throw Error('ATUM -> PocketOS failed');
    return {
        frame(ms) {
            if (raith.raith_frame(ms / 1000)) throw Error('RAITH frame failed');
            return new Uint8Array(raith.memory.buffer, raith.raith_pixels(), 768000);
        },
        active: () => pocket.pocket_active() === 1,
        blits: () => pocket.pocket_blits(),
        nativePixels: () => new Uint16Array(pocket.memory.buffer, pocket.pocket_pixels(), 384000)
    };
}
if (typeof module !== 'undefined') module.exports = {bootFountain};
