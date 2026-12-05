// Turns the functions that read.ts found into wiki pages and the sidebar menu.
// A page is HTML. reference.css gives the d2rl classes their look, and the wiki theme colors the hljs classes.

import type { Fn, Reference, Result, Table } from "./read.ts";

// A page that is not browsable is not in the "In this folder" list of the wiki. The sidebar menu lists it instead.
export type Page = { path: string; title: string; description: string; content: string; browsable: boolean };
export type NavItem = { type: "header" | "link"; label: string; icon?: string; target?: string; children?: NavItem[] };

const sideLabels: Record<string, string> = { client: "Client", server: "Server (host)", shared: "Shared" };
const threadLabels: Record<string, string> = { ui: "UI thread", game: "Game thread", "ui-or-game": "UI or game thread", callback: "Inside its callback", owner: "Owning thread", any: "Any thread" };
const whenLabels: Record<string, string> = { load: "Load only", active: "After load", any: "Any time" };

// The sidebar icon of a function carries its side and its NEW state: [normal, new].
// reference.css draws these icons as colored squares and adds the NEW badge.
const sideIcons: Record<string, [string, string]> = {
	client: ["mdi:monitor", "mdi:monitor-star"],
	server: ["mdi:server", "mdi:server-plus"],
	shared: ["mdi:swap-horizontal", "mdi:swap-horizontal-circle"],
};

const esc = (text: string) => text.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;").replace(/"/g, "&quot;");
const mark = (side: string) => `<span class="d2rl-mark d2rl-${side}" title="${sideLabels[side]}"></span>`;
const type = (text: string) => `<span class="d2rl-type">${esc(text)}</span>`;
const newBadge = (fn: Fn) => (fn.isNew ? ' <span class="d2rl-new">NEW</span>' : "");
// The path of a table page below the reference. A core table is not below services/.
const tablePath = (table: Table) => (table.core ? table.slug : `services/${table.slug}`);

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

function rows(items: { type: string; name: string; text: string }[]): string {
	const lines = items.map((item, index) => `<div><span class="d2rl-n">${index + 1}</span><div>${type(item.type)} ${esc(item.name)}<br>${esc(item.text)}</div></div>`);
	return `<div class="d2rl-args">\n${lines.join("\n")}\n</div>`;
}

function resultTable(results: Result[]): string {
	const lines = results.map((result) => `<tr><td>${type(result.name)}</td><td>${esc(result.text)}</td></tr>`);
	return `<table class="d2rl-results"><thead><tr><th>Value</th><th>When</th></tr></thead><tbody>\n${lines.join("\n")}\n</tbody></table>`;
}

function functionPage(link: string, base: string, table: Table, fn: Fn): Page {
	const path = `${tablePath(table)}/${fn.slug}`;
	const args = fn.args.map((arg) => `${type(arg.type)} ${esc(arg.name)}`).join(", ");
	const tags = [`${mark(fn.side)}${sideLabels[fn.side]}`, threadLabels[fn.thread], whenLabels[fn.when], `Since SDK ${esc(fn.since)}`, `D2RLPlugin/${esc(table.header)}`];
	const parts = [
		`<div class="d2rl-signature">${type(fn.returnType)} ${esc(fn.name)}( ${args} )</div>`,
		`<div class="d2rl-tags">${tags.map((tag) => `<span>${tag}</span>`).join("")}</div>`,
		...fn.paragraphs.slice(1).map((text) => `<p>${esc(text)}</p>`),
	];
	if (fn.args.length > 0) parts.push("<h2>Arguments</h2>", rows(fn.args));
	if (fn.returns || fn.results.length > 0) parts.push("<h2>Returns</h2>", rows([{ type: fn.returnType, name: "", text: fn.returns || "One of these values:" }]));
	if (fn.results.length > 0) parts.push(resultTable(fn.results));
	if (fn.example) parts.push("<h2>Example</h2>", `<pre class="codeblock hljs"><code class="language-cpp">${highlight(fn.example)}\n</code></pre>`);
	parts.push(`<p class="d2rl-up"><a href="${link}/${tablePath(table)}">All functions of ${esc(table.name)}</a></p>`);
	return { path: `${base}/${path}`, title: `${table.name}.${fn.name}`, description: fn.paragraphs[0], content: `${parts.join("\n\n")}\n`, browsable: false };
}

