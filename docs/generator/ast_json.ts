const Quote = 0x22;
const Backslash = 0x5c;
const ObjectStart = 0x7b;
const ObjectEnd = 0x7d;
const ArrayStart = 0x5b;
const ArrayEnd = 0x5d;
const Colon = 0x3a;
const Comma = 0x2c;

function isWhitespace(byte: number): boolean {
	return byte === 0x20 || byte === 0x0a || byte === 0x0d || byte === 0x09;
}

function isValueBoundary(byte: number): boolean {
	return byte === Comma || byte === ObjectEnd || byte === ArrayEnd || isWhitespace(byte);
}

class Scanner {
	private offset = 0;
	private readonly bytes: Buffer;

	constructor(bytes: Buffer) {
		this.bytes = bytes;
	}

	peek(): number | undefined {
		while (isWhitespace(this.bytes[this.offset])) this.offset++;
		return this.bytes[this.offset];
	}

	take(byte: number): boolean {
		if (this.peek() !== byte) return false;
		this.offset++;
		return true;
	}

	require(byte: number, message: string): void {
		if (this.take(byte)) return;
		if (this.peek() === undefined) throw new Error("Clang AST ended before the root JSON object closed.");
		throw new Error(message);
	}

	private skipString(): void {
		while (this.offset < this.bytes.length) {
			const byte = this.bytes[this.offset++];
			if (byte === Quote) return;
			if (byte === Backslash) this.offset++;
		}
		throw new Error("Clang AST ended before the JSON string closed.");
	}

	// Only ASCII punctuation affects the scan. The stack records the closing byte at each depth.
	private skipContainer(end: number): void {
		const ends = [end];
		while (this.offset < this.bytes.length) {
			const byte = this.bytes[this.offset++];
			switch (byte) {
				case Quote: this.skipString(); break;
				case ObjectStart: ends.push(ObjectEnd); break;
				case ArrayStart: ends.push(ArrayEnd); break;
				case ObjectEnd:
				case ArrayEnd:
					if (byte !== ends.pop()) throw new Error("Clang AST has mismatched JSON brackets.");
					if (ends.length === 0) return;
					break;
			}
		}
		throw new Error("Clang AST ended before a JSON object or array closed.");
	}

	skipValue(): void {
		const byte = this.peek();
		if (byte === undefined) throw new Error("Clang AST ended before a JSON value.");
		this.offset++;
		if (byte === Quote) return this.skipString();
		if (byte === ObjectStart) return this.skipContainer(ObjectEnd);
		if (byte === ArrayStart) return this.skipContainer(ArrayEnd);
		if (isValueBoundary(byte)) throw new Error("Clang AST expected a JSON value.");
		while (this.offset < this.bytes.length && !isValueBoundary(this.bytes[this.offset])) this.offset++;
	}

	readValue(): unknown {
		this.peek();
		const start = this.offset;
		this.skipValue();
		return JSON.parse(this.bytes.toString("utf8", start, this.offset));
	}

	*readArray(): Generator<unknown> {
		if (this.take(ArrayEnd)) return;
		do {
			yield this.readValue();
			if (this.take(ArrayEnd)) return;
			this.require(Comma, "Clang AST expected a comma between root inner array elements.");
		} while (true);
	}
}

// Filtered Clang output has one JSON document per match.
export function* readAstValues(bytes: Buffer): Generator<unknown> {
	const scan = new Scanner(bytes);
	while (scan.peek() !== undefined) yield scan.readValue();
}

// An unfiltered translation unit has one root object. Decode only its keys and inner elements.
export function* readAstInner(bytes: Buffer): Generator<unknown> {
	const scan = new Scanner(bytes);
	const shapeError = "Clang AST must be one root object with one 'inner' array.";
	if (!scan.take(ObjectStart)) throw new Error(shapeError);
	let found = false;
	if (!scan.take(ObjectEnd)) {
		do {
			const key = scan.readValue();
			if (typeof key !== "string") throw new Error(shapeError);
			scan.require(Colon, shapeError);
			if (key === "inner") {
				if (found) throw new Error(shapeError);
				scan.require(ArrayStart, shapeError);
				found = true;
				yield* scan.readArray();
			} else {
				scan.skipValue();
			}
			if (scan.take(ObjectEnd)) break;
			scan.require(Comma, shapeError);
		} while (true);
	}
	if (!found) throw new Error(shapeError);
	if (scan.peek() !== undefined) throw new Error("Clang AST has bytes after the root JSON object.");
}
