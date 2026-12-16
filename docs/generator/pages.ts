// Turns the functions, types, and exports that read.ts found into wiki pages and the sidebar menus.
// A page is HTML. reference.css gives the d2rl classes their look, and the wiki theme colors the hljs classes.

import type { Call, Doc, Export, ExportList, Fn, Member, Reference, Result, SdkType, Table, TypeGroup, TypeUse } from "./read.ts";
import { callbackThreadLabels, originLabels, sideLabels, threadLabels, whenLabels } from "./tags.ts";

// A page that is not browsable is not in the "In this folder" list of the wiki. The sidebar menu lists it instead.
export type Page = { path: string; title: string; description: string; content: string; browsable: boolean };
export type NavItem = { type: "header" | "link"; label: string; icon?: string; target?: string };
// main is the sidebar of the reference. Each folder of a table or a list shows its own sidebar: the same list, with its pages below its link.
// path is the wiki path of the folder, for example sdk/api/services/network.
export type Menus = { main: NavItem[]; folders: { path: string; items: NavItem[] }[] };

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
// The sidebar icon of an export: [normal, new]. reference.css adds the NEW badge.
const exportIcons: [string, string] = ["mdi:function", "mdi:function-variant"];
const typesIcon = "mdi:shape-outline";
// The sidebar icon of a header below "Types by header". reference.css indents the links with this icon, with a side icon, and with an export icon.
const headerIcon = "mdi:file-document-outline";
// The icons of the pages that the menu of a folder lists after the link of the folder. A link followed by one of them is the open folder.
const childIcons = `:is([data-icon^="mdi:monitor"], [data-icon^="mdi:server"], [data-icon^="mdi:swap-horizontal"], [data-icon^="mdi:function"], [data-icon="${headerIcon}"])`;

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
const legend = () => tagRow(Object.keys(sideLabels).map((side) => `${mark(side)}${sideLabels[side]}`));
// A flag after the call of a list entry. kind selects the color: "" for a plain flag, "new" or "warn".
const flag = (text: string, kind = "") => ` <span class="d2rl-flag${kind ? ` d2rl-${kind}` : ""}">${text}</span>`;
const releaseFlags = (doc: Doc) => [flag(`v${esc(doc.since)}`), ...(doc.isNew ? [flag("NEW", "new")] : [])];
// The tag of the SDK release that first has a function, a type, or a member.
const apiLabel = (since: string) => `API v${esc(since)}`;
// A member that an older D2RLoader does not give: the page names the check before the call.
const fieldCheckNote = (fn: Fn) =>
	fn.fieldCheck ? [`<p class="d2rl-check">An older D2RLoader can give a shorter table without this function. Call it only when <code>${esc(fn.fieldCheck)}</code> is true.</p>`] : [];
const plural = (count: number, word: string) => `${count} ${word}${count === 1 ? "" : "s"}`;
// The path of a table page below the reference. A core table is not below services/.
const tablePath = (table: Table) => (table.core ? table.slug : `services/${table.slug}`);
const groupPath = (group: TypeGroup) => `types/${group.slug}`;
const exportFlags = (item: Export) => [flag(`#${item.ordinal}`), ...releaseFlags(item), ...(item.targetSpecific ? [flag("TARGET-SPECIFIC", "warn")] : [])];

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

const codeBlock = (code: string) => `<pre class="codeblock hljs"><code class="language-cpp">${highlight(code)}\n</code></pre>`;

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
	const since = member.since ? ` <span class="d2rl-since">${apiLabel(member.since)}</span>${newBadge(member.since === site.sdkVersion)}` : "";
	return `${esc(member.text || reservedText)}${since}`;
}

// name is HTML.
const callText = (site: Site, name: string, call: Call) =>
	`${typeLink(site, call.returnType)} ${name}( ${call.args.map((arg) => `${typeLink(site, arg.type)} ${esc(arg.name)}`).join(", ")} )`;
const signatureLine = (site: Site, name: string, call: Call) => `<div class="d2rl-signature">${callText(site, esc(name), call)}</div>`;

// One function of a list page: the mark, the call with the name as a link, the flags, and the first paragraph. mark and name are HTML.
function entry(site: Site, mark: string, name: string, item: Doc & Call, flags: string[]): string {
	return `<div class="d2rl-entry">\n<div class="d2rl-call">${mark}${callText(site, name, item)}${flags.join("")}</div>\n<p>${esc(item.paragraphs[0])}</p>\n</div>`;
}

