// Reads the function tables, the types, the exports of D2RCore.dll, and their doc comments from the public SDK headers.
// Clang reads the headers. This file only arranges and checks what clang reports.

import { constants as bufferLimits } from "node:buffer";
import { spawnSync } from "node:child_process";
import { existsSync, readFileSync } from "node:fs";
import { basename, join } from "node:path";
import { readAstInner, readAstValues } from "./ast_json.ts";
import { callbackThreadLabels, originLabels, sideLabels, threadLabels, whenLabels } from "./tags.ts";

// The tables whose members all have a doc comment.
// A core table is not a service: each plugin gets it with its context. Add a service when its header is converted.
const coreTables = ["PluginApi"];
const services = ["ChatCommandService", "CombatService", "CustomTableService", "DataTableService", "DiagnosticsService", "EncounterService", "GameFunctionService", "GameRuleService", "GraphicsService", "HttpService", "InputService", "InventoryService", "ItemInteractionService", "ItemService", "LifecycleService", "LocalizationService", "MutationService", "NetworkService", "OverlayService", "PanelService", "PluginCommunicationService", "PluginDataService", "ResourceService", "SharedEventService", "SkillService", "SoundService", "StatService", "ThreadService", "UnitService", "WidgetService", "WorldService"];
// The headers whose types all have a doc comment. Add a header when its types are converted.
const typeHeaders = [
	"chat_commands.h", "client_commands.h", "combat.h", "console.h", "context.h", "custom_tables.h", "data_tables.h", "diagnostics.h", "encounters.h", "game_functions.h", "game_rules.h", "graphics.h", "handles.h",
	"hooks.h", "http.h", "input.h", "inventory.h", "item.h", "item_interactions.h", "lifecycle.h", "lifecycle_events.h", "localization.h", "mutations.h", "network.h",
	"overlay.h", "panels.h", "patching.h", "plugin_communication.h", "plugin_data.h", "plugin_files.h", "resources.h", "server_commands.h", "services.h", "shared_events.h", "skills.h", "sounds.h", "stats.h", "threads.h", "units.h", "widgets.h", "world.h",
];
// The lists of the functions that D2RCore.dll exports by ordinal: the namespace in D2RL, and the title and the path of the list page.
const exportLists: ExportListName[] = [
	{ namespace: "CoreExports", title: "D2RCore exports", slug: "core-exports" },
	{ namespace: "Reimplementations", title: "Reimplemented functions", slug: "reimplementations" },
];

// The marks of a function, of a callback type, and of each type, with the labels of their values.
type Marks = Record<string, Record<string, string>>;
const functionMarks: Marks = { side: sideLabels, thread: threadLabels, when: whenLabels };
const callbackMarks: Marks = { side: sideLabels, thread: callbackThreadLabels };
const typeMarks: Marks = { origin: originLabels };
// An export has no side: it works where D2RCore.dll runs.
const exportMarks: Marks = { thread: threadLabels };
const releasePattern = /^\d+\.\d+\.\d+$/;
// The first paragraph of a comment is the description of its wiki page, and Wiki.js refuses a longer description.
const descriptionLimit = 255;

type Loc = { file?: string; spellingLoc?: Loc; expansionLoc?: Loc };
export type Node = {
	id?: string; previousDecl?: string; kind: string; name?: string; text?: string; param?: string; args?: string[]; value?: string; inner?: Node[];
	completeDefinition?: boolean; isImplicit?: boolean; tagUsed?: string; loc?: Loc; range?: { begin?: Loc; end?: Loc }; decl?: { id?: string }; referencedDecl?: { name?: string };
	type?: { qualType: string; desugaredQualType?: string; typeAliasDeclId?: string }; fixedUnderlyingType?: { qualType: string };
	constexpr?: boolean; access?: string; size?: number; cc?: string; variadic?: boolean;
};
// A struct, an enum, or a type alias of the SDK headers. key is its full name, and scope is the namespaces and structs around it.
export type Decl = { node: Node; kind: "struct" | "enum" | "alias"; key: string; scope: string[]; header: string };
type Comment = { paragraphs: string[]; params: { name: string; text: string }[]; results: Result[]; tags: Record<string, string> };
// The values that clang computes for the size constants of the tables and for the end of each table member, by "Table.member".
type Layout = Map<string, bigint>;
// required is the size that each D2RLoader gives. ends are the other size constants of the table, by value.
// helper is the call text before the constant, for example "HasChatCommandServiceField(service, ".
type TableLayout = { required: bigint; ends: [string, bigint][]; helper: string };
// What the readers need from the headers as a whole.
type Headers = { root: string; sdkVersion: string; byKey: Map<string, Decl>; enumValues: Map<string, string[]>; tableLayouts: Map<string, TableLayout>; layout: Layout };

