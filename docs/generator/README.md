# API reference generator

This folder builds the function reference of the Plugin SDK from the public headers and writes it to the wiki as normal Wiki.js pages. Nobody writes a function page by hand. To change a page, change the comment in the header and publish again.

## Files

| File | Job |
|-|-|
| `build.ts` | The entry point. It holds the wiki path of the reference (`sdk/api`) and the locale (`en`). |
| `read.ts` | Reads the function tables and their comments with clang, and checks the tags. It holds the `coreTables` list and the `services` list. |
| `pages.ts` | Makes the HTML of the pages and the sidebar menu. |
| `wiki.ts` | Writes the pages and the menu to a Wiki.js 3 site through its REST API. |
| `reference.css` | The look of the pages and of the sidebar marks. |

## Check and build

Run this command in the root of the repository:

```
node docs/generator/build.ts
```

The command checks each comment and writes the pages as HTML files to `build/reference/`. Git ignores that folder. The command does not connect to the wiki.

You need two programs on `PATH`:

- Node 22.18 or later. It runs the TypeScript files directly. The generator has no packages to install.
- `clang`. It reads the headers, so it must be able to compile them. On Windows, run the command in a Visual Studio developer shell, because clang needs the standard C++ headers.

## Publish

```
node docs/generator/build.ts --publish
```

The command needs three environment variables:

| Variable | Value |
|-|-|
| `D2RL_WIKI_URL` | The address of the wiki, for example `https://wiki.d2rloader.net` |
| `D2RL_WIKI_SITE` | The id of the site in Wiki.js |
| `D2RL_WIKI_TOKEN` | A personal access token with the scopes `pages:read`, `pages:write`, and `navigation:write` |

The REST API of the wiki must be on (Administration, API). Use a separate wiki account for the token, not an administrator. The account needs one page rule of its group that allows these permissions for paths that start with `sdk/api`:

`read:pages`, `read:source`, `write:pages`, `manage:pages`, `delete:pages`, `write:styles`, `write:tags`, `manage:navigation`

`manage:pages` is for the edit lock, `write:styles` for the page CSS, `write:tags` for the tag of the generated pages, and `manage:navigation` for the sidebar menu. With this rule, the token cannot change a page outside `sdk/api`.

A publish run does these steps:

1. It creates each page that is missing and updates each page that differs. A page that is equal stays as it is.
2. It deletes a generated page that has no function any more.
3. It locks each page against edits. To update a page, it unlocks the page, writes it, and locks it again.
4. It writes the sidebar menu of `sdk/api`, and makes each folder below show that menu.

The last line of the output gives the numbers, for example `0 created, 2 updated, 26 unchanged, 0 deleted`. A page is finished HTML, so the wiki does not render it, and a change shows at once. The wiki still cleans the HTML: it removes scripts and adds the heading anchors, the table of contents, and the search text.

Each generated page has the tag `sdk-generated`. The command replaces and deletes only pages with this tag. If a page without the tag is at a path that the reference needs, the command stops and names the page. Do not remove the tag in the wiki.

## Tables and paths

The reference has one page for each function table and one page for each function of the table.

| Table | List in `read.ts` | Path of the table page |
|-|-|-|
| `PluginApi`, the functions that each plugin gets with its context | `coreTables` | `sdk/api/plugin-api` |
| A service, for example `WidgetService` | `services` | `sdk/api/services/widget` |

A function page is one level below its table page, for example `sdk/api/services/widget/set-text`. The index page and the sidebar menu show the core tables first, and then the services by name.

## What comes from where

| Part of a page | Source |
|-|-|
| Function name, return type, argument types | The function table and the function type in the header. Clang reads them. |
| Description, argument names and texts, return text | The `///` comment above the table member. |
| Side, thread, time, first release | The four tags in that comment. |
| NEW badge | `@since` equals `D2RL_SDK_VERSION` in `version.h`. |
| Example | The optional file `docs/examples/<table>/<function>.cpp`. |

## Comment format

Put a `///` comment above each function member of a table:

