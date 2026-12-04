import { bufReadU32BE, bufWriteU32BE } from '../util/buffer';

type Note = { audio: Uint8Array; book: Uint8Array; loop: Uint8Array; tuning: number };
export type OcarinaInstrument = { low: number; high: number; notes: Note[] };

export function readOcarinaNote(bytes: Uint8Array, tuning: number, name: string): Note {
    const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
    const tag = (p: number, size: number) => new TextDecoder().decode(bytes.subarray(p, p + size));
    const invalid = () => new Error(`Invalid Nintendo VADPCM instrument sample: ${name}`);
    if (bytes.length < 12 || tag(0, 4) !== 'FORM' || tag(8, 4) !== 'AIFC') throw invalid();
    const end = bytes.length;
    let frames = 0, rate = 0;
    let audio: Uint8Array | undefined, book: Uint8Array | undefined, loop: Uint8Array | undefined;
    for (let p = 12; p < end;) {
        if (p + 8 > end) throw invalid();
        const len = view.getUint32(p + 4), start = p + 8, stop = start + len;
        if (stop > end) throw invalid();
        switch (tag(p, 4)) {
        case 'COMM':
            if (len < 22 || view.getUint16(start) !== 1 || view.getUint16(start + 6) !== 16 || tag(start + 18, 4) !== 'VAPC') throw invalid();
            frames = view.getUint32(start + 2);
            rate = (view.getUint32(start + 10) + view.getUint32(start + 14) / 0x100000000)
                * 2 ** (view.getUint16(start + 8) - 16383 - 31);
            break;
        case 'SSND':
            if (len < 8 || view.getUint32(start) > len - 8) throw invalid();
            audio = bytes.subarray(start + 8 + view.getUint32(start), stop);
            break;
        case 'APPL': {
            if (len < 16 || tag(start, 4) !== 'stoc' || bytes[start + 4] !== 11) break;
            const type = tag(start + 5, 11);
            if (type === 'VADPCMCODES') {
                if (len < 22 || view.getUint16(start + 16) !== 1) throw invalid();
                const order = view.getUint16(start + 18), predictors = view.getUint16(start + 20);
                if (order !== 2 || !predictors || predictors > 16 || len !== 22 + 16 * order * predictors) throw invalid();
                book = new Uint8Array(8 + len - 22);
                bufWriteU32BE(book, 0, order);
                bufWriteU32BE(book, 4, predictors);
                book.set(bytes.subarray(start + 22, stop), 8);
            } else if (type === 'VADPCMLOOPS') {
                if (len !== 64 || view.getUint16(start + 16) !== 1 || view.getUint16(start + 18) !== 1) throw invalid();
                loop = new Uint8Array(48);
                loop.set(bytes.subarray(start + 20, start + 32));
                loop.set(bytes.subarray(start + 32, stop), 16);
            }
            break;
        }}
        p = stop + (len & 1);
    }
    if (!audio || !book || !frames || !(rate > 0 && rate <= 192000) ||
        !Number.isFinite(tuning) || tuning <= 0 || audio.length < 9 || audio.length < Math.floor(frames / 16) * 9 || audio.length > 0xffffff) throw invalid();
    frames = Math.min(frames, Math.floor(audio.length / 9) * 16);
    audio = audio.subarray(0, Math.ceil(frames / 16) * 9);
    if (loop && (bufReadU32BE(loop, 0) >= bufReadU32BE(loop, 4) || bufReadU32BE(loop, 4) > frames)) throw invalid();
    if (!loop) {
        loop = new Uint8Array(16);
        bufWriteU32BE(loop, 4, frames);
    }
    bufWriteU32BE(loop, 12, frames);
    return { audio, book, loop, tuning: tuning * rate / 32000 };
}

const aligned = (size: number) => Math.ceil(size / 16) * 16;
export function instrumentAudioSize(instrument?: OcarinaInstrument) {
    return instrument?.notes.reduce((size, note) => size + aligned(note.audio.length), 0) ?? 0;
}

export function installOcarina(font: Uint8Array, bank: Uint8Array, selector: number, program: number, instrument: OcarinaInstrument) {
    const slot = 8 + 0x34 * 4;
    const original = bufReadU32BE(font, slot);
    if (!original || original + 32 > font.length) throw new Error('Playable ocarina instrument is missing');
    let cursor = aligned(font.length);
    const output = new Uint8Array(cursor + 32 + instrument.notes.reduce((sum, n) => sum + 16 + aligned(n.book.length) + aligned(n.loop.length), 0));
    output.set(font);
    const inst = cursor;
    output.set(font.subarray(original, original + 32), inst);
    bufWriteU32BE(output, 8 + program * 4, inst);
    output[inst + 1] = instrument.low;
    output[inst + 2] = instrument.high;
    cursor += 32;
    let address = 16;
    for (const [i, note] of instrument.notes.entries()) {
        const header = cursor;
        cursor += 16;
        bufWriteU32BE(output, header, (selector << 26) | note.audio.length);
        bufWriteU32BE(output, header + 4, address);
        bank.set(note.audio, address);
        address += aligned(note.audio.length);
        bufWriteU32BE(output, header + 12, cursor);
        output.set(note.book, cursor);
        cursor += aligned(note.book.length);
        bufWriteU32BE(output, header + 8, cursor);
        output.set(note.loop, cursor);
        cursor += aligned(note.loop.length);
        bufWriteU32BE(output, inst + 8 + 8 * i, header);
        new DataView(output.buffer).setFloat32(inst + 12 + 8 * i, note.tuning);
    }
    return output;
}