// A type as a page shows it. key is the full name of the SDK type that it names, or "" when it names no SDK type.
export type TypeUse = { text: string; key: string };
export type Argument = { type: TypeUse; name: string; text: string };
// One value of the enum that a function returns, and when the function returns it.
export type Result = { name: string; text: string };
export type Doc = { paragraphs: string[]; since: string; isNew: boolean };
// The call of a function, of a callback type, or of an export.
export type Call = { returnType: TypeUse; args: Argument[]; returns: string; results: Result[] };
// A call with its side and thread marks.
export type Signature = Call & { side: string; thread: string };
// fieldCheck is the call that tells if the table has the member, or "" when each D2RLoader gives the member.
export type Fn = Doc & Signature & { name: string; slug: string; when: string; example: string; fieldCheck: string };
export type Table = { name: string; slug: string; header: string; core: boolean; functions: Fn[] };
// A function that D2RCore.dll exports. name is the exported name. targetSpecific: its arguments follow the current game build.
// symbol is the name in the header without the suffix: <symbol>Info and <symbol>Fn.
export type Export = Doc & Call & { name: string; symbol: string; slug: string; thread: string; ordinal: number; targetSpecific: boolean };
type ExportListName = { namespace: string; title: string; slug: string };
// The exports of one namespace, by ordinal.
export type ExportList = ExportListName & { header: string; exports: Export[] };

// A struct field or an enum value. text is "" only for a reserved field. since is "" when the member is as old as its type.
export type Member = { name: string; text: string; since: string };
// inUnion: the field is in an anonymous union of the struct, so it shares its memory with the other fields of that union.
export type Field = Member & { type: TypeUse; inUnion: boolean };
export type EnumValue = Member & { value: string };
type TypeBase = Doc & { key: string; name: string; slug: string; origin: string };
// A handle is a type alias that is not a function type, for example Http::RequestHandle.
export type SdkType =
	| (TypeBase & { kind: "struct"; fields: Field[] })
	| (TypeBase & { kind: "enum"; underlying: string; values: EnumValue[] })
	| (TypeBase & Signature & { kind: "callback" })
	| (TypeBase & { kind: "handle"; underlying: string });
// The types of one header.
export type TypeGroup = { header: string; slug: string; types: SdkType[] };
// The core tables come first, then the services by name. The groups are in the order of their headers.
// abi is the plugin ABI of the SDK, and minAbi the oldest plugin ABI that D2RLoader loads.
export type Reference = { sdkVersion: string; abi: string; minAbi: string; tables: Table[]; groups: TypeGroup[]; exportLists: ExportList[] };
// Limits a read to one table or to the types of one header, also when it is not in a list of this file. Such a read has no exports.
export type Only = { table: string } | { header: string };

const kebab = (name: string) => name.replace(/([a-z0-9])([A-Z])/g, "$1-$2").toLowerCase();
const tableSlug = (name: string) => kebab(name.replace(/Service$/, ""));
const typeText = (type: string) => type.replace(/ ([*&])/g, "$1");
const declKinds: Record<string, Decl["kind"]> = { CXXRecordDecl: "struct", EnumDecl: "enum", TypeAliasDecl: "alias" };
export const children = (node: Node, kind: string) => (node.inner ?? []).filter((part) => part.kind === kind);

