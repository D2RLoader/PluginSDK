import { readdirSync, readFileSync } from "node:fs";
import { join } from "node:path";
import { children, clangAst, find, readContractExports, readDecls, readEnumValues, readEvaluatedValues, structFields } from "./read.ts";
import type { Decl, ExportEntry, Node } from "./read.ts";

export type Field = { name: string; offset: number; size: number; shape: string };
export type Struct = { size: number; align: number; sizeField: string | null; fields: Field[] };
export type Slot = { name: string; offset: number; signature: string };
export type Service = { id: number; abi: number | null; slots: Slot[] };
export type Enum = { width: number; values: Record<string, number> };
export type Probe = { version: string; files: Record<string, string> };
export type Contract = {
	schema: 1;
	structs: Record<string, Struct>;
	services: Record<string, Service>;
	enums: Record<string, Enum>;
	constants: Record<string, number>;
	exports: ExportEntry[];
	probe?: Probe;
};

const target = "--target=x86_64-pc-windows-msvc";
const sizeFields = new Set(["apiSize", "contextSize", "infoSize", "registrationSize", "serviceSize", "structSize"]);
const builtinShapes = new Map(Object.entries({
	void: "void", bool: "bool", char: "i8", "signed char": "i8", "unsigned char": "u8",
	short: "i16", "unsigned short": "u16", int: "i32", "unsigned int": "u32", long: "i32", "unsigned long": "u32",
	"long long": "i64", "unsigned long long": "u64", wchar_t: "u16", char8_t: "u8", char16_t: "u16", char32_t: "u32",
	float: "f32", double: "f64", "long double": "f64", "std::nullptr_t": "ptr",
}));

function exactNumber(value: bigint, label: string): number {
	const number = Number(value);
	if (BigInt(number) !== value) throw new Error(`${label}: ${value} is not an exact JSON number.`);
	return number;
}

// One Clang call evaluates layout and constants, and gives the type AST for each field.
class Measurements {
	readonly values = new Map<string, string>();
	readonly types = new Map<string, string>();

	measure(include: string, headers: string): { value: (key: string) => bigint; type: (key: string) => Node } {
		const values = [...this.values].map(([, expression], index) => `v${index} = ${expression}`);
		const types = [...this.types].map(([, expression], index) => `using t${index} = ${expression};`);
		const source = `${headers}
#include <cstddef>
#include <type_traits>
namespace D2rlContract {
${numericHelpers}
enum class Values : unsigned long long { ${values.join(",\n")} };
${types.join("\n")}
}
`;
		const ast = clangAst(include, [target, "-Xclang", "-ast-dump-filter=D2rlContract", "-"], source);
		const valueEnum = children(ast, "EnumDecl")[0];
		if (!valueEnum) throw new Error("Clang did not return the ABI measurement enum.");

		const evaluated = readEvaluatedValues(valueEnum);
		const typeNodes = children(ast, "TypeAliasDecl").map((node) => node.inner?.[0]);
		const byValue = indexMeasurements(this.values, evaluated);
		const byType = indexMeasurements(this.types, typeNodes);
		return {
			value: (key) => getMeasurement(byValue, key),
			type: (key) => getMeasurement(byType, key),
		};
	}
}

function indexMeasurements<T>(expressions: Map<string, string>, results: T[]): Map<string, T> {
	if (expressions.size !== results.length) throw new Error("Clang did not return all ABI measurements.");
	return new Map([...expressions.keys()].map((key, index) => [key, results[index]]));
}

function getMeasurement<T>(results: Map<string, T>, key: string): NonNullable<T> {
	const value = results.get(key);
	if (value == null || value === -1n) throw new Error(`${key}: Clang did not return an ABI measurement.`);
	return value;
}

// Kind 0 is outside the numeric map. Kinds 1 and 2 preserve the sign through the unsigned measurement enum.
const numericHelpers = `
template<class T> constexpr auto Scalar(T value) {
	if constexpr (std::is_enum_v<T>) return static_cast<__underlying_type(T)>(value);
	else return value;
}
template<class T> constexpr unsigned Kind(T value) {
	if constexpr (std::is_integral_v<decltype(Scalar(value))>) return Scalar(value) < 0 ? 2 : 1;
	else return 0;
}
template<class T> constexpr unsigned long long Bits(T value) {
	if constexpr (std::is_integral_v<decltype(Scalar(value))>) return static_cast<unsigned long long>(Scalar(value));
	else return 0;
}`;

