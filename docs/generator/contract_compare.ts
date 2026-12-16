import type { Contract, Enum, Field, Slot, Struct } from "./contract_headers.ts";

type Kind = "source change" | "removed" | "added before end" | "size field" | "offset" | "size" | "alignment" | "shape" | "signature"
	| "value" | "required size" | "ordinal" | "stability" | "probe hash";
type Difference = { kind: Kind; path: string; detail: string };
export type Exception = { kind: string; path: string; release: string; reason: string; newHash?: string };
export type Baseline = { version: string; contract: Contract; probe?: Contract["probe"] };
type Report = (kind: Kind, path: string, detail: string) => void;
type Named = { name: string };

function compareEntries<T>(before: Record<string, T>, after: Record<string, T>, report: Report,
	compare: (name: string, old: T, next: T) => void, same?: (old: T, next: T) => boolean): Set<string> {
	const added = new Set(Object.keys(after).filter((name) => !Object.hasOwn(before, name)));
	for (const [name, old] of Object.entries(before)) {
		if (Object.hasOwn(after, name)) {
			compare(name, old, after[name]);
			continue;
		}

		const renamed = same ? [...added].filter((candidate) => same(old, after[candidate])) : [];
		if (renamed.length === 1) {
			added.delete(renamed[0]);
			report("source change", name, `renamed to ${renamed[0]}`);
		} else {
			report("removed", name, "entry is missing");
		}
	}
	return added;
}

function under(report: Report, path: string): Report {
	return (kind, name, detail) => report(kind, `${path}/${name}`, detail);
}

function change(report: Report, kind: Kind, path: string, before: unknown, after: unknown) {
	if (before !== after) report(kind, path, `${before} -> ${after}`);
}

function byName<T extends Named>(entries: T[]): Record<string, T> {
	return Object.fromEntries(entries.map((entry) => [entry.name, entry]));
}

function sameValues<T>(before: Record<string, T>, after: Record<string, T>): boolean {
	const entries = Object.entries(before);
	return entries.length === Object.keys(after).length && entries.every(([name, value]) => value === after[name]);
}

function sameField(old: Field, next: Field): boolean {
	return old.offset === next.offset && old.size === next.size && old.shape === next.shape;
}

function sameSlot(old: Slot, next: Slot): boolean {
	return old.offset === next.offset && old.signature === next.signature;
}

function sameStruct(old: Struct, next: Struct): boolean {
	if (old.size !== next.size || old.align !== next.align) return false;
	if (old.fields.length !== next.fields.length) return false;
	return old.fields.every((field, index) => field.name === next.fields[index].name && sameField(field, next.fields[index]));
}

function compareStruct(report: Report, path: string, old: Struct, next: Struct, oldSlots: Slot[], nextSlots: Slot[]) {
	const fields = under(report, `${path}/fields`);
	const beforeSlots = byName(oldSlots);
	const afterSlots = byName(nextSlots);
	// Slots own their offsets and signatures. The struct still owns the byte size of every slot.
	const before = byName(old.fields.filter(({ name }) => !Object.hasOwn(beforeSlots, name)));
	const after = byName(next.fields.filter(({ name }) => !Object.hasOwn(afterSlots, name)));
	const added = compareEntries(before, after, fields, (name, left, right) => {
		change(fields, "offset", name, left.offset, right.offset);
		change(fields, "size", name, left.size, right.size);
		change(fields, "shape", name, left.shape, right.shape);
	}, sameField);

	if (old.sizeField !== null && Object.hasOwn(after, old.sizeField)) {
		change(report, "size field", path, old.sizeField, next.sizeField);
	}

	let appended = false;
	for (const field of next.fields) {
		const slot = Object.hasOwn(afterSlots, field.name);
		if (slot && Object.hasOwn(beforeSlots, field.name)) continue;
		if (!slot && !added.has(field.name)) continue;

		// Old callers can report sizeof(old), including tail padding, as the available size.
		if (field.offset >= old.size && (slot || old.sizeField !== null)) appended = true;
		else if (!slot) fields("added before end", field.name, "new field is not an append to a size-tagged struct");
	}

	const allAfter = byName(next.fields);
	for (const field of old.fields) {
		if (!Object.hasOwn(beforeSlots, field.name)) continue;
		if (!Object.hasOwn(afterSlots, field.name)) continue;
		change(fields, "size", field.name, field.size, allAfter[field.name]?.size);
	}

	change(report, "alignment", path, old.align, next.align);
	if (!appended || next.size < old.size) change(report, "size", path, old.size, next.size);
}

function compareEnums(before: Contract["enums"], after: Contract["enums"], report: Report) {
	const sameEnum = (old: Enum, next: Enum) => old.width === next.width && sameValues(old.values, next.values);
	compareEntries(before, after, report, (name, old, next) => {
		change(report, "size", name, old.width, next.width);
		const values = under(report, `${name}/values`);
		compareEntries(old.values, next.values, values, (key, a, b) => change(values, "value", key, a, b), (a, b) => a === b);
	}, sameEnum);
}