// input is a source file for clang to read from stdin, with "-" as the last argument.
function clangAstJson(include: string, args: string[], input?: string): Buffer {
	const common = ["-x", "c++", "-std=c++23", "-fsyntax-only", "-Wno-pragma-once-outside-header", "-fcomment-block-commands=side,thread,when,origin", "-Xclang", "-ast-dump=json", "-I", include];
	const run = spawnSync("clang", [...common, ...args], { input, maxBuffer: bufferLimits.MAX_LENGTH });
	if (run.error) throw new Error(`clang did not start: ${run.error.message}`);
	if (run.status !== 0) throw new Error(`clang could not read the SDK headers:\n${run.stderr}`);
	return run.stdout;
}

export function readClangDecls(include: string, args: string[], input?: string, constants?: Map<string, Node>) {
	return readDecls(readAstInner(clangAstJson(include, args, input)) as Iterable<Node>, constants);
}

export function clangAstMatches(include: string, args: string[], filter: string, input: string): Node[] {
	const json = clangAstJson(include, ["-Xclang", `-ast-dump-filter=${filter}`, ...args], input);
	return [...readAstValues(json)] as Node[];
}

export function readEvaluatedValues(node: Node): bigint[] {
	return children(node, "EnumConstantDecl").map((constant) => BigInt(find(constant, "ConstantExpr")?.value ?? -1));
}

// The constant with the size that each D2RLoader gives, when its name is not <Table>RequiredSize.
const requiredSizes: Record<string, string> = { PluginApi: "PluginApiV2Size" };

// Clang computes the size constants of the tables, and the end of each table member, as the values of one enum.
function readLayout(include: string, d2rl: Node[], tables: Decl[], errors: string[]): Pick<Headers, "layout" | "tableLayouts"> {
	const constants = d2rl.flatMap((part) => children(part, "VarDecl")).map((node) => node.name ?? "").filter((name) => /(FieldEnd|Size)$/.test(name));
	const members = tables.flatMap((decl) => children(decl.node, "FieldDecl").map((field) => ({ decl, name: field.name ?? "" })));
	const expressions = [...constants.map((name) => `D2RL::${name}`), ...members.map(({ decl, name }) => `offsetof(${decl.key}, ${name}) + sizeof(${decl.key}::${name})`)];
	const source = `#include <cstddef>\n#include <D2RLPlugin/api.h>\nenum class D2rlLayout : unsigned long long { ${expressions.map((text, index) => `v${index} = ${text}`).join(", ")} };\n`;
	const matches = clangAstMatches(include, ["-"], "D2rlLayout", source);
	if (matches.length !== 1) throw new Error("Clang did not return one SDK layout declaration.");
	const layoutEnum = find(matches[0], "EnumDecl");
	const values = readEvaluatedValues(layoutEnum ?? { kind: "" });
	if (values.length !== expressions.length) errors.push(`clang computed ${values.length} of ${expressions.length} table sizes`);

	const constantValues = constants.map((name, index) => [name, values[index] ?? -1n] as [string, bigint]);
	const layout: Layout = new Map(members.map(({ decl, name }, index) => [`${decl.node.name}.${name}`, values[constants.length + index] ?? -1n]));
	const helpers = d2rl.flatMap((part) => children(part, "FunctionDecl"));
	const tableLayouts = new Map<string, TableLayout>();
	for (const decl of tables) {
		const name = decl.node.name ?? "";
		const requiredName = requiredSizes[name] ?? `${name}RequiredSize`;
		const required = constantValues.find(([constant]) => constant === requiredName)?.[1];
		if (required === undefined) {
			errors.push(`${name}: no constant ${requiredName}`);
			continue;
		}

		const ends = constantValues.filter(([constant]) => constant.startsWith(name) && constant !== requiredName && constant !== `${name}Size`);
		const helper = helpers.find((node) => node.name === `Has${name}Field`);
		const param = children(helper ?? { kind: "" }, "ParmVarDecl")[0]?.name;
		tableLayouts.set(name, { required, ends, helper: helper && param ? `${helper.name}(${param}, ` : "" });
	}
	return { layout, tableLayouts };
}

