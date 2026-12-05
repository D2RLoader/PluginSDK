// Writes the generated pages and the sidebar menu to a Wiki.js 3 site through its REST API.
// The token is a personal access token with the scopes pages:read, pages:write, and navigation:write.
// docs/generator/README.md lists the permissions that the account of the token needs.

import type { NavItem, Page } from "./pages.ts";

export type Wiki = { url: string; site: string; token: string; locale: string };

// Marks a page as generated. Only pages with this tag are replaced or deleted.
const generatedTag = "sdk-generated";

export async function publish(wiki: Wiki, base: string, pages: Page[], navigation: NavItem[], css: string): Promise<string> {
	const api = async (method: string, path: string, body?: unknown) => {
		const headers: Record<string, string> = { authorization: `Bearer ${wiki.token}` };
		if (body !== undefined) headers["content-type"] = "application/json";
		const response = await fetch(`${wiki.url}/_api/sites/${wiki.site}/${path}`, { method, headers, body: body === undefined ? undefined : JSON.stringify(body) });
		const text = await response.text();
		if (!response.ok) throw new Error(`${method} ${path} failed with ${response.status}: ${text.slice(0, 300)}`);
		return text ? JSON.parse(text) : {};
	};
	const setLock = (id: string, isEditLocked: boolean) => api("PUT", `pages/${id}/edit-lock`, { isEditLocked });
	// The wiki drops the page CSS without an error when the account of the token has no write:styles permission.
	const write = async (method: string, path: string, body: unknown): Promise<string> => {
		const { page } = await api(method, path, body);
		if (page.scriptCss !== css) throw new Error(`The wiki did not store the CSS of ${page.path}. The account of the token needs the write:styles permission below ${base}.`);
		return page.id;
	};

	const existing = new Map<string, { id: string; tags: string[] }>();
	for (let offset = 0; ; offset += 100) {
		const found = await api("GET", `pages/search?path=${encodeURIComponent(base)}&locales=${wiki.locale}&limit=100&offset=${offset}`);
		for (const page of found.results) {
			if (page.path === base || page.path.startsWith(`${base}/`)) existing.set(page.path, page);
		}
		if (offset + found.results.length >= found.totalHits || found.results.length === 0) break;
	}

	const counts = { created: 0, updated: 0, unchanged: 0, deleted: 0 };
	let indexId = "";
	for (const page of pages) {
		// The content is HTML, and it is also the render. The wiki then does not need to render the page itself.
		const fields = { title: page.title, description: page.description, content: page.content, scriptCss: css, isBrowsable: page.browsable };
		const old = existing.get(page.path);
		if (old && !old.tags.includes(generatedTag)) throw new Error(`${page.path} exists in the wiki and is not a generated page. Move or delete it.`);

		let id = old?.id ?? "";
		if (old) {
			const current = await api("GET", `pages/${id}?withContent=true`);
			const same = Object.entries(fields).every(([key, value]) => current[key] === value);
			if (same) {
				counts.unchanged++;
			} else {
				await setLock(id, false);
				await write("PATCH", `pages/${id}`, { ...fields, render: page.content });
				counts.updated++;
			}
			if (!same || !current.isEditLocked) await setLock(id, true);
		} else {
			const options = { path: page.path, locale: wiki.locale, editor: "markdown", publishState: "published", tags: [generatedTag], allowComments: false, allowContributions: false, showTags: false };
			id = await write("POST", "pages", { ...fields, render: page.content, ...options });
			await setLock(id, true);
			counts.created++;
		}
		if (page.path === base) indexId = id;
	}

	const wanted = new Set(pages.map((page) => page.path));
	for (const [path, old] of existing) {
		if (wanted.has(path) || !old.tags.includes(generatedTag)) continue;
		await setLock(old.id, false);
		await api("DELETE", `pages/${old.id}`);
		counts.deleted++;
	}

	// Wiki.js can give each folder its own menu. A folder that inherits shows the menu of the index page instead.
	const parent = (path: string) => path.slice(0, Math.max(path.lastIndexOf("/"), 0));
	const folders = new Set<string>();
	for (const page of pages) {
		for (let folder = parent(page.path); folder.length > base.length; folder = parent(folder)) folders.add(folder);
	}
	for (const folder of folders) {
		const entry = await api("GET", `navigation/path?path=${encodeURIComponent(folder)}&locale=${wiki.locale}`);
		if (entry.folderId && entry.navigationMode !== "inherit") await api("PUT", `navigation/pages/${entry.folderId}`, { mode: "inherit" });
	}

	await api("PUT", `navigation/pages/${indexId}`, { mode: "override", items: navigation });
	return `Wiki ${wiki.url}: ${counts.created} created, ${counts.updated} updated, ${counts.unchanged} unchanged, ${counts.deleted} deleted. The sidebar menu was written.`;
}
