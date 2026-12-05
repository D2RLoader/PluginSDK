// Turns the functions and types that read.ts found into wiki pages and the sidebar menu.
// A page is HTML. reference.css gives the d2rl classes their look, and the wiki theme colors the hljs classes.

import type { Doc, Fn, Member, Reference, Result, SdkType, Signature, Table, TypeGroup, TypeUse } from "./read.ts";
import { callbackThreadLabels, originLabels, sideLabels, threadLabels, whenLabels } from "./tags.ts";

// A page that is not browsable is not in the "In this folder" list of the wiki. The sidebar menu lists it instead.
export type Page = { path: string; title: string; description: string; content: string; browsable: boolean };
export type NavItem = { type: "header" | "link"; label: string; icon?: string; target?: string; children?: NavItem[] };

// What each page needs from the reference as a whole.
// link is the address of the index page, and base is its wiki path, for example sdk/api.
// types gives the address for each SDK type that has one, by the key of the type.
// uses gives the links to the functions and types that name an SDK type, by the key of the type.
type Site = { link: string; base: string; sdkVersion: string; types: Map<string, string>; uses: Map<string, string[]> };
type Row = { type: TypeUse; name: string; text: string };

// The sidebar icon of a function carries its side and its NEW state: [normal, new].
// reference.css draws these icons as colored squares and adds the NEW badge.
const sideIcons: Record<string, [string, string]> = {
	client: ["mdi:monitor", "mdi:monitor-star"],
	server: ["mdi:server", "mdi:server-plus"],
	shared: ["mdi:swap-horizontal", "mdi:swap-horizontal-circle"],
};
const typesIcon = "mdi:shape-outline";

// The kinds of types in the order of their sections on the page of a header.
const kindSections: [SdkType["kind"], string, string][] = [["struct", "Structs", "Struct"], ["enum", "Enums", "Enum"], ["callback", "Callback types", "Callback type"], ["handle", "Handles", "Handle"]];
const reservedText = "Reserved for a later SDK release. Keep it zero.";

const esc = (text: string) => text.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;").replace(/"/g, "&quot;");
const mark = (side: string) => `<span class="d2rl-mark d2rl-${side}" title="${sideLabels[side]}"></span>`;
const type = (text: string) => `<span class="d2rl-type">${esc(text)}</span>`;
const newBadge = (isNew: boolean) => (isNew ? ' <span class="d2rl-new">NEW</span>' : "");
const isNative = (item: SdkType) => item.origin === "game";
const nativeBadge = (item: SdkType) => (isNative(item) ? ` <span class="d2rl-native" title="${originLabels.game}">D2R</span>` : "");
const tagRow = (tags: string[]) => `<div class="d2rl-tags">${tags.map((tag) => `<span>${tag}</span>`).join("")}</div>`;
const plural = (count: number, word: string) => `${count} ${word}${count === 1 ? "" : "s"}`;
// The path of a table page below the reference. A core table is not below services/.
const tablePath = (table: Table) => (table.core ? table.slug : `services/${table.slug}`);
const groupPath = (group: TypeGroup) => `types/${group.slug}`;

// A type name is a link when the SDK type that it names has an address.
function typeLink(site: Site, use: TypeUse): string {
	const href = site.types.get(use.key);
	return href ? `<a class="d2rl-type" href="${href}">${esc(use.text)}</a>` : type(use.text);
}

const cppKeywords = "auto|bool|break|case|char|class|const|constexpr|continue|default|delete|do|double|else|enum|false|float|for|if|inline|int|long|namespace|new|noexcept|nullptr|return|short|signed|sizeof|static|struct|switch|true|unsigned|using|void|while";
const cppToken = new RegExp(`(//[^\\n]*|/\\*[\\s\\S]*?\\*/)|("(?:\\\\.|[^"\\\\\\n])*"|'(?:\\\\.|[^'\\\\\\n])*')|\\b(${cppKeywords})\\b|\\b(\\d[\\w.]*)`, "g");
const cppTokenKinds = ["comment", "string", "keyword", "number"];