// The call that tells if an older D2RLoader gives the member: the helper of the table with the smallest size constant that covers it.
// A constant named <Table><Member>FieldEnd wins over a smaller one of the same value.
function readFieldCheck(headers: Headers, table: string, member: string, errors: string[]): string {
	const end = headers.layout.get(`${table}.${member}`);
	const tableLayout = headers.tableLayouts.get(table);
	if (end === undefined || !tableLayout || end <= tableLayout.required) return "";

	const own = `${table}${member[0]?.toUpperCase()}${member.slice(1)}FieldEnd`;
	const covering = tableLayout.ends.filter(([, value]) => value >= end).sort((a, b) => (a[1] === b[1] ? Number(b[0] === own) - Number(a[0] === own) : a[1] < b[1] ? -1 : 1));
	if (covering.length === 0 || !tableLayout.helper) {
		errors.push(`${table}.${member}: older tables do not have this member, but no Has${table}Field helper and size constant cover it`);
		return "";
	}
	return `${tableLayout.helper}${covering[0][0]})`;
}

export function find(node: Node, kind: string): Node | undefined {
	if (node.kind === kind) return node;
	for (const child of node.inner ?? []) {
		const found = find(child, kind);
		if (found) return found;
	}
	return undefined;
}

function toDecl(node: Node, scope: string[], file: string): Decl | undefined {
	const kind = declKinds[node.kind];
	if (!kind || !node.id || !node.name || node.isImplicit) return undefined;
	if (kind === "struct" && !node.completeDefinition) return undefined;
	if (!/[\\/]D2RLPlugin[\\/][^\\/]+$/.test(file)) return undefined;
	return { node, kind, key: [...scope, node.name].join("::"), scope, header: basename(file) };
}

// Lists the structs, enums, and type aliases of the SDK headers by their full names.
// A using declaration gives a declaration a second full name, and clang writes that declaration again below it. The map then has both names for the one Decl.
// Clang writes the file of a location only when it differs from the location that it wrote before, so the walk applies each location in order.
function readDecls(nodes: Iterable<Node>, constants?: Map<string, Node>): { byKey: Map<string, Decl>; namespaces: Node[] } {
	const byId = new Map<string, Decl>();
	const byKey = new Map<string, Decl>();
	const namespaces: Node[] = [];
	let file = "";
	const apply = (loc?: Loc) => {
		for (const part of [loc?.spellingLoc, loc?.expansionLoc, loc]) {
			if (part?.file) file = part.file;
		}
	};
	const walk = (node: Node, scope: string[], publicScope: boolean) => {
		apply(node.loc);
		const found = toDecl(node, scope, file);
		if (constants && publicScope && node.kind === "VarDecl" && node.constexpr && node.name && /[\\/]D2RLPlugin[\\/][^\\/]+$/.test(file)) {
			constants.set([...scope, node.name].join("::"), node);
		}
		apply(node.range?.begin);
		apply(node.range?.end);
		if (found) {
			const id = found.node.id ?? "";
			const decl = byId.get(id) ?? found;
			byId.set(id, decl);
			byKey.set(found.key, decl);
		}

		const opensScope = node.kind === "NamespaceDecl" || found?.kind === "struct";
		const inner = opensScope ? [...scope, node.name ?? ""] : scope;
		let publicMember = node.tagUsed !== "class";
		for (const child of node.inner ?? []) {
			if (child.kind === "AccessSpecDecl") publicMember = child.access === "public";
			const namedScope = opensScope && Boolean(node.name);
			const publicChild = publicScope && publicMember && namedScope;
			walk(child, inner, publicChild);
		}
	};
	for (const node of nodes) {
		walk(node, [], true);
		if (node.kind === "NamespaceDecl" && node.name === "D2RL") namespaces.push(node);
	}
	return { byKey, namespaces };
}

// Finds the SDK type that a type text names. It looks from the inner scope outward, as C++ does.
function typeUse(qualType: string, scope: string[], byKey: Map<string, Decl>): TypeUse {
	const text = typeText(qualType);
	for (const name of qualType.match(/[A-Za-z_][\w:]*/g) ?? []) {
		for (let depth = scope.length; depth >= 0; depth -= 1) {
			const decl = byKey.get([...scope.slice(0, depth), name].join("::"));
			if (decl) return { text, key: decl.key };
		}
	}
	return { text, key: "" };
}