// The sections "Arguments" and "Returns" of a function, of a callback type, or of an export.
function callSections(site: Site, call: Call): string[] {
	const parts: string[] = [];
	if (call.args.length > 0) parts.push("<h2>Arguments</h2>", rows(site, call.args.map((arg) => ({ ...arg, text: esc(arg.text) }))));
	if (call.returns || call.results.length > 0) parts.push("<h2>Returns</h2>", rows(site, [{ type: call.returnType, name: "", text: esc(call.returns || "One of these values:") }]));
	if (call.results.length > 0) parts.push(resultTable(call.results));
	return parts;
}

const moreParagraphs = (doc: Doc) => doc.paragraphs.slice(1).map((text) => `<p>${esc(text)}</p>`);

function functionPage(site: Site, table: Table, fn: Fn): Page {
	const path = `${tablePath(table)}/${fn.slug}`;
	const tags = [`${mark(fn.side)}${sideLabels[fn.side]}`, threadLabels[fn.thread], whenLabels[fn.when], apiLabel(fn.since), `D2RLPlugin/${esc(table.header)}`];
	const parts = [signatureLine(site, fn.name, fn), tagRow(tags), ...fieldCheckNote(fn), ...moreParagraphs(fn), ...callSections(site, fn)];
	if (fn.example) parts.push("<h2>Example</h2>", codeBlock(fn.example));
	parts.push(`<p class="d2rl-up"><a href="${site.link}/${tablePath(table)}">All functions of ${esc(table.name)}</a></p>`);
	return { path: `${site.base}/${path}`, title: `${table.name}.${fn.name}`, description: fn.paragraphs[0], content: `${parts.join("\n\n")}\n`, browsable: false };
}

function typesSentence(site: Site, table: Table, group: TypeGroup | undefined): string[] {
	if (!group) return [];
	return [`<p>The structs, enums, and handles of this ${table.core ? "table" : "service"} are on <a href="${site.link}/${groupPath(group)}">Types of ${esc(group.header)}</a>.</p>`];
}

function tablePage(site: Site, table: Table, group: TypeGroup | undefined): Page {
	const path = tablePath(table);
	const entries = table.functions.map((fn) =>
		entry(site, mark(fn.side), `${esc(table.name)}.<a href="${site.link}/${path}/${fn.slug}">${esc(fn.name)}</a>`, fn, releaseFlags(fn)));
	const parts = [...typesSentence(site, table, group), legend(), "<h2>Functions</h2>", ...entries];
	const description = `The ${table.functions.length} functions of ${table.name}, declared in D2RLPlugin/${table.header}.`;
	return { path: `${site.base}/${path}`, title: table.name, description, content: `${parts.join("\n\n")}\n`, browsable: true };
}

// How a plugin gets an export. The text follows the section "Advanced: Low-Level D2RCore Access" of the SDK README.
function exportIntro(list: ExportList): string[] {
	const how = `A plugin gets one of these functions from <code>D2RCore.dll</code> by its ordinal, or it links the import library of D2RCore.dll. The SDK header only defines the function. This example gets the first function of the list:`;
	const name = `D2RL::${list.namespace}::${list.exports[0]?.symbol ?? "Name"}`;
	const example = `const HMODULE core = GetModuleHandleA("D2RCore.dll");\nconst auto fn = reinterpret_cast<${name}Fn>(GetProcAddress(core, MAKEINTRESOURCEA(${name}Info.ordinal)));`;
	const header = `D2RLPlugin/${esc(list.header)} has the ordinal of each function in the constant <code>&lt;Name&gt;Info</code> and its function type <code>&lt;Name&gt;Fn</code>. Most plugins do not need these functions: use the services when they give what the plugin needs.`;
	return [`<p>${how}</p>`, codeBlock(example), `<p>${header}</p>`];
}

function exportListPage(site: Site, list: ExportList): Page {
	const entries = list.exports.map((item) => entry(site, "", `<a href="${site.link}/${list.slug}/${item.slug}">${esc(item.name)}</a>`, item, exportFlags(item)));
	const parts = [...exportIntro(list), "<h2>Functions</h2>", ...entries];
	const description = `The ${list.exports.length} functions that D2RCore.dll exports by ordinal, declared in D2RLPlugin/${list.header}.`;
	return { path: `${site.base}/${list.slug}`, title: list.title, description, content: `${parts.join("\n\n")}\n`, browsable: true };
}