```cpp
/// Changes the label of a TextBoxWidget. It does not edit an input field.
///
/// More paragraphs are optional. An empty `///` line starts a new paragraph.
/// @param context The plugin context.
/// @param handle The TextBoxWidget.
/// @param text A null-terminated UTF-8 string of at most 4,095 bytes.
/// @retval Success The label has the new text.
/// @retval Unsupported The widget is not a TextBoxWidget, or it is an input box.
/// @retval InvalidArgument context or text is null, handle is InvalidHandle, or text is longer than 4,095 bytes.
/// @side client
/// @thread ui
/// @when active
/// @since 0.4.0
Widgets::SetTextFn setText;
```

| Tag | Values | Meaning |
|-|-|-|
| `@param <name> <text>` | One line for each argument, in the order of the arguments | The name and the text of the argument |
| `@retval <value> <text>` | One line for each value of the result enum that the function can return | When the function returns this value. Write the line for the success value first. |
| `@return <text>` | Text | What the function returns. For a function that does not return an enum. Omit it for `void`. |
| `@side` | `client`, `server`, `shared` | Where the function works: in the game client, on the host of the game, or on both |
| `@thread` | `ui`, `game`, `ui-or-game`, `callback`, `owner`, `any` | The thread that must make the call. `ui-or-game`: the UI thread or the game thread, but no other thread. `callback`: only inside the callback that gave the function its handle, on the thread of that callback. `owner`: the thread that owns the data that the function reads or writes, for example a unit or the loaded data tables. Use it when the correct thread depends on the data, and name the thread in the comment text. When the owning thread is always the UI thread or always the game thread, use `ui` or `game`. If D2RLoader does not check the thread of a function, say so in the comment text. |
| `@when` | `load`, `active`, `any` | `load`: only while the plugin loads. `active`: only after the plugin loaded. `any`: both. |
| `@since` | An SDK release, for example `0.4.0` | The first release that has the function |

The first paragraph is also the description of the wiki page and the text in the function list, so keep it to one or two sentences.

A function that returns an enum, such as `Widgets::Result`, lists its results with `@retval`. The page shows them as a table. Each value must be a value of that enum. List each value that the loader code can return, also the general ones such as a call from the wrong thread, so that each page is complete.

The build stops and names the function in these cases:

- A comment or a tag is missing, or a tag has an unknown value.
- The number of `@param` lines differs from the number of arguments.
- A function that returns an enum has no `@retval` line, or a `@retval` value is not a value of that enum or occurs two times.
- A function that returns a different type has no `@return` line.

The generator cannot compare the argument names with the names in the function type, so keep them equal by hand. It also cannot see which values the loader returns, so check the `@retval` lines against the loader code.

## Add a service

1. Write the comment with all tags above each member of the service table. Check each mark and each result against the loader code.
2. Check the one service: `node docs/generator/build.ts --service <Name>`, for example `--service WidgetService`. This works before the service is in the list. Correct each problem that the command reports.
3. Add the name of the service to the `services` list at the top of `read.ts`, and build.

A table that is not a service goes into the `coreTables` list. The `--service` option also checks such a table, for example `--service PluginApi`.

## Add an example

Write the example to `docs/examples/<table>/<function>.cpp`, with both names in lower case and with hyphens, for example `docs/examples/widget/set-text.cpp`. The folder name is the last part of the path of the table page. The page shows the file below the return value.

## The look

Wiki.js draws the frame of each page: the header, the search, the sidebar, and the table of contents. `reference.css` styles only the generated content (the classes that start with `d2rl-`) and the sidebar marks. The generator sends the file with each page, so a change of the file updates all pages at the next publish run.

In an example, the generator marks comments, strings, keywords, and numbers with the `hljs-` classes of the wiki code blocks. The wiki theme gives them the same colors as in a normal wiki page.

The sidebar mark of a function is a Wiki.js menu icon. `sideIcons` in `pages.ts` gives each side one icon for a normal function and one for a new function. `reference.css` draws these icons as colored squares and adds the NEW badge. These rules select Wiki.js markup (`aside a ... [data-icon]`). If a Wiki.js update changes that markup, the sidebar shows the plain icons until the selectors in `reference.css` are corrected. The pages themselves do not depend on it.