function commentText(node: Node): string {
	if (node.kind === "TextComment") return node.text ?? "";
	return (node.inner ?? []).map(commentText).join(" ").replace(/\s+/g, " ").trim();
}

function readComment(node: Node): Comment | undefined {
	const full = children(node, "FullComment")[0];
	if (!full) return undefined;

	const comment: Comment = { paragraphs: [], params: [], results: [], tags: {} };
	for (const part of full.inner ?? []) {
		const text = commentText(part);
		if (part.kind === "ParagraphComment" && text) comment.paragraphs.push(text);
		if (part.kind === "ParamCommandComment") comment.params.push({ name: part.param ?? "", text });
		if (part.kind !== "BlockCommandComment") continue;

		if (part.name === "retval") {
			comment.results.push({ name: part.args?.[0] ?? "", text });
		} else {
			comment.tags[part.name ?? ""] = text;
		}
	}
	return comment;
}

function readDoc(where: string, comment: Comment, sdkVersion: string, errors: string[]): Doc {
	const since = comment.tags.since ?? "";
	if (comment.paragraphs.length === 0) errors.push(`${where}: no description`);
	if ((comment.paragraphs[0]?.length ?? 0) > descriptionLimit) errors.push(`${where}: the first paragraph has more than ${descriptionLimit} characters`);
	if (!releasePattern.test(since)) errors.push(`${where}: no @since tag with an SDK release such as 0.4.0`);
	return { paragraphs: comment.paragraphs, since, isNew: since === sdkVersion };
}

function checkMarks(where: string, comment: Comment, marks: Marks, errors: string[]) {
	for (const [tag, labels] of Object.entries(marks)) {
		if (!(comment.tags[tag] in labels)) errors.push(`${where}: @${tag} must be one of ${Object.keys(labels).join(", ")}`);
	}
}

// Checks the @return and @retval lines against the return type. A function that returns an enum lists its values with @retval.
function checkReturn(where: string, returnNode: Node | undefined, comment: Comment, headers: Headers, errors: string[]) {
	if (returnNode?.type?.qualType === "void") return;

	const enumId = returnNode ? find(returnNode, "EnumType")?.decl?.id : undefined;
	const values = headers.enumValues.get(enumId ?? "");
	if (!values) {
		if (!comment.tags.return) errors.push(`${where}: no @return tag`);
		if (comment.results.length > 0) errors.push(`${where}: @retval is only for a function that returns an enum`);
		return;
	}

	if (comment.results.length === 0) errors.push(`${where}: no @retval line for each value of ${returnNode?.type?.qualType} that the function can return`);
	const seen = new Set<string>();
	for (const result of comment.results) {
		if (!values.includes(result.name)) errors.push(`${where}: @retval ${result.name} is not a value of ${returnNode?.type?.qualType}`);
		if (!result.text) errors.push(`${where}: @retval ${result.name} has no text`);
		if (seen.has(result.name)) errors.push(`${where}: two @retval lines for ${result.name}`);
		seen.add(result.name);
	}
}

// Reads the call of a function type and checks its comment. scope is the scope of the alias that declares the function type.
function readCall(where: string, proto: Node, scope: string[], comment: Comment, headers: Headers, errors: string[]): Call {
	const [returnType, ...argTypes] = (proto.inner ?? []).map((part) => typeUse(part.type?.qualType ?? "", scope, headers.byKey));
	if (comment.params.length !== argTypes.length) errors.push(`${where}: ${comment.params.length} @param lines for ${argTypes.length} arguments`);
	checkReturn(where, proto.inner?.[0], comment, headers, errors);
	return {
		returnType, returns: comment.tags.return ?? "", results: comment.results,
		args: argTypes.map((type, index) => ({ type, name: comment.params[index]?.name ?? "", text: comment.params[index]?.text ?? "" })),
	};
}

function readSignature(where: string, proto: Node, scope: string[], comment: Comment, marks: Marks, headers: Headers, errors: string[]): Signature {
	checkMarks(where, comment, marks, errors);
	return { ...readCall(where, proto, scope, comment, headers, errors), side: comment.tags.side, thread: comment.tags.thread };
}

