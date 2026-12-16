import assert from "node:assert/strict";
import { readAstInner, readAstValues } from "./ast_json.ts";
import { checkContracts } from "./contract_compare.ts";
import type { Baseline, Exception } from "./contract_compare.ts";
import type { Contract } from "./contract_headers.ts";

const astCases: [label: string, bytes: string, expected: unknown[] | RegExp, filtered?: boolean][] = [
	["brackets and braces within a string", '{"inner":[{"text":"[{}]"},{"text":"\u00e9"}]}', [{ text: "[{}]" }, { text: "\u00e9" }]],
	["escaped quote and trailing backslash", String.raw`{"inner":[{"text":"say \"hi\""},{"text":"ends\\"}]}`, [{ text: 'say "hi"' }, { text: "ends\\" }]],
	["nested inner before root inner", '{"range":{"inner":[0]},"inner":[{"id":1}],"kind":"TranslationUnitDecl"}', [{ id: 1 }]],
	["empty inner", ' {"inner":[]}\r\n\t', []],
	["cut stream", '{"inner":[{"id":1}]', /ended before the root/],
	["root is an array", '[{"inner":[]}]', /one root object/],
	["missing inner", '{"range":{"inner":[]}}', /one root object/],
	["inner is not an array", '{"inner":{}}', /one root object/],
	["duplicate inner", '{"inner":[],"inner":[]}', /one root object/],
	["trailing bytes", '{"inner":[]} {}', /bytes after the root/],
	["separate filtered roots", '{"name":"a","inner":[]}\r\n{"name":"b"}\n', [{ name: "a", inner: [] }, { name: "b" }], true],
];

for (const [label, bytes, expected, filtered = false] of astCases) {
	const read = filtered ? readAstValues : readAstInner;
	const result = () => [...read(Buffer.from(bytes))];
	if (expected instanceof RegExp) assert.throws(result, expected, label);
	else assert.deepEqual(result(), expected, label);
}

const table = "D2RL::Table";
const tableSize = `${table}Size`;
const tableRequiredSize = `${table}RequiredSize`;
const api = "D2RL::PluginApi";
const fullSize = `${api}FullSize`;
const requiredSize = `${api}Size`;
const old: Contract = {
	schema: 1,
	structs: {
		[api]: { size: 272, align: 8, sizeField: "apiSize", fields: [
			{ name: "apiSize", offset: 0, size: 4, shape: "u32" },
			{ name: "getLoaderSetting", offset: 264, size: 8, shape: "fn(ptr)->i32" },
		] },
		Request: { size: 8, align: 4, sizeField: "structSize", fields: [
			{ name: "structSize", offset: 0, size: 4, shape: "u32" },
			{ name: "code", offset: 4, size: 4, shape: "i32" },
		] },
		[table]: { size: 16, align: 8, sizeField: "serviceSize", fields: [
			{ name: "serviceSize", offset: 0, size: 4, shape: "u32" },
			{ name: "read", offset: 8, size: 8, shape: "fn(ptr)->i32" },
		] },
	},
	services: { [table]: { id: 1, abi: 1, slots: [{ name: "read", offset: 8, signature: "fn(ptr)->i32" }] } },
	enums: { Result: { width: 4, values: { Success: 0 } } },
	constants: { Limit: 10, RequestRequiredSize: 8, [tableSize]: 16, [tableRequiredSize]: 16, [fullSize]: 272, [requiredSize]: 224 },
	exports: [{ name: "Version", ordinal: 1 }],
	probe: { version: "0.5.0", files: { "plugin.cpp": "old", "../probe_context.h": "old" } },
};

function appendSlot(contract: Contract) {
	const signature = "fn(ptr)->void";
	contract.services[table].slots.push({ name: "write", offset: 16, signature });
	contract.structs[table].fields.push({ name: "write", offset: 16, size: 8, shape: signature });
	contract.structs[table].size = 24;
}

function appendField(contract: Contract) {
	contract.structs.Request.fields.push({ name: "extra", offset: 8, size: 4, shape: "u32" });
	contract.structs.Request.size = 12;
}

function appendApiSlot(contract: Contract) {
	contract.structs[api].fields.push({ name: "extra", offset: 272, size: 8, shape: "fn(ptr)->void" });
	contract.structs[api].size = 280;
	contract.constants[fullSize] = 280;
}