function exportPage(site: Site, list: ExportList, item: Export): Page {
	const tags = [`Ordinal ${item.ordinal}`, threadLabels[item.thread], apiLabel(item.since), ...(item.targetSpecific ? ["Target-specific"] : []), `D2RLPlugin/${esc(list.header)}`];
	const parts = [signatureLine(site, item.name, item), tagRow(tags), ...moreParagraphs(item), ...callSections(site, item)];
	parts.push(`<p class="d2rl-up"><a href="${site.link}/${list.slug}">The list of ${esc(list.title)}</a></p>`);
	return { path: `${site.base}/${list.slug}/${item.slug}`, title: item.name, description: item.paragraphs[0], content: `${parts.join("\n\n")}\n`, browsable: false };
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
		tagRow([...body.tags, originLabels[item.origin], apiLabel(item.since), `D2RLPlugin/${esc(group.header)}`]),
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

function exportSection(site: Site, lists: ExportList[]): string[] {
	if (lists.length === 0) return [];

	const lines = lists.map((list) => `<li><a href="${site.link}/${list.slug}">${esc(list.title)}</a> <span class="d2rl-count">${plural(list.exports.length, "function")}</span></li>`);
	return ["<h2>D2RCore.dll</h2>", "<p>The functions that D2RCore.dll exports by ordinal, for plugins that need more than the services give.</p>", `<ul class="d2rl-services">\n${lines.join("\n")}\n</ul>`];
}

function indexPage(site: Site, reference: Reference): Page {
	const core = reference.tables.filter((table) => table.core);
	const services = reference.tables.filter((table) => !table.core);
	const parts = [
		...indexSection(site, "Plugin API", "The functions that each plugin gets with its context.", core),
		...indexSection(site, "Services", "The function tables that a plugin gets from <code>queryService</code>.", services),
		...(reference.groups.length > 0 ? ["<h2>Types</h2>", `<p>The structs, enums, callback types, and handles that the functions use: <a href="${site.link}/types">types by header</a>.</p>`] : []),
		...exportSection(site, reference.exportLists),
		`<p>Plugin ABI ${esc(reference.abi)}: a plugin built with this SDK runs on a D2RLoader that loads plugin ABI ${esc(reference.abi)}. D2RLoader loads plugins of ABI ${esc(reference.minAbi)} to ${esc(reference.abi)}.</p>`,
		legend(),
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
	const addCall = (call: Call, user: string) => {
		for (const use of [call.returnType, ...call.args.map((arg) => arg.type)]) add(use, user);
	};

	for (const table of reference.tables) {
		for (const fn of table.functions) addCall(fn, `<a href="${link}/${tablePath(table)}/${fn.slug}">${esc(table.name)}.${esc(fn.name)}</a>`);
	}
	for (const list of reference.exportLists) {
		for (const item of list.exports) addCall(item, `<a href="${link}/${list.slug}/${item.slug}">${esc(item.name)}</a>`);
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
	for (const list of reference.exportLists) {
		pages.push(exportListPage(site, list));
		for (const item of list.exports) pages.push(exportPage(site, list, item));
	}
	return pages;
}

// A folder of the sidebar. section is the header above its link, or "" for a core table. path is below the reference.
// link is the link of the folder in the main menu, and pages are the links that its own menu adds after that link.
type MenuFolder = { section: string; path: string; link: NavItem; pages: NavItem[] };

const navLink = (label: string, icon: string, target: string): NavItem => ({ type: "link", label, icon, target });

// The sidebar icon of each table, a Material Design icon of Wiki.js. A name must not start with a side or export icon name.
const tableIcons: Record<string, string> = {
	PluginApi: "mdi:puzzle-outline",
	ChatCommandService: "mdi:chat-processing-outline",
	CombatService: "mdi:sword-cross",
	CustomTableService: "mdi:table-plus",
	DataTableService: "mdi:table-large",
	DiagnosticsService: "mdi:stethoscope",
	EncounterService: "mdi:skull-outline",
	GameFunctionService: "mdi:function-variant",
	GameRuleService: "mdi:scale-balance",
	GraphicsService: "mdi:video-outline",
	HttpService: "mdi:web",
	InputService: "mdi:keyboard-outline",
	InventoryService: "mdi:bag-personal-outline",
	ItemInteractionService: "mdi:gesture-tap",
	ItemService: "mdi:diamond-stone",
	LifecycleService: "mdi:sync",
	LocalizationService: "mdi:translate",
	MutationService: "mdi:wrench-outline",
	NetworkService: "mdi:lan",
	OverlayService: "mdi:layers-outline",
	PanelService: "mdi:dock-window",
	PluginCommunicationService: "mdi:connection",
	PluginDataService: "mdi:database-outline",
	ResourceService: "mdi:folder-zip-outline",
	SharedEventService: "mdi:broadcast",
	SkillService: "mdi:star-four-points-outline",
	SoundService: "mdi:volume-high",
	StatService: "mdi:chart-bar",
	ThreadService: "mdi:clock-fast",
	UnitService: "mdi:account-box-outline",
	WidgetService: "mdi:widgets-outline",
	WorldService: "mdi:map-outline",
};

function tableFolder(link: string, table: Table): MenuFolder {
	const target = `${link}/${tablePath(table)}`;
	const pages = table.functions.map((fn) => navLink(fn.name, sideIcons[fn.side][fn.isNew ? 1 : 0], `${target}/${fn.slug}`));
	const icon = tableIcons[table.name];
	if (!icon) throw new Error(`${table.name} has no sidebar icon. Add one to tableIcons in pages.ts.`);

	// The sidebar is narrow, and each service name ends with "Service". The page title keeps the full name.
	const label = table.core ? table.name : table.name.replace(/Service$/, "");
	return { section: table.core ? "" : "Services", path: tablePath(table), link: navLink(label, icon, target), pages };
}

function exportFolder(link: string, list: ExportList): MenuFolder {
	const target = `${link}/${list.slug}`;
	const pages = list.exports.map((item) => navLink(item.name, exportIcons[item.isNew ? 1 : 0], `${target}/${item.slug}`));
	return { section: "D2RCore.dll", path: list.slug, link: navLink(list.title, "mdi:export", target), pages };
}

// The folders in the order of the menu: the core tables, the services, the types, and the export lists.
function menuFolders(reference: Reference, link: string): MenuFolder[] {
	const groups = reference.groups.map((group) => navLink(group.header, headerIcon, `${link}/${groupPath(group)}`));
	const types: MenuFolder[] = groups.length === 0 ? [] : [{ section: "Types", path: "types", link: navLink("Types by header", typesIcon, `${link}/types`), pages: groups }];
	return [...reference.tables.map((table) => tableFolder(link, table)), ...types, ...reference.exportLists.map((list) => exportFolder(link, list))];
}

// The main menu. When open is given, the pages of that folder follow its link.
function menu(link: string, folders: MenuFolder[], open?: MenuFolder): NavItem[] {
	const items: NavItem[] = [{ type: "header", label: "Developer Reference" }, navLink("API Reference", "mdi:view-list", link)];
	let section = "";
	for (const folder of folders) {
		if (folder.section !== section) items.push({ type: "header", label: folder.section });
		section = folder.section;
		items.push(folder.link, ...(folder === open ? folder.pages : []));
	}
	return items;
}

// base is the wiki path of the reference. The path of each folder menu is a full wiki path, for example sdk/api/services/network.
export function buildMenus(reference: Reference, base: string, locale: string): Menus {
	const link = `/${locale}/${base}`;
	const folders = menuFolders(reference, link);
	return { main: menu(link, folders), folders: folders.map((folder) => ({ path: `${base}/${folder.path}`, items: menu(link, folders, folder) })) };
}

// The sidebar rules that depend on the reference: the number of pages of each table and export list,
// and the yellow dot of a folder with a page of the current release. reference.css gives their look.
export function buildSidebarCss(reference: Reference, base: string, locale: string): string {
	const link = `/${locale}/${base}`;
	const folders = [
		...reference.tables.map((table) => ({ target: `${link}/${tablePath(table)}`, count: table.functions.length, isNew: table.functions.some((fn) => fn.isNew) })),
		...reference.exportLists.map((list) => ({ target: `${link}/${list.slug}`, count: list.exports.length, isNew: list.exports.some((item) => item.isNew) })),
	];
	const selector = (target: string) => `aside a[href="${target}"]`;
	const all = folders.map((folder) => selector(folder.target)).join(", ");
	const fresh = folders.filter((folder) => folder.isNew).map((folder) => selector(folder.target)).join(", ");
	const rules = [
		`/* Generated by build.ts from the reference. */`,
		`:is(${all}) { position: relative; }`,
		`:is(${all})::before { content: "\\25B8"; position: absolute; left: 0.35rem; top: 50%; transform: translateY(-50%); font-size: 0.65rem; opacity: 0.55; }`,
		`:is(${all}):has(+ a ${childIcons})::before { content: "\\25BE"; }`,
		`:is(${all}) > :last-child { flex-direction: row; align-items: center; gap: 0.5rem; }`,
		`:is(${all}) > :last-child::after { order: 3; flex: none; margin-left: auto; font-size: 0.72rem; opacity: 0.6; font-variant-numeric: tabular-nums; }`,
		...folders.map((folder) => `${selector(folder.target)} > :last-child::after { content: "${folder.count}"; }`),
	];
	if (fresh) rules.push(`:is(${fresh}) > :last-child::before { content: ""; order: 2; flex: none; margin-left: auto; width: 6px; height: 6px; border-radius: 50%; background: #d8b800; }`);
	if (fresh) rules.push(`:is(${fresh}) > :last-child::after { margin-left: 0; }`);
	return `${rules.join("\n")}\n`;
}