function readFunction(headers: Headers, table: string, field: Node, alias: Decl, errors: string[]): Fn | undefined {
	const where = `${table}.${field.name}`;
	const proto = find(alias.node, "FunctionProtoType");
	if (!proto) return undefined;

	const comment = readComment(field);
	if (!comment) {
		errors.push(`${where}: no doc comment (/// lines) above the member`);
		return undefined;
	}

	const slug = kebab(field.name ?? "");
	const examplePath = join(headers.root, "docs", "examples", tableSlug(table), `${slug}.cpp`);
	return {
		name: field.name ?? "", slug, when: comment.tags.when,
		...readDoc(where, comment, headers.sdkVersion, errors),
		...readSignature(where, proto, alias.scope, comment, functionMarks, headers, errors),
		example: existsSync(examplePath) ? readFileSync(examplePath, "utf8").trim() : "",
		fieldCheck: readFieldCheck(headers, table, field.name ?? "", errors),
	};
}

function readTable(headers: Headers, decl: Decl, aliases: Map<string, Decl>, errors: string[]): Table {
	const name = decl.node.name ?? "";
	const functions: Fn[] = [];
	for (const field of children(decl.node, "FieldDecl")) {
		const alias = aliases.get(field.type?.typeAliasDeclId ?? "");
		const fn = alias ? readFunction(headers, name, field, alias, errors) : undefined;
		if (fn) functions.push(fn);
	}
	functions.sort((a, b) => a.name.localeCompare(b.name));
	return { name, slug: tableSlug(name), header: decl.header, core: coreTables.includes(name), functions };
}

// A member needs a text. Only a struct field with a name that starts with "reserved" can be without one.
function readMember(where: string, node: Node, errors: string[]): Member {
	const comment = readComment(node);
	const text = comment?.paragraphs.join(" ") ?? "";
	const since = comment?.tags.since ?? "";
	const isReservedField = node.kind === "FieldDecl" && /^reserved/.test(node.name ?? "");
	if (!text && !isReservedField) errors.push(`${where}: no doc comment (/// lines) with a text above the member`);
	if (since && !releasePattern.test(since)) errors.push(`${where}: @since must be an SDK release such as 0.4.0`);
	return { name: node.name ?? "", text, since };
}

// An enum value without a number in the header is one more than the value before it.
export function readEnumValues(where: string, node: Node, errors?: string[]): EnumValue[] {
	let next = 0n;
	return children(node, "EnumConstantDecl").map((constant) => {
		const written = find(constant, "ConstantExpr")?.value;
		const value = written === undefined ? next : BigInt(written);
		next = value + 1n;
		const member = errors ? readMember(`${where}::${constant.name}`, constant, errors) : { name: constant.name ?? "", text: "", since: "" };
		return { ...member, value: String(value) };
	});
}

// The fields of a struct in the order of the header, with the fields of each anonymous union.
// Clang also lists an implicit field without a name for the union itself. That field is not a member for a page.
type StructField = { node: Node; inUnion: boolean };
export function structFields(node: Node): StructField[] {
	return (node.inner ?? []).flatMap((part): StructField[] => {
		if (part.kind === "FieldDecl" && !part.isImplicit) return [{ node: part, inUnion: false }];
		if (part.kind === "CXXRecordDecl" && !part.name && part.tagUsed === "union") return children(part, "FieldDecl").map((field) => ({ node: field, inUnion: true }));
		return [];
	});
}

function readType(headers: Headers, decl: Decl, errors: string[]): SdkType | undefined {
	const name = decl.key.replace(/^D2RL::/, "");
	const comment = readComment(decl.node);
	if (!comment) {
		errors.push(`${name}: no doc comment (/// lines) above the type`);
		return undefined;
	}

	checkMarks(name, comment, typeMarks, errors);
	const base = { key: decl.key, name, slug: kebab(decl.node.name ?? ""), origin: comment.tags.origin, ...readDoc(name, comment, headers.sdkVersion, errors) };
	if (decl.kind === "struct") {
		const scope = [...decl.scope, decl.node.name ?? ""];
		const fields = structFields(decl.node).map((field) => {
			const type = typeUse(field.node.type?.qualType ?? "", scope, headers.byKey);
			return { ...readMember(`${name}.${field.node.name}`, field.node, errors), type, inUnion: field.inUnion };
		});
		return { ...base, kind: "struct", fields };
	}

	if (decl.kind === "enum") return { ...base, kind: "enum", underlying: decl.node.fixedUnderlyingType?.qualType ?? "int", values: readEnumValues(name, decl.node, errors) };

	const proto = find(decl.node, "FunctionProtoType");
	if (!proto) return { ...base, kind: "handle", underlying: typeText(decl.node.type?.qualType ?? "") };
	return { ...base, kind: "callback", ...readSignature(name, proto, decl.scope, comment, callbackMarks, headers, errors) };
}