function compareServices(before: Contract, after: Contract, report: Report) {
	compareEntries(before.services, after.services, report, (name, old, next) => {
		change(report, "value", `${name}/id`, old.id, next.id);
		change(report, "value", `${name}/abi`, old.abi, next.abi);
		const slots = under(report, `${name}/slots`);
		const added = compareEntries(byName(old.slots), byName(next.slots), slots, (key, a, b) => {
			change(slots, "offset", key, a.offset, b.offset);
			change(slots, "signature", key, a.signature, b.signature);
		}, sameSlot);
		const oldSize = before.structs[name].size;
		for (const slot of next.slots) {
			if (added.has(slot.name) && slot.offset < oldSize) slots("added before end", slot.name, "new slot is not after the old table");
		}
	}, (old, next) => old.id === next.id);
}

function compareLayouts(before: Contract, current: Contract, report: Report): Set<string> {
	const changed = new Set<string>();
	const track = (section: string): Report => (kind, path, detail) => {
		changed.add(path.split("/", 1)[0]);
		report(kind, `${section}/${path}`, detail);
	};

	const structs = track("structs");
	compareEntries(before.structs, current.structs, structs, (name, old, next) => {
		const oldService = before.services[name];
		const nextService = current.services[name];
		const hasBothServices = oldService && nextService;
		compareStruct(structs, name, old, next, hasBothServices ? oldService.slots : [], hasBothServices ? nextService.slots : []);
	}, sameStruct);
	compareServices(before, current, track("services"));
	return changed;
}

function compareConstants(before: Contract, current: Contract, layoutChanges: Set<string>, report: Report) {
	compareEntries(before.constants, current.constants, report, (key, old, next) => {
		if (old === next) return;
		if (next > old && isRequiredSize(key)) {
			change(report, "required size", key, old, next);
			return;
		}

		if (followsSizeGrowth(key, old, next, before, current, layoutChanges)) return;
		change(report, "value", key, old, next);
	});
}

function isRequiredSize(key: string): boolean {
	return key.endsWith("RequiredSize") || key === "D2RL::PluginApiSize";
}

function followsSizeGrowth(key: string, old: number, next: number, before: Contract, current: Contract, layoutChanges: Set<string>): boolean {
	if (next <= old || !key.endsWith("Size")) return false;
	const name = key === "D2RL::PluginApiFullSize" ? "D2RL::PluginApi" : key.slice(0, -"Size".length);
	if (layoutChanges.has(name)) return false;
	// A growing struct without a layout difference has an accepted append.
	return before.structs[name]?.size === old && current.structs[name]?.size === next;
}

function compareContract(baseline: Baseline, current: Contract, report: Report) {
	const before = baseline.contract;
	const layoutChanges = compareLayouts(before, current, report);
	compareEnums(before.enums, current.enums, under(report, "enums"));
	compareConstants(before, current, layoutChanges, under(report, "constants"));

	const exports = under(report, "exports");
	compareEntries(byName(before.exports), byName(current.exports), exports, (key, a, b) => {
		change(exports, "ordinal", key, a.ordinal, b.ordinal);
		change(exports, "stability", key, a.stability, b.stability);
	});

	const files = under(report, "probe/files");
	compareEntries(before.probe?.files ?? {}, baseline.probe?.files ?? {}, files, (key, a, b) => change(files, "probe hash", key, a, b));
}

// A probe exception must pin the full replacement digest, also for callers outside the CLI.
function covers(entry: Exception, { kind, path, detail }: Difference): boolean {
	if (entry.kind !== kind || entry.path !== path) return false;
	if (kind !== "probe hash") return entry.newHash === undefined;
	if (!entry.newHash || !/^[0-9a-f]{64}$/.test(entry.newHash)) return false;
	return detail.endsWith(` -> ${entry.newHash}`);
}

export function checkContracts(baselines: Baseline[], current: Contract, exceptions: Exception[]) {
	const differences: Difference[] = [];
	const record: Report = (kind, path, detail) => differences.push({ kind, path, detail });
	for (const baseline of baselines) compareContract(baseline, current, under(record, baseline.version));

	const messages: string[] = [];
	const applied = new Set<Exception>();
	let passed = true;
	for (const difference of differences) {
		const { kind, path, detail } = difference;
		const matches = exceptions.filter((entry) => covers(entry, difference));
		const line = `${kind}: ${path}: ${detail}`;
		if (matches.length === 1) {
			const [entry] = matches;
			applied.add(entry);
			messages.push(`Exception (${entry.release}): ${line}. ${entry.reason}`);
		} else {
			passed = false;
			const duplicate = matches.length > 1 ? " (duplicate exceptions)" : "";
			messages.push(`FAIL: ${line}${duplicate}`);
		}
	}

	for (const entry of exceptions) {
		if (applied.has(entry)) continue;
		passed = false;
		messages.push(`Unused exception (${entry.release}): ${entry.kind}: ${entry.path}`);
	}
	return { passed, messages };
}
