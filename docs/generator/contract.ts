import { createHash } from "node:crypto";
import { existsSync, readdirSync, readFileSync, writeFileSync } from "node:fs";
import { basename, dirname, join, relative, resolve, sep } from "node:path";
import { fileURLToPath } from "node:url";
import { parseArgs } from "node:util";
import { checkContracts } from "./contract_compare.ts";
import type { Baseline, Exception } from "./contract_compare.ts";
import { readContract } from "./contract_headers.ts";
import type { Contract, Probe } from "./contract_headers.ts";

const root = fileURLToPath(new URL("../../", import.meta.url));
const releasedVersion = /^\d+\.\d+\.\d+$/;
const probeTag = /^v(\d+(?:\.\d+\.\d+)?)$/;

function options() {
	const { values } = parseArgs({ options: {
		out: { type: "string" }, include: { type: "string" }, probe: { type: "string" }, check: { type: "boolean" },
	} });
	return values;
}

function* probeFiles(folder: string, recursive: boolean): Generator<string> {
	for (const entry of readdirSync(folder, { withFileTypes: true })) {
		const path = join(folder, entry.name);
		if (recursive && entry.isDirectory()) yield* probeFiles(path, true);
		if (entry.isFile()) yield path;
	}
}

function readProbe(folder: string): Probe {
	const version = probeTag.exec(basename(folder))?.[1];
	if (!version) throw new Error(`The probe folder must have an SDK tag as its name: ${folder}`);

	// Files next to the tag folders are shared by the released probes.
	const sources = [...probeFiles(folder, true), ...probeFiles(dirname(folder), false)];
	const files: Probe["files"] = Object.create(null);
	for (const file of sources) {
		const name = relative(folder, file).split(sep).join("/");
		const bytes = readFileSync(file).toString("latin1").replaceAll("\r\n", "\n");
		files[name] = createHash("sha256").update(bytes, "latin1").digest("hex");
	}
	return { version, files };
}

function sortedKeys(_key: string, value: unknown): unknown {
	if (value === null || typeof value !== "object" || Array.isArray(value)) return value;
	const entries = Object.entries(value).sort(([a], [b]) => a < b ? -1 : a > b ? 1 : 0);
	return Object.fromEntries(entries);
}

function readBaseline(dir: string, file: string): Baseline {
	const version = basename(file, ".json");
	const contract: Contract = JSON.parse(readFileSync(join(dir, file), "utf8"));
	if (contract.schema !== 1) throw new Error(`${file}: expected SDK contract schema 1.`);
	if (!contract.probe) return { version, contract };
	if (contract.probe.version !== version) throw new Error(`${file}: probe version must be ${version}.`);

	const folder = join(root, "tests", "probes", `v${version}`);
	const probe = existsSync(folder) ? readProbe(folder) : undefined;
	return { version, contract, probe };
}

function isException(entry: unknown): entry is Exception {
	if (!entry || typeof entry !== "object") return false;
	const keys = ["kind", "path", "release", "reason"];
	if (Object.hasOwn(entry, "newHash") && Reflect.get(entry, "kind") === "probe hash") keys.push("newHash");
	if (Object.keys(entry).length !== keys.length) return false;
	return keys.every((key) => {
		const value: unknown = Reflect.get(entry, key);
		return typeof value === "string" && value.trim().length > 0;
	});
}

function check(contract: Contract) {
	const abi = join(root, "abi");
	const files = readdirSync(abi).filter((file) => file.endsWith(".json") && file !== "exceptions.json").sort();
	if (files.length === 0) throw new Error("abi/: no released contracts to check.");
	for (const file of files) {
		if (!releasedVersion.test(basename(file, ".json"))) throw new Error(`abi/${file}: expected a release version as the file name.`);
	}

	const exceptions = JSON.parse(readFileSync(join(abi, "exceptions.json"), "utf8"));
	if (!Array.isArray(exceptions) || !exceptions.every(isException)) throw new Error("abi/exceptions.json: expected a list with kind, path, release, and reason for each exception, and newHash only for a probe hash.");

	const baselines = files.map((file) => readBaseline(abi, file));
	const result = checkContracts(baselines, contract, exceptions);
	for (const message of result.messages) console.log(message);
	if (result.passed) console.log(`SDK contract matches ${files.length} released contract(s), with any listed exceptions.`);
	else process.exitCode = 1;
}

function main() {
	const args = options();
	const include = resolve(args.include ?? join(root, "include"));
	const contract = readContract(include);
	if (args.probe) contract.probe = readProbe(resolve(args.probe));
	if (args.check) check(contract);
	if (process.exitCode) return;
	if (args.check && !args.out) return;

	const output = `${JSON.stringify(contract, sortedKeys, "\t")}\n`;
	if (args.out) writeFileSync(args.out, output);
	else process.stdout.write(output);
}

try {
	main();
} catch (error) {
	console.error(`SDK contract: ${(error as Error).message}`);
	process.exitCode = 1;
}