// Marks comments, strings, keywords, and numbers of a C++ example with the classes of the wiki code blocks.
function highlight(code: string): string {
	let html = "";
	let end = 0;
	for (const match of code.matchAll(cppToken)) {
		const kind = cppTokenKinds[match.slice(1).findIndex(Boolean)];
		html += `${esc(code.slice(end, match.index))}<span class="hljs-${kind}">${esc(match[0])}</span>`;
		end = match.index + match[0].length;
	}
	return html + esc(code.slice(end));
}

// text is HTML.
function rows(site: Site, items: Row[]): string {
	const lines = items.map((item, index) => `<div><span class="d2rl-n">${index + 1}</span><div>${typeLink(site, item.type)} ${esc(item.name)}<br>${item.text}</div></div>`);
	return `<div class="d2rl-args">\n${lines.join("\n")}\n</div>`;
}

function resultTable(results: Result[]): string {
	const lines = results.map((result) => `<tr><td>${type(result.name)}</td><td>${esc(result.text)}</td></tr>`);
	return `<table class="d2rl-results"><thead><tr><th>Value</th><th>When</th></tr></thead><tbody>\n${lines.join("\n")}\n</tbody></table>`;
}

// The text of a struct field or an enum value, with its release when the member is newer than its type.
function memberText(site: Site, member: Member): string {
	const since = member.since ? ` <span class="d2rl-since">Since SDK ${esc(member.since)}</span>${newBadge(member.since === site.sdkVersion)}` : "";
	return `${esc(member.text || reservedText)}${since}`;
}

const signatureLine = (site: Site, name: string, call: Signature) =>
	`<div class="d2rl-signature">${typeLink(site, call.returnType)} ${esc(name)}( ${call.args.map((arg) => `${typeLink(site, arg.type)} ${esc(arg.name)}`).join(", ")} )</div>`;

// The sections "Arguments" and "Returns" of a function or of a callback type.
function callSections(site: Site, call: Signature): string[] {
	const parts: string[] = [];
	if (call.args.length > 0) parts.push("<h2>Arguments</h2>", rows(site, call.args.map((arg) => ({ ...arg, text: esc(arg.text) }))));
	if (call.returns || call.results.length > 0) parts.push("<h2>Returns</h2>", rows(site, [{ type: call.returnType, name: "", text: esc(call.returns || "One of these values:") }]));
	if (call.results.length > 0) parts.push(resultTable(call.results));
	return parts;
}

const moreParagraphs = (doc: Doc) => doc.paragraphs.slice(1).map((text) => `<p>${esc(text)}</p>`);

function functionPage(site: Site, table: Table, fn: Fn): Page {
	const path = `${tablePath(table)}/${fn.slug}`;
	const tags = [`${mark(fn.side)}${sideLabels[fn.side]}`, threadLabels[fn.thread], whenLabels[fn.when], `Since SDK ${esc(fn.since)}`, `D2RLPlugin/${esc(table.header)}`];
	const parts = [signatureLine(site, fn.name, fn), tagRow(tags), ...moreParagraphs(fn), ...callSections(site, fn)];
	if (fn.example) parts.push("<h2>Example</h2>", `<pre class="codeblock hljs"><code class="language-cpp">${highlight(fn.example)}\n</code></pre>`);
	parts.push(`<p class="d2rl-up"><a href="${site.link}/${tablePath(table)}">All functions of ${esc(table.name)}</a></p>`);
	return { path: `${site.base}/${path}`, title: `${table.name}.${fn.name}`, description: fn.paragraphs[0], content: `${parts.join("\n\n")}\n`, browsable: false };
}