type Measure = ReturnType<Measurements["measure"]>;

function fieldMembers(decl: Decl): string[] {
	return structFields(decl.node).map(({ node }) => {
		if (!node.name) throw new Error(`${decl.key}: field has no name.`);
		return node.name;
	});
}

function measureDecl(result: Measurements, key: string, decl: Decl) {
	result.values.set(key, `sizeof(${key})`);
	result.types.set(key, key);
	if (decl.kind === "enum") {
		result.types.set(`${key}.underlying`, `__underlying_type(${key})`);
		return;
	}

	result.values.set(`${key}.align`, `alignof(${key})`);
	for (const name of fieldMembers(decl)) {
		const field = `${key}.${name}`;
		result.values.set(`${field}.offset`, `offsetof(${key}, ${name})`);
		result.values.set(`${field}.size`, `sizeof(${key}::${name})`);
		result.types.set(field, `decltype(${key}::${name})`);
	}
}

function readMacroNames(include: string): string[] {
	return ["version.h", "resource.h"].flatMap((file) => {
		const header = readFileSync(join(include, "D2RLPlugin", file), "utf8");
		const macros = header.matchAll(/^\s*#\s*define[ \t]+(\w+)[ \t]+(\S+)/gm);
		// Ignore strings and the declaration annotation. Neither is a numeric constant.
		return [...macros].filter(([, name, token]) => name !== "D2RL_PLUGIN_EXPORT" && !token.startsWith('"')).map(([, name]) => name);
	});
}

function readConstants(names: string[], measure: Measure): Record<string, number> {
	const constants: Record<string, number> = Object.create(null);
	for (const name of names) {
		const kind = measure.value(`${name}.kind`);
		if (kind === 0n) continue;

		const bits = measure.value(`${name}.bits`);
		const value = kind === 2n ? BigInt.asIntN(64, bits) : bits;
		constants[name] = exactNumber(value, name);
	}
	return constants;
}

function canonicalType(node: Node): Node {
	switch (node.kind) {
		case "AdjustedType": case "AttributedType": case "DecltypeType": case "ElaboratedType":
		case "ParenType": case "QualType": case "SubstTemplateTypeParmType": case "TypedefType": case "UnaryTransformType": case "UsingType": {
			const inner = node.inner?.at(-1);
			if (inner) return canonicalType(inner);
		}
	}
	return node;
}

class Shapes {
	readonly named = new Map<string, string>();

	add(key: string, decl: Decl, measure: Measure) {
		const type = canonicalType(measure.type(key));
		const id = type.decl?.id;
		if (!id) throw new Error(`${key}: Clang did not identify the type.`);

		const size = measure.value(key);
		const shape = decl.kind === "enum"
			? `enum:${this.of(measure.type(`${key}.underlying`))}`
			: `struct:${size}/${measure.value(`${key}.align`)}`;
		this.named.set(id, shape);
	}

	of(node: Node): string {
		const type = canonicalType(node);
		switch (type.kind) {
			case "PointerType": {
				const pointed = canonicalType(type.inner![0]);
				return pointed.kind === "FunctionProtoType" ? this.functionShape(pointed) : "ptr";
			}
			case "LValueReferenceType": case "RValueReferenceType": return "ptr";
			case "FunctionProtoType": return this.functionShape(type);
			case "ConstantArrayType": return `array:${type.size}:${this.of(type.inner![0])}`;
			case "RecordType": case "EnumType": {
				const shape = this.named.get(type.decl?.id ?? "");
				if (shape) return shape;
				break;
			}
			case "BuiltinType": {
				const shape = builtinShapes.get(type.type?.qualType ?? "");
				if (shape) return shape;
				break;
			}
		}
		throw new Error(`Unsupported ABI type: ${type.type?.qualType} (${type.kind}).`);
	}

	functionShape(type: Node): string {
		const [result, ...params] = type.inner!;
		const args = params.map((param) => this.of(param));
		if (type.variadic) args.push("...");
		const call = type.cc === "cdecl" ? "fn" : `fn:${type.cc}`;
		return `${call}(${args.join(",")})->${this.of(result)}`;
	}
}

function readStruct(key: string, decl: Decl, measure: Measure, shapes: Shapes): Struct {
	const fields = fieldMembers(decl).map((name) => {
		const field = `${key}.${name}`;
		const shape = shapes.of(measure.type(field));
		return { name, offset: Number(measure.value(`${field}.offset`)), size: Number(measure.value(`${field}.size`)), shape };
	});
	fields.sort((a, b) => a.offset - b.offset);
	const first = fields[0];
	const sizeField = first?.offset === 0 && first.shape === "u32" && sizeFields.has(first.name) ? first.name : null;
	return { size: Number(measure.value(key)), align: Number(measure.value(`${key}.align`)), sizeField, fields };
}

function readService(key: string, decl: Decl, layout: Struct, constants: Contract["constants"]): Service | undefined {
	const id = constants[`${key}::Id`];
	if (id === undefined) return undefined;

	const idNode = children(decl.node, "VarDecl").find((node) => node.name === "Id");
	const idType = idNode?.type?.desugaredQualType ?? idNode?.type?.qualType;
	if (!/^(const )?(D2RL::)?ServiceId$/.test(idType ?? "")) return undefined;

	const abi = constants[`${key}::AbiVersion`] ?? null;
	const slots = layout.fields.filter((field) => /^fn[(:]/.test(field.shape)).map(({ name, offset, shape }) => ({ name, offset, signature: shape }));
	return { id, abi, slots };
}

type LayoutDeclarations = { records: Map<string, Decl>; constants: string[]; exports: ReturnType<typeof readContractExports> };

function readDeclarations(include: string, source: string): LayoutDeclarations {
	const ast = clangAst(include, [target, "-"], source);
	const constants = new Map<string, Node>();
	const decls = readDecls(ast, constants);
	const records = new Map([...decls].filter(([, decl]) => decl.kind === "enum" || decl.node.tagUsed === "struct" || decl.node.tagUsed === "union"));
	const exports = readContractExports(ast);
	return { records, constants: [...constants.keys(), ...readMacroNames(include)], exports };
}

function readExports(decls: LayoutDeclarations["exports"], measure: Measure): ExportEntry[] {
	const names = new Set<string>();
	const ordinals = new Set<number>();
	const exports: ExportEntry[] = [];
	for (const { name, constant, stability } of decls) {
		const ordinal = Number(measure.value(`${constant}.ordinal`));
		if (!name || names.has(name)) throw new Error(`${constant}: missing or duplicate export name ${name}.`);
		if (ordinal < 1 || ordinals.has(ordinal)) throw new Error(`${constant}: invalid or duplicate export ordinal ${ordinal}.`);

		names.add(name);
		ordinals.add(ordinal);
		exports.push({ name, ordinal, stability });
	}
	return exports.sort((a, b) => a.ordinal - b.ordinal);
}

function makeContract(decls: LayoutDeclarations, measure: Measure): Contract {
	const constants = readConstants(decls.constants, measure);
	const contract: Contract = { schema: 1, structs: {}, services: {}, enums: {}, constants, exports: readExports(decls.exports, measure) };
	const shapes = new Shapes();
	for (const [key, decl] of decls.records) shapes.add(key, decl, measure);
	for (const [key, decl] of decls.records) {
		if (decl.kind === "enum") {
			const values = readEnumValues(key, decl.node).map(({ name, value }) => [name, exactNumber(BigInt(value), `${key}::${name}`)]);
			contract.enums[key] = { width: Number(measure.value(key)), values: Object.fromEntries(values) };
			continue;
		}

		const layout = readStruct(key, decl, measure, shapes);
		contract.structs[key] = layout;
		const service = readService(key, decl, layout, constants);
		if (service) contract.services[key] = service;
	}
	return contract;
}

export function readContract(include: string): Contract {
	const headers = readdirSync(join(include, "D2RLPlugin")).filter((file) => file.endsWith(".h")).sort();
	const source = headers.map((file) => `#include <D2RLPlugin/${file}>\n`).join("");
	const decls = readDeclarations(include, source);
	const measures = new Measurements();
	for (const [key, decl] of decls.records) measureDecl(measures, key, decl);
	for (const { constant } of decls.exports) measures.values.set(`${constant}.ordinal`, `${constant}.ordinal`);
	for (const constant of decls.constants) {
		measures.values.set(`${constant}.kind`, `Kind(${constant})`);
		measures.values.set(`${constant}.bits`, `Bits(${constant})`);
	}

	return makeContract(decls, measures.measure(include, source));
}
