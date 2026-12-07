// Builds the API reference pages from the public SDK headers.
// Run: node docs/generator/build.ts             checks the headers and writes the page sources to build/reference/
//      node docs/generator/build.ts --publish   also writes the pages and the sidebar menus to the wiki
//      node docs/generator/build.ts --service WidgetService   checks one table, also one that is not in a list of read.ts
//      node docs/generator/build.ts --types widgets.h         checks the types of one header, also one that is not in a list of read.ts

import { mkdirSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { buildMenus, buildPages, buildSidebarCss } from "./pages.ts";
import { readReference } from "./read.ts";
import { publish } from "./wiki.ts";

// The wiki path and the locale of the reference.
const base = "sdk/api";
const locale = "en";

const here = dirname(fileURLToPath(import.meta.url));
const root = join(here, "..", "..");
const out = join(root, "build", "reference");

// The value of a check option, or undefined when the option is not on the command line.
function checkOption(flag: string, example: string): string | undefined {
	const index = process.argv.indexOf(flag);
	if (index < 0) return undefined;

	const value = process.argv[index + 1];
	if (!value) throw new Error(`${flag} needs a name, for example ${flag} ${example}.`);
	if (process.argv.includes("--publish")) throw new Error(`${flag} checks one part and cannot run with --publish.`);
	return value;
}

// A check of one part writes no files, so that several checks can run at the same time.
function checkOnePart(): boolean {
	const table = checkOption("--service", "WidgetService");
	const header = checkOption("--types", "widgets.h");
	if (table) console.log(`${table}: ${readReference(root, { table }).tables[0].functions.length} functions, no problem.`);
	if (header) console.log(`${header}: ${readReference(root, { header }).groups[0].types.length} types, no problem.`);
	return Boolean(table || header);
}

try {
	if (checkOnePart()) process.exit(0);

	const reference = readReference(root);
	const pages = buildPages(reference, base, locale);
	const menus = buildMenus(reference, base, locale);
	const css = `${readFileSync(join(here, "reference.css"), "utf8")}\n${buildSidebarCss(reference, base, locale)}`;

	rmSync(out, { recursive: true, force: true });
	for (const page of pages) {
		const file = join(out, `${page.path}.html`);
		mkdirSync(dirname(file), { recursive: true });
		writeFileSync(file, `<!-- ${page.title}: ${page.description} -->\n\n${page.content}`);
	}
	writeFileSync(join(out, "navigation.json"), `${JSON.stringify(menus, null, "\t")}\n`);
	const exportCount = reference.exportLists.reduce((sum, list) => sum + list.exports.length, 0);
	console.log(`Built ${pages.length} pages for ${reference.tables.length} table(s), the types of ${reference.groups.length} header(s), and ${exportCount} export(s) in ${out}`);

	if (process.argv.includes("--publish")) {
		const { D2RL_WIKI_URL: url, D2RL_WIKI_SITE: site, D2RL_WIKI_TOKEN: token } = process.env;
		if (!url || !site || !token) throw new Error("--publish needs the environment variables D2RL_WIKI_URL, D2RL_WIKI_SITE, and D2RL_WIKI_TOKEN.");
		console.log(await publish({ url: url.replace(/\/$/, ""), site, token, locale }, base, pages, menus, css));
	}
} catch (error) {
	console.error(`The reference was not built. ${(error as Error).message}`);
	process.exit(1);
}
