// Reads the function tables and their doc comments from the public SDK headers.
// Clang reads the headers. This file only arranges and checks what clang reports.

import { spawnSync } from "node:child_process";
import { existsSync, readFileSync } from "node:fs";
import { basename, join } from "node:path";

// The tables whose members all have a doc comment.
// A core table is not a service: each plugin gets it with its context. Add a service when its header is converted.
const coreTables = ["PluginApi"];
const services = ["ChatCommandService", "CombatService", "CustomTableService", "DataTableService", "DiagnosticsService", "EncounterService", "GameRuleService", "HttpService", "InputService", "InventoryService", "ItemInteractionService", "ItemService", "LifecycleService", "LocalizationService", "MutationService", "NetworkService", "OverlayService", "PanelService", "PluginCommunicationService", "ResourceService", "SharedEventService", "StatService", "ThreadService", "WidgetService"];

const tagValues: Record<string, string[]> = {
	side: ["client", "server", "shared"],
	thread: ["ui", "game", "ui-or-game", "callback", "owner", "any"],
	when: ["load", "active", "any"],
};

type Node = {
	id?: string; kind: string; name?: string; text?: string; param?: string; args?: string[]; inner?: Node[];
	completeDefinition?: boolean; loc?: { file?: string }; decl?: { id?: string };
	type?: { qualType: string; typeAliasDeclId?: string };
};
export type Argument = { type: string; name: string; text: string };
// One value of the enum that a function returns, and when the function returns it.
export type Result = { name: string; text: string };
export type Fn = {
	name: string; slug: string; returnType: string; args: Argument[]; paragraphs: string[]; returns: string; results: Result[];
	side: string; thread: string; when: string; since: string; isNew: boolean; example: string;
};
// What readFunction needs from the headers as a whole: the SDK release, and the value names of each enum by the id of its declaration.
type Headers = { root: string; sdkVersion: string; enums: Map<string, string[]> };
export type Table = { name: string; slug: string; header: string; core: boolean; functions: Fn[] };
// The core tables come first, then the services by name.
export type Reference = { sdkVersion: string; tables: Table[] };

const kebab = (name: string) => name.replace(/([a-z0-9])([A-Z])/g, "$1-$2").toLowerCase();
const tableSlug = (name: string) => kebab(name.replace(/Service$/, ""));
const typeText = (type: string) => type.replace(/ ([*&])/g, "$1");

function readAst(include: string): Node {
	const args = [
		"-x", "c++", "-std=c++23", "-fsyntax-only", "-Wno-pragma-once-outside-header",
		"-fcomment-block-commands=side,thread,when", "-Xclang", "-ast-dump=json",
		"-I", include, join(include, "D2RLPlugin", "api.h"),
	];
	const run = spawnSync("clang", args, { encoding: "utf8", maxBuffer: 2 ** 31 - 1 });
	if (run.error) throw new Error(`clang did not start: ${run.error.message}`);
	if (run.status !== 0) throw new Error(`clang could not read the SDK headers:\n${run.stderr}`);
	return JSON.parse(run.stdout);
}

function find(node: Node, kind: string): Node | undefined {
	if (node.kind === kind) return node;
	for (const child of node.inner ?? []) {
		const found = find(child, kind);
		if (found) return found;
	}
	return undefined;
}

function commentText(node: Node): string {
	if (node.kind === "TextComment") return node.text ?? "";
	return (node.inner ?? []).map(commentText).join(" ").replace(/\s+/g, " ").trim();
}

// Checks the @return and @retval lines against the return type. A function that returns an enum lists its values with @retval.
function checkReturn(where: string, returnNode: Node | undefined, returns: string, results: Result[], headers: Headers, errors: string[]) {
	if (returnNode?.type?.qualType === "void") return;

	const enumId = returnNode ? find(returnNode, "EnumType")?.decl?.id : undefined;
	const values = headers.enums.get(enumId ?? "");
	if (!values) {
		if (!returns) errors.push(`${where}: no @return tag`);
		if (results.length > 0) errors.push(`${where}: @retval is only for a function that returns an enum`);
		return;
	}

	if (results.length === 0) errors.push(`${where}: no @retval line for each value of ${returnNode?.type?.qualType} that the function can return`);
	const seen = new Set<string>();
	for (const result of results) {
		if (!values.includes(result.name)) errors.push(`${where}: @retval ${result.name} is not a value of ${returnNode?.type?.qualType}`);
		if (!result.text) errors.push(`${where}: @retval ${result.name} has no text`);
		if (seen.has(result.name)) errors.push(`${where}: two @retval lines for ${result.name}`);
		seen.add(result.name);
	}
}