function tablePage(link: string, base: string, table: Table): Page {
	const path = tablePath(table);
	const lines = table.functions.map((fn) =>
		`<tr><td>${mark(fn.side)}<a href="${link}/${path}/${fn.slug}">${esc(fn.name)}</a>${newBadge(fn)}</td><td>${esc(fn.paragraphs[0])}</td><td>${esc(fn.since)}</td></tr>`);
	const functions = `<table class="d2rl-functions"><thead><tr><th>Function</th><th>What it does</th><th>Since</th></tr></thead><tbody>\n${lines.join("\n")}\n</tbody></table>`;
	const description = `The ${table.functions.length} functions of ${table.name}, declared in D2RLPlugin/${table.header}.`;
	return { path: `${base}/${path}`, title: table.name, description, content: `${functions}\n`, browsable: true };
}

// One section of the index page: a heading, a sentence, and the links to its tables.
function indexSection(link: string, title: string, text: string, tables: Table[]): string[] {
	if (tables.length === 0) return [];

	const lines = tables.map((table) =>
		`<li><a href="${link}/${tablePath(table)}">${esc(table.name)}</a> <span class="d2rl-count">${table.functions.length} functions</span></li>`);
	return [`<h2>${title}</h2>`, `<p>${text}</p>`, `<ul class="d2rl-services">\n${lines.join("\n")}\n</ul>`];
}

function indexPage(link: string, base: string, reference: Reference): Page {
	const core = reference.tables.filter((table) => table.core);
	const services = reference.tables.filter((table) => !table.core);
	const legend = Object.keys(sideLabels).map((side) => `<span>${mark(side)}${sideLabels[side]}</span>`).join("");
	const parts = [
		...indexSection(link, "Plugin API", "The functions that each plugin gets with its context.", core),
		...indexSection(link, "Services", "The function tables that a plugin gets from <code>queryService</code>.", services),
		`<div class="d2rl-tags">${legend}</div>`,
		`<p class="d2rl-up">These pages are generated from the SDK headers. To correct a page, change the comment in the header.</p>`,
	];
	return { path: base, title: "API Reference", description: `The functions of the Plugin SDK ${reference.sdkVersion}, by table.`, content: `${parts.join("\n\n")}\n`, browsable: true };
}

// base is the wiki path of the reference, for example sdk/api. The first page is the index page.
export function buildPages(reference: Reference, base: string, locale: string): Page[] {
	const link = `/${locale}/${base}`;
	const pages = [indexPage(link, base, reference)];
	for (const table of reference.tables) {
		pages.push(tablePage(link, base, table));
		for (const fn of table.functions) pages.push(functionPage(link, base, table, fn));
	}
	return pages;
}

export function buildNavigation(reference: Reference, base: string, locale: string): NavItem[] {
	const link = `/${locale}/${base}`;
	const tables = reference.tables.map((table): NavItem => {
		const target = `${link}/${tablePath(table)}`;
		return {
			type: "link", label: table.name, icon: table.core ? "mdi:puzzle-outline" : "mdi:cube-outline", target,
			children: [
				{ type: "link", label: "Overview", icon: "mdi:format-list-bulleted", target },
				...table.functions.map((fn): NavItem => ({ type: "link", label: fn.name, icon: sideIcons[fn.side][fn.isNew ? 1 : 0], target: `${target}/${fn.slug}` })),
			],
		};
	});
	return [
		{ type: "header", label: "Developer Reference" },
		{ type: "link", label: "API Reference", icon: "mdi:view-list", target: link },
		...tables,
	];
}