function tablePage(site: Site, table: Table, group: TypeGroup | undefined): Page {
	const path = tablePath(table);
	const lines = table.functions.map((fn) =>
		`<tr><td>${mark(fn.side)}<a href="${site.link}/${path}/${fn.slug}">${esc(fn.name)}</a>${newBadge(fn.isNew)}</td><td>${esc(fn.paragraphs[0])}</td><td>${esc(fn.since)}</td></tr>`);
	const parts = [`<table class="d2rl-functions"><thead><tr><th>Function</th><th>What it does</th><th>Since</th></tr></thead><tbody>\n${lines.join("\n")}\n</tbody></table>`];
	if (group) parts.push(`<p class="d2rl-up"><a href="${site.link}/${groupPath(group)}">The types of D2RLPlugin/${esc(group.header)}</a></p>`);
	const description = `The ${table.functions.length} functions of ${table.name}, declared in D2RLPlugin/${table.header}.`;
	return { path: `${site.base}/${path}`, title: table.name, description, content: `${parts.join("\n\n")}\n`, browsable: true };
}

// The tags and the sections of a type page that differ by the kind of the type.
function typeBody(site: Site, item: SdkType): { tags: string[]; parts: string[] } {
	if (item.kind === "struct") {
		const unionNote = ' <span class="d2rl-since">Union field</span>';
		const lines = item.fields.map((field) =>
			`<tr><td><span class="d2rl-name">${esc(field.name)}</span></td><td>${typeLink(site, field.type)}</td><td>${memberText(site, field)}${field.inUnion ? unionNote : ""}</td></tr>`);
		const fields = `<table class="d2rl-fields"><thead><tr><th>Field</th><th>Type</th><th>Meaning</th></tr></thead><tbody>\n${lines.join("\n")}\n</tbody></table>`;
		return { tags: ["Struct"], parts: ["<h2>Fields</h2>", fields] };
	}

	if (item.kind === "enum") {
		const lines = item.values.map((value) => `<tr><td>${type(value.name)}</td><td>${esc(value.value)}</td><td>${memberText(site, value)}</td></tr>`);
		const values = `<table class="d2rl-results"><thead><tr><th>Value</th><th>Number</th><th>Meaning</th></tr></thead><tbody>\n${lines.join("\n")}\n</tbody></table>`;
		return { tags: ["Enum", type(item.underlying)], parts: ["<h2>Values</h2>", values] };
	}

	if (item.kind === "callback") {
		const tags = ["Callback type", `${mark(item.side)}${sideLabels[item.side]}`, callbackThreadLabels[item.thread]];
		return { tags, parts: callSections(site, item) };
	}
	return { tags: ["Handle", type(item.underlying)], parts: [] };
}

// A handle has no page of its own. The page of its header describes it.
function typePage(site: Site, group: TypeGroup, item: SdkType): Page | undefined {
	if (item.kind === "handle") return undefined;

	const body = typeBody(site, item);
	const uses = site.uses.get(item.key) ?? [];
	const parts = [
		...(item.kind === "callback" ? [signatureLine(site, item.name, item)] : []),
		tagRow([...body.tags, originLabels[item.origin], `Since SDK ${esc(item.since)}`, `D2RLPlugin/${esc(group.header)}`]),
		...moreParagraphs(item),
		...body.parts,
	];
	if (uses.length > 0) parts.push("<h2>Used by</h2>", `<ul class="d2rl-uses">\n${uses.map((use) => `<li>${use}</li>`).join("\n")}\n</ul>`);
	parts.push(`<p class="d2rl-up"><a href="${site.link}/${groupPath(group)}">All types of D2RLPlugin/${esc(group.header)}</a></p>`);
	return { path: `${site.base}/${groupPath(group)}/${item.slug}`, title: item.name, description: item.paragraphs[0], content: `${parts.join("\n\n")}\n`, browsable: true };
}

const groupCounts = (group: TypeGroup) =>
	kindSections.map(([kind, , word]) => [group.types.filter((item) => item.kind === kind).length, word.toLowerCase()] as const).filter(([count]) => count > 0).map(([count, word]) => plural(count, word)).join(", ");

