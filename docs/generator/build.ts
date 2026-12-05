// Builds the API reference pages from the public SDK headers.
// Run: node docs/generator/build.ts             checks the headers and writes the page sources to build/reference/
//      node docs/generator/build.ts --publish   also writes the pages and the sidebar menu to the wiki
//      node docs/generator/build.ts --service WidgetService   checks one service table, also one that is not in the services list

import { mkdirSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { buildNavigation, buildPages } from "./pages.ts";
import { readReference } from "./read.ts";
import { publish } from "./wiki.ts";

// The wiki path and the locale of the reference.
const base = "sdk/api";
const locale = "en";

const here = dirname(fileURLToPath(import.meta.url));
const root = join(here, "..", "..");
const out = join(root, "build", "reference");

try {
	const serviceFlag = process.argv.indexOf("--service");
	const only = serviceFlag < 0 ? undefined : process.argv[serviceFlag + 1];
	if (serviceFlag >= 0 && !only) throw new Error("--service needs the name of a service table, for example --service WidgetService.");
	if (only && process.argv.includes("--publish")) throw new Error("--service checks one service and cannot run with --publish.");

	const reference = readReference(root, only);
	if (only) {
		// A check of one service writes no files, so that several checks can run at the same time.
		console.log(`${only}: ${reference.services[0].functions.length} functions, no problem.`);
		process.exit(0);
	}

	const pages = buildPages(reference, base, locale);
	const navigation = buildNavigation(reference, base, locale);
	const css = readFileSync(join(here, "reference.css"), "utf8");

	rmSync(out, { recursive: true, force: true });
	for (const page of pages) {
		const file = join(out, `${page.path}.html`);
		mkdirSync(dirname(file), { recursive: true });
		writeFileSync(file, `<!-- ${page.title}: ${page.description} -->\n\n${page.content}`);
	}
	writeFileSync(join(out, "navigation.json"), `${JSON.stringify(navigation, null, "\t")}\n`);
	console.log(`Built ${pages.length} pages for ${reference.services.length} service(s) in ${out}`);

	if (process.argv.includes("--publish")) {
		const { D2RL_WIKI_URL: url, D2RL_WIKI_SITE: site, D2RL_WIKI_TOKEN: token } = process.env;
		if (!url || !site || !token) throw new Error("--publish needs the environment variables D2RL_WIKI_URL, D2RL_WIKI_SITE, and D2RL_WIKI_TOKEN.");
		console.log(await publish({ url: url.replace(/\/$/, ""), site, token, locale }, base, pages, navigation, css));
	}
} catch (error) {
	console.error(`The reference was not built. ${(error as Error).message}`);
	process.exit(1);
}