function readGroup(headers: Headers, header: string, decls: Decl[], errors: string[]): TypeGroup {
	if (decls.length === 0) errors.push(`${header}: no types found in this header`);

	const types = decls.map((decl) => readType(headers, decl, errors)).filter((type) => type !== undefined);
	types.sort((a, b) => a.name.localeCompare(b.name));
	const slugCounts = new Map<string, number>();
	for (const type of types) slugCounts.set(type.slug, (slugCounts.get(type.slug) ?? 0) + 1);
	for (const type of types) {
		if ((slugCounts.get(type.slug) ?? 0) > 1) type.slug = kebab(type.name.replaceAll("::", "-"));
	}
	const bySlug = new Map<string, string>();
	for (const type of types) {
		const first = bySlug.get(type.slug);
		if (first) errors.push(`${header}: ${first} and ${type.name} get the same page path`);
		else bySlug.set(type.slug, type.name);
	}
	return { header, slug: basename(header, ".h").replace(/_/g, "-"), types };
}

// An export is the constant <Name>Info of type ExportInfo, with the exported name, the ordinal, and for a reimplementation the stability.
// The function type <Name>Fn in the same namespace has the doc comment. It can be an alias of an alias, which clang writes with the full type below it.
export type ExportEntry = { name: string; ordinal: number; stability?: string };
type ExportInfo = ExportEntry & { constant: string; symbol: string };

function readExport(headers: Headers, list: ExportListName, info: ExportInfo, errors: string[]): Export | undefined {
	const { name, ordinal, symbol, stability } = info;
	const where = `${list.namespace}::${symbol}Fn`;
	const alias = headers.byKey.get(`D2RL::${where}`);
	const proto = alias ? find(alias.node, "FunctionProtoType") : undefined;
	if (!alias || !proto) {
		errors.push(`${list.namespace}::${info.constant}: no function type ${where}`);
		return undefined;
	}

	const comment = readComment(alias.node);
	if (!comment) {
		errors.push(`${where}: no doc comment (/// lines) above the function type`);
		return undefined;
	}

	checkMarks(where, comment, exportMarks, errors);
	return {
		name, symbol, slug: kebab(name), ordinal, thread: comment.tags.thread, targetSpecific: stability === "TargetSpecific",
		...readDoc(where, comment, headers.sdkVersion, errors),
		...readCall(where, proto, alias.scope, comment, headers, errors),
	};
}

function namespaceParts(d2rl: Node[], namespace: string): Node[] {
	return d2rl.flatMap((part) => children(part, "NamespaceDecl")).filter((part) => part.name === namespace);
}

function readExportList(namespaces: Node[], list: ExportListName): ExportInfo[] {
	const infos = namespaceParts(namespaces, list.namespace).flatMap((part) => children(part, "VarDecl")).filter((node) => node.type?.qualType === "const ExportInfo");
	return infos.map((info) => {
		const values = find(info, "InitListExpr")?.inner ?? [];
		const name = JSON.parse(find(values[0] ?? info, "StringLiteral")?.value ?? '""');
		const ordinal = Number(find(values[1] ?? info, "IntegerLiteral")?.value ?? 0);
		const constant = info.name ?? "";
		const stability = values[2]?.referencedDecl?.name;
		return { name, ordinal, stability, constant, symbol: constant.replace(/Info$/, "") };
	});
}

