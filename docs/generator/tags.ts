// The values of the marks in a doc comment, and the label that a page shows for each value.
// read.ts accepts only these values, and pages.ts shows these labels.

export const sideLabels: Record<string, string> = { client: "Client", server: "Server (host)", shared: "Shared" };
// The thread that must call a function.
export const threadLabels: Record<string, string> = { ui: "UI thread", game: "Game thread", "ui-or-game": "UI or game thread", callback: "Inside its callback", owner: "Owning thread", any: "Any thread" };
export const whenLabels: Record<string, string> = { load: "Load only", active: "After load", any: "Any time" };
// The thread on which D2RLoader calls a callback.
export const callbackThreadLabels: Record<string, string> = {
	ui: "Called on the UI thread", game: "Called on the game thread", "ui-or-game": "Called on the UI or game thread",
	worker: "Called on a worker thread", caller: "Called on the calling thread", owner: "Called on the owning thread",
	render: "Called on the render thread",
};
// Where the layout of a struct or the numbers of an enum come from. game: the type is equal to a type of the game.
export const originLabels: Record<string, string> = { d2rloader: "D2RLoader", game: "Native (D2R)" };