const exception: Exception = { kind: "value", path: "0.5.0/constants/Limit", release: "0.6.0", reason: "Approved limit change" };
const probe = { kind: "probe hash", path: "0.5.0/probe/files/plugin.cpp", release: "0.6.0", reason: "Approved probe change" };
const pinned = { ...probe, newHash: "a".repeat(64) };
const replaceProbe = (_: Contract, baseline: Baseline) => { baseline.probe!.files["plugin.cpp"] = pinned.newHash; };
const changeLimit = (contract: Contract) => { contract.constants.Limit++; };
type Case = [label: string, edit: (next: Contract, baseline: Baseline) => void, diagnostic?: string, exceptions?: Exception[]];
const cases: Case[] = [
	["moved field", (next) => { next.structs.Request.fields[1].offset++; }, "offset: 0.5.0/structs/Request/fields/code"],
	["changed size", (next) => { next.structs.Request.size++; }, "size: 0.5.0/structs/Request"],
	["changed slot signature", (next) => {
		next.services[table].slots[0].signature = "fn(ptr)->void";
		next.structs[table].fields[1].shape = "fn(ptr)->void";
	}, `signature: 0.5.0/services/${table}/slots/read`],
	["changed enum value", (next) => { next.enums.Result.values.Success++; }, "value: 0.5.0/enums/Result/values/Success"],
	["changed constant", changeLimit, "value: 0.5.0/constants/Limit"],
	["larger required size", (next) => { next.constants.RequestRequiredSize++; }, "required size: 0.5.0/constants/RequestRequiredSize"],
	["removed entry", (next) => { next.exports = []; }, "removed: 0.5.0/exports/Version"],
	["changed export ordinal", (next) => { next.exports[0].ordinal++; }, "ordinal: 0.5.0/exports/Version"],
	["renamed field", (next) => { next.structs.Request.fields[1].name = "status"; }, "source change: 0.5.0/structs/Request/fields/code"],
	["slot at the end", appendSlot],
	["optional PluginApi slot", appendApiSlot],
	["larger required PluginApi prefix", (next) => {
		appendApiSlot(next);
		next.constants[requiredSize] = 280;
	}, `required size: 0.5.0/constants/${requiredSize}`],
	["moved PluginApi slot", (next) => {
		appendApiSlot(next);
		next.structs[api].fields[1].offset -= 8;
	}, `offset: 0.5.0/structs/${api}/fields/getLoaderSetting`],
	["slot at the end with a larger table size constant", (next) => {
		appendSlot(next);
		next.constants[tableSize] = 24;
	}],
	["slot at the end with a larger required size", (next) => {
		appendSlot(next);
		next.constants[tableRequiredSize] = 24;
	}, `required size: 0.5.0/constants/${tableRequiredSize}`],
	["field at the end", appendField],
	["field inside the old layout", (next) => {
		appendField(next);
		next.structs.Request.fields[2].offset = 4;
	}, "added before end: 0.5.0/structs/Request/fields/extra"],
	["new enum value", (next) => { next.enums.Result.values.Failure = 1; }],
	["new struct", (next) => { next.structs.Options = { size: 1, align: 1, fields: [], sizeField: null }; }],
	["changed probe", (_, baseline) => { baseline.probe!.files["plugin.cpp"] = "new"; }, "probe hash: 0.5.0/probe/files/plugin.cpp"],
	["changed shared probe header", (_, baseline) => {
		baseline.probe!.files["../probe_context.h"] = "new";
	}, "probe hash: 0.5.0/probe/files/../probe_context.h"],
	["missing probe file", (_, baseline) => { delete baseline.probe!.files["plugin.cpp"]; }, "removed: 0.5.0/probe/files/plugin.cpp"],
	["listed exception", changeLimit, "Exception (0.6.0): value: 0.5.0/constants/Limit", [exception]],
	["unmatched exception", () => {}, "Unused exception (0.6.0): value: 0.5.0/constants/Limit", [exception]],
	["exact probe exception", replaceProbe, `Exception (0.6.0): probe hash: ${probe.path}`, [pinned]],
	["missing replacement hash", replaceProbe, `FAIL: probe hash: ${probe.path}`, [probe]],
	["unused probe exception", () => {}, `Unused exception (0.6.0): probe hash: ${probe.path}`, [pinned]],
	["later probe change", (_, baseline) => { baseline.probe!.files["plugin.cpp"] = "b".repeat(64); }, `FAIL: probe hash: ${probe.path}`, [pinned]],
];

for (const [label, edit, diagnostic, exceptions = []] of cases) {
	const next = structuredClone(old);
	const baseline: Baseline = { version: "0.5.0", contract: old, probe: structuredClone(old.probe) };
	edit(next, baseline);
	const result = checkContracts([baseline], next, exceptions);
	const shouldPass = !diagnostic || diagnostic.startsWith("Exception ");
	assert.equal(result.passed, shouldPass, `${label}: ${result.messages.join("\n")}`);
	if (diagnostic) assert.ok(result.messages.some((message) => message.includes(diagnostic)), label);
	else assert.deepEqual(result.messages, [], label);
}
console.log(`SDK contract comparison: ${cases.length} cases passed.`);