// The page of a header lists its types by kind. A handle has all its text here.
function groupPage(site: Site, group: TypeGroup): Page {
	const parts: string[] = [];
	for (const [kind, title] of kindSections) {
		const items = group.types.filter((item) => item.kind === kind);
		if (items.length === 0) continue;

		const lines = items.map((item) => {
			const isHandle = item.kind === "handle";
			const name = isHandle ? `${type(item.name)} = ${type(item.underlying)}` : `<a href="${site.types.get(item.key)}">${esc(item.name)}</a>`;
			const text = isHandle ? item.paragraphs.join(" ") : item.paragraphs[0];
			return `<tr><td>${name}${nativeBadge(item)}${newBadge(item.isNew)}</td><td>${esc(text)}</td><td>${esc(item.since)}</td></tr>`;
		});
		parts.push(`<h2>${title}</h2>`, `<table class="d2rl-functions"><thead><tr><th>Type</th><th>What it is</th><th>Since</th></tr></thead><tbody>\n${lines.join("\n")}\n</tbody></table>`);
	}
	parts.push(`<p class="d2rl-up"><a href="${site.link}/types">All types</a></p>`);
	const description = `The types of D2RLPlugin/${group.header}: ${groupCounts(group)}.`;
	return { path: `${site.base}/${groupPath(group)}`, title: `Types of ${group.header}`, description, content: `${parts.join("\n\n")}\n`, browsable: true };
}

// The section of the types index that lists the types whose layout or numbers come from the game.
function nativeSection(site: Site, groups: TypeGroup[]): string[] {
	const lines = groups.flatMap((group) => group.types.filter(isNative).map((item) =>
		`<tr><td><a href="${site.types.get(item.key)}">${esc(item.name)}</a>${newBadge(item.isNew)}</td><td>${esc(group.header)}</td><td>${esc(item.paragraphs[0])}</td></tr>`));
	if (lines.length === 0) return [];

	const text = "The layout or the numbers of these types are those of the game. All other types are types of D2RLoader.";
	return [`<h2>${originLabels.game} types</h2>`, `<p>${text}</p>`, `<table class="d2rl-functions"><thead><tr><th>Type</th><th>Header</th><th>What it is</th></tr></thead><tbody>\n${lines.join("\n")}\n</tbody></table>`];
}

function typesIndexPage(site: Site, groups: TypeGroup[]): Page {
	const lines = groups.map((group) => `<li><a href="${site.link}/${groupPath(group)}">${esc(group.header)}</a> <span class="d2rl-count">${groupCounts(group)}</span></li>`);
	const parts = ["<h2>Headers</h2>", `<ul class="d2rl-services">\n${lines.join("\n")}\n</ul>`, ...nativeSection(site, groups), `<p class="d2rl-up"><a href="${site.link}">API Reference</a></p>`];
	return { path: `${site.base}/types`, title: "Types", description: "The structs, enums, callback types, and handles of the Plugin SDK, by header.", content: `${parts.join("\n\n")}\n`, browsable: true };
}

// One section of the index page: a heading, a sentence, and the links to its tables.
function indexSection(site: Site, title: string, text: string, tables: Table[]): string[] {
	if (tables.length === 0) return [];

	const lines = tables.map((table) =>
		`<li><a href="${site.link}/${tablePath(table)}">${esc(table.name)}</a> <span class="d2rl-count">${table.functions.length} functions</span></li>`);
	return [`<h2>${title}</h2>`, `<p>${text}</p>`, `<ul class="d2rl-services">\n${lines.join("\n")}\n</ul>`];
}

function indexPage(site: Site, reference: Reference): Page {
	const core = reference.tables.filter((table) => table.core);
	const services = reference.tables.filter((table) => !table.core);
	const legend = Object.keys(sideLabels).map((side) => `<span>${mark(side)}${sideLabels[side]}</span>`);
	const parts = [
		...indexSection(site, "Plugin API", "The functions that each plugin gets with its context.", core),
		...indexSection(site, "Services", "The function tables that a plugin gets from <code>queryService</code>.", services),
		...(reference.groups.length > 0 ? ["<h2>Types</h2>", `<p>The structs, enums, callback types, and handles that the functions use: <a href="${site.link}/types">types by header</a>.</p>`] : []),
		tagRow(legend),
		`<p class="d2rl-up">These pages are generated from the SDK headers. To correct a page, change the comment in the header.</p>`,
	];
	return { path: site.base, title: "API Reference", description: `The functions of the Plugin SDK ${reference.sdkVersion}, by table.`, content: `${parts.join("\n\n")}\n`, browsable: true };
}

