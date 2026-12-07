// Writes the generated pages and the sidebar menus to a Wiki.js 3 site through its REST API.
// The token is a personal access token with the scopes pages:read, pages:write, and navigation:write.
// docs/generator/README.md lists the permissions that the account of the token needs.

import { setTimeout as sleep } from "node:timers/promises";
import type { Menus, Page } from "./pages.ts";

export type Wiki = { url: string; site: string; token: string; locale: string };

// Marks a page as generated. Only pages with this tag are replaced or deleted.
const generatedTag = "sdk-generated";

// The wiki is behind Cloudflare, which answers 520 to 524 when the wiki drops a connection or answers late.
// A 5xx answer or a network error gets a new attempt after each of these waits.
const retryWaits = [2000, 4000, 8000];

type Attempt = { ok: true; value: any } | { ok: false; retry: boolean; failed: string; detail: string };

export async function publish(wiki: Wiki, base: string, pages: Page[], menus: Menus, css: string): Promise<string> {
	const send = async (method: string, path: string, body?: unknown): Promise<Attempt> => {
		const headers: Record<string, string> = { authorization: `Bearer ${wiki.token}` };
		if (body !== undefined) headers["content-type"] = "application/json";
		const init = { method, headers, body: body === undefined ? undefined : JSON.stringify(body) };
		try {
			const response = await fetch(`${wiki.url}/_api/sites/${wiki.site}/${path}`, init);
			const text = await response.text();
			if (response.ok) return { ok: true, value: text ? JSON.parse(text) : {} };
			return { ok: false, retry: response.status >= 500, failed: `${method} ${path} failed with ${response.status}`, detail: text.slice(0, 300) };
		} catch (error) {
			return { ok: false, retry: true, failed: `${method} ${path} failed`, detail: (error as Error).message };
		}
	};
	// recover runs before a new attempt. It returns the result of an earlier attempt that the wiki completed but did not answer.
	const api = async (method: string, path: string, body?: unknown, recover?: () => Promise<unknown>): Promise<any> => {
		for (let attempt = 0; ; attempt++) {
			const result = await send(method, path, body);
			if (result.ok) return result.value;

			const wait = retryWaits[attempt];
			if (!result.retry || wait === undefined) throw new Error(`${result.failed}: ${result.detail}`);
			console.warn(`${result.failed}. New attempt in ${wait / 1000} seconds.`);
			await sleep(wait);
			const done = await recover?.();
			if (done !== undefined) return done;
		}
	};
	const pagesBelow = async (path: string) => {
		const found = new Map<string, { id: string; tags: string[] }>();
		for (let offset = 0; ; offset += 100) {
			const result = await api("GET", `pages/search?path=${encodeURIComponent(path)}&locales=${wiki.locale}&limit=100&offset=${offset}`);
			for (const page of result.results) {
				if (page.path === path || page.path.startsWith(`${path}/`)) found.set(page.path, page);
			}
			if (offset + result.results.length >= result.totalHits || result.results.length === 0) return found;
		}
	};
	const setLock = (id: string, isEditLocked: boolean) => api("PUT", `pages/${id}/edit-lock`, { isEditLocked });
	// The wiki drops the page CSS without an error when the account of the token has no write:styles permission.
	const write = async (method: string, path: string, body: unknown, recover?: () => Promise<unknown>): Promise<string> => {
		const { page } = await api(method, path, body, recover);
		if (page.scriptCss !== css) throw new Error(`The wiki did not store the CSS of ${page.path}. The account of the token needs the write:styles permission below ${base}.`);
		return page.id;
	};
	// A POST that the wiki completed without an answer must not create the page a second time.
	const createdEarlier = (path: string) => async () => {
		const stored = (await pagesBelow(path)).get(path);
		if (!stored?.tags.includes(generatedTag)) return undefined;
		return { page: await api("GET", `pages/${stored.id}?withContent=true`) };
	};

	const existing = await pagesBelow(base);

	const counts = { created: 0, updated: 0, unchanged: 0, deleted: 0 };
	const pageIds = new Map<string, string>();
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
			id = await write("POST", "pages", { ...fields, render: page.content, ...options }, createdEarlier(page.path));
			await setLock(id, true);
			counts.created++;
		}
		pageIds.set(page.path, id);
	}

	const wanted = new Set(pages.map((page) => page.path));
	for (const [path, old] of existing) {
		if (wanted.has(path) || !old.tags.includes(generatedTag)) continue;
		await setLock(old.id, false);
		await api("DELETE", `pages/${old.id}`);
		counts.deleted++;
	}

	// Wiki.js gives a folder its own menu with "override". The pages below the folder show that menu.
	// The page at the path of the folder is in the parent folder, so it gets the same menu on its own page id.
	// A folder that inherits shows the menu of the index page instead.
	const parent = (path: string) => path.slice(0, Math.max(path.lastIndexOf("/"), 0));
	const ownMenus = new Map(menus.folders.map((folder) => [folder.path, folder.items]));
	const folders = new Set(ownMenus.keys());
	for (const page of pages) {
		for (let folder = parent(page.path); folder.length > base.length; folder = parent(folder)) folders.add(folder);
	}
	for (const folder of folders) {
		const entry = await api("GET", `navigation/path?path=${encodeURIComponent(folder)}&locale=${wiki.locale}`);
		if (!entry.folderId) continue;

		const items = ownMenus.get(folder);
		if (items) await api("PUT", `navigation/pages/${entry.folderId}`, { mode: "override", items });
		else if (entry.navigationMode !== "inherit") await api("PUT", `navigation/pages/${entry.folderId}`, { mode: "inherit" });
	}
	for (const [folder, items] of ownMenus) {
		const id = pageIds.get(folder);
		if (id) await api("PUT", `navigation/pages/${id}`, { mode: "override", items });
	}

	await api("PUT", `navigation/pages/${pageIds.get(base)}`, { mode: "override", items: menus.main });
	return `Wiki ${wiki.url}: ${counts.created} created, ${counts.updated} updated, ${counts.unchanged} unchanged, ${counts.deleted} deleted. The sidebar menus were written.`;
}