export function readContractExports(namespaces: Node[]): (Pick<ExportEntry, "name" | "stability"> & { constant: string })[] {
	return exportLists.flatMap((list) => readExportList(namespaces, list).map(({ name, stability, constant }) => ({
		name, stability, constant: `D2RL::${list.namespace}::${constant}`,
	})));
}

function readDocumentedExportList(headers: Headers, namespaces: Node[], list: ExportListName, errors: string[]): ExportList {
	const infos = readExportList(namespaces, list);
	if (infos.length === 0) errors.push(`D2RL::${list.namespace}: no ExportInfo constants found`);

	const exports = infos.map((info) => readExport(headers, list, info, errors)).filter((item) => item !== undefined);
	exports.sort((a, b) => a.ordinal - b.ordinal);
	const header = headers.byKey.get(`D2RL::${list.namespace}::ExportInfo`)?.header ?? "";
	return { ...list, header, exports };
}

// Throws an error that lists each problem when a comment or a tag is missing or wrong.
export function readReference(root: string, only?: Only): Reference {
	const tableNames = !only ? [...coreTables, ...services] : "table" in only ? [only.table] : [];
	const headerNames = !only ? typeHeaders : "header" in only ? [only.header] : [];
	const include = join(root, "include");
	const errors: string[] = [];
	const versionHeader = readFileSync(join(include, "D2RLPlugin", "version.h"), "utf8");
	const sdkVersion = /#define D2RL_SDK_VERSION "([^"]+)"/.exec(versionHeader)?.[1] ?? "";
	if (!sdkVersion) errors.push("version.h: D2RL_SDK_VERSION not found");
	const abi = /#define D2RL_PLUGIN_ABI_VERSION\s+(\d+)/.exec(versionHeader)?.[1] ?? "";
	const minAbi = /#define D2RL_PLUGIN_MIN_ABI_VERSION\s+(\d+)/.exec(versionHeader)?.[1] ?? "";
	if (!abi || !minAbi) errors.push("version.h: D2RL_PLUGIN_ABI_VERSION or D2RL_PLUGIN_MIN_ABI_VERSION not found");

	const { byKey, namespaces } = readClangDecls(include, [join(include, "D2RLPlugin", "api.h")]);
	const decls = [...new Set(byKey.values())];
	const aliases = new Map(decls.filter((decl) => decl.kind === "alias").map((decl) => [decl.node.id ?? "", decl]));
	const enumValues = new Map(decls.filter((decl) => decl.kind === "enum").map((decl) => [decl.node.id ?? "", children(decl.node, "EnumConstantDecl").map((part) => part.name ?? "")]));

	// A function table and the function types of its members are not types of a group. Their pages are the function pages.
	const allTables = [...coreTables, ...services, ...tableNames];
	const isTable = (decl: Decl) => decl.kind === "struct" && allTables.includes(decl.node.name ?? "");
	const tableFunctionTypes = new Set(decls.filter(isTable).flatMap((decl) => children(decl.node, "FieldDecl").map((field) => field.type?.typeAliasDeclId ?? "")));
	const isGroupType = (decl: Decl) => !isTable(decl) && !tableFunctionTypes.has(decl.node.id ?? "");

	for (const name of tableNames) {
		if (!decls.some((decl) => isTable(decl) && decl.node.name === name)) errors.push(`${name}: not found in the SDK headers`);
	}
	const tableDecls = decls.filter((decl) => isTable(decl) && tableNames.includes(decl.node.name ?? ""));
	const headers: Headers = { root, sdkVersion, byKey, enumValues, ...readLayout(include, namespaces, tableDecls, errors) };
	const tables = tableDecls.map((decl) => readTable(headers, decl, aliases, errors));
	tables.sort((a, b) => Number(b.core) - Number(a.core) || a.name.localeCompare(b.name));
	const groups = headerNames.map((header) => readGroup(headers, header, decls.filter((decl) => decl.header === header && isGroupType(decl)), errors));
	const lists = only ? [] : exportLists.map((list) => readDocumentedExportList(headers, namespaces, list, errors));

	if (errors.length > 0) throw new Error(`${errors.length} problem(s):\n${errors.map((error) => `  ${error}`).join("\n")}`);
	return { sdkVersion, abi, minAbi, tables, groups, exportLists: lists };
}