function readFunction(headers: Headers, table: string, field: Node, alias: Node, errors: string[]): Fn | undefined {
	const where = `${table}.${field.name}`;
	const proto = find(alias, "FunctionProtoType");
	if (!proto) return undefined;

	const [returnType, ...argTypes] = (proto.inner ?? []).map((part) => typeText(part.type?.qualType ?? ""));
	const comment = (field.inner ?? []).find((part) => part.kind === "FullComment");
	if (!comment) {
		errors.push(`${where}: no doc comment (/// lines) above the member`);
		return undefined;
	}

	const paragraphs: string[] = [];
	const params: { name: string; text: string }[] = [];
	const results: Result[] = [];
	const tags: Record<string, string> = {};
	for (const part of comment.inner ?? []) {
		const text = commentText(part);
		if (part.kind === "ParagraphComment" && text) paragraphs.push(text);
		if (part.kind === "ParamCommandComment") params.push({ name: part.param ?? "", text });
		if (part.kind !== "BlockCommandComment") continue;

		if (part.name === "retval") {
			results.push({ name: part.args?.[0] ?? "", text });
		} else {
			tags[part.name ?? ""] = text;
		}
	}

	if (paragraphs.length === 0) errors.push(`${where}: no description`);
	if (params.length !== argTypes.length) errors.push(`${where}: ${params.length} @param lines for ${argTypes.length} arguments`);
	checkReturn(where, proto.inner?.[0], tags.return ?? "", results, headers, errors);
	if (!/^\d+\.\d+\.\d+$/.test(tags.since ?? "")) errors.push(`${where}: no @since tag with an SDK release such as 0.4.0`);
	for (const [tag, values] of Object.entries(tagValues)) {
		if (!values.includes(tags[tag])) errors.push(`${where}: @${tag} must be one of ${values.join(", ")}`);
	}

	const slug = kebab(field.name ?? "");
	const examplePath = join(headers.root, "docs", "examples", tableSlug(table), `${slug}.cpp`);
	return {
		name: field.name ?? "", slug, returnType, paragraphs, results,
		args: argTypes.map((type, index) => ({ type, name: params[index]?.name ?? "", text: params[index]?.text ?? "" })),
		returns: tags.return ?? "", side: tags.side, thread: tags.thread, when: tags.when, since: tags.since,
		isNew: tags.since === headers.sdkVersion,
		example: existsSync(examplePath) ? readFileSync(examplePath, "utf8").trim() : "",
	};
}

// Throws an error that lists each problem when a comment or a tag is missing or wrong.
// With only, it reads that one table, also when the table is not in a list.
export function readReference(root: string, only?: string): Reference {
	const wanted = only ? [only] : [...coreTables, ...services];
	const include = join(root, "include");
	const errors: string[] = [];
	const versionHeader = readFileSync(join(include, "D2RLPlugin", "version.h"), "utf8");
	const sdkVersion = /#define D2RL_SDK_VERSION "([^"]+)"/.exec(versionHeader)?.[1] ?? "";
	if (!sdkVersion) errors.push("version.h: D2RL_SDK_VERSION not found");

	const aliases = new Map<string, Node>();
	const enums = new Map<string, string[]>();
	const records: { node: Node; header: string }[] = [];
	let file = "";
	const walk = (node: Node) => {
		if (node.loc?.file) file = node.loc.file;
		if (node.kind === "TypeAliasDecl" && node.id) aliases.set(node.id, node);
		if (node.kind === "EnumDecl" && node.id) enums.set(node.id, (node.inner ?? []).filter((part) => part.kind === "EnumConstantDecl").map((part) => part.name ?? ""));
		if (node.kind === "CXXRecordDecl" && node.completeDefinition && wanted.includes(node.name ?? "")) records.push({ node, header: basename(file) });
		for (const child of node.inner ?? []) walk(child);
	};
	walk(readAst(include));

	for (const name of wanted) {
		if (!records.some((record) => record.node.name === name)) errors.push(`${name}: not found in the SDK headers`);
	}
	const headers: Headers = { root, sdkVersion, enums };
	const read = records.map(({ node, header }) => {
		const name = node.name ?? "";
		const functions: Fn[] = [];
		for (const field of node.inner ?? []) {
			const alias = aliases.get(field.type?.typeAliasDeclId ?? "");
			if (field.kind !== "FieldDecl" || !alias) continue;
			const fn = readFunction(headers, name, field, alias, errors);
			if (fn) functions.push(fn);
		}
		functions.sort((a, b) => a.name.localeCompare(b.name));
		return { name, slug: tableSlug(name), header, core: coreTables.includes(name), functions };
	});

	read.sort((a, b) => Number(b.core) - Number(a.core) || a.name.localeCompare(b.name));

	if (errors.length > 0) throw new Error(`${errors.length} problem(s):\n${errors.map((error) => `  ${error}`).join("\n")}`);
	return { sdkVersion, tables: read };
}