// The address of each type. The address of a handle is the page of its header.
function typeAddresses(link: string, groups: TypeGroup[]): Map<string, string> {
	const addresses = new Map<string, string>();
	for (const group of groups) {
		for (const item of group.types) addresses.set(item.key, item.kind === "handle" ? `${link}/${groupPath(group)}` : `${link}/${groupPath(group)}/${item.slug}`);
	}
	return addresses;
}

// Lists, for each SDK type, the functions and the types that name it.
function typeUses(link: string, types: Map<string, string>, reference: Reference): Map<string, string[]> {
	const uses = new Map<string, string[]>();
	const add = (use: TypeUse, user: string) => {
		const users = uses.get(use.key) ?? [];
		if (use.key && !users.includes(user)) uses.set(use.key, [...users, user]);
	};
	const addCall = (call: Signature, user: string) => {
		for (const use of [call.returnType, ...call.args.map((arg) => arg.type)]) add(use, user);
	};

	for (const table of reference.tables) {
		for (const fn of table.functions) addCall(fn, `<a href="${link}/${tablePath(table)}/${fn.slug}">${esc(table.name)}.${esc(fn.name)}</a>`);
	}
	for (const item of reference.groups.flatMap((group) => group.types)) {
		const user = `<a href="${types.get(item.key)}">${esc(item.name)}</a>`;
		if (item.kind === "callback") addCall(item, user);
		if (item.kind === "struct") for (const field of item.fields.filter((field) => field.type.key !== item.key)) add(field.type, user);
	}
	return uses;
}

// base is the wiki path of the reference, for example sdk/api. The first page is the index page.
export function buildPages(reference: Reference, base: string, locale: string): Page[] {
	const link = `/${locale}/${base}`;
	const types = typeAddresses(link, reference.groups);
	const site: Site = { link, base, sdkVersion: reference.sdkVersion, types, uses: typeUses(link, types, reference) };

	const pages = [indexPage(site, reference)];
	for (const table of reference.tables) {
		pages.push(tablePage(site, table, reference.groups.find((group) => group.header === table.header)));
		for (const fn of table.functions) pages.push(functionPage(site, table, fn));
	}
	if (reference.groups.length > 0) pages.push(typesIndexPage(site, reference.groups));
	for (const group of reference.groups) {
		pages.push(groupPage(site, group));
		pages.push(...group.types.map((item) => typePage(site, group, item)).filter((page) => page !== undefined));
	}
	return pages;
}

export function buildNavigation(reference: Reference, base: string, locale: string): NavItem[] {
	const link = `/${locale}/${base}`;
	const groupLink = (group: TypeGroup, label: string): NavItem => ({ type: "link", label, icon: typesIcon, target: `${link}/${groupPath(group)}` });
	const tables = reference.tables.map((table): NavItem => {
		const target = `${link}/${tablePath(table)}`;
		const group = reference.groups.find((item) => item.header === table.header);
		return {
			type: "link", label: table.name, icon: table.core ? "mdi:puzzle-outline" : "mdi:cube-outline", target,
			children: [
				{ type: "link", label: "Overview", icon: "mdi:format-list-bulleted", target },
				...(group ? [groupLink(group, "Types")] : []),
				...table.functions.map((fn): NavItem => ({ type: "link", label: fn.name, icon: sideIcons[fn.side][fn.isNew ? 1 : 0], target: `${target}/${fn.slug}` })),
			],
		};
	});
	const types: NavItem[] = reference.groups.length === 0 ? [] : [{ type: "link", label: "Types", icon: typesIcon, target: `${link}/types`, children: reference.groups.map((group) => groupLink(group, group.header)) }];
	return [
		{ type: "header", label: "Developer Reference" },
		{ type: "link", label: "API Reference", icon: "mdi:view-list", target: link },
		...tables,
		...types,
	];
}
