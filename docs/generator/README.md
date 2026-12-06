# API reference generator

This folder builds the reference of the Plugin SDK from the public headers and writes it to the wiki as normal Wiki.js pages. The reference has a page for each function and for each type. Nobody writes such a page by hand. To change a page, change the comment in the header and publish again.

## Files

| File | Job |
|-|-|
| `build.ts` | The entry point. It holds the wiki path of the reference (`sdk/api`) and the locale (`en`). |
| `read.ts` | Reads the function tables, the types, and their comments with clang, and checks the tags. It holds the lists `coreTables`, `services`, and `typeHeaders`. |
| `tags.ts` | The values of the marks (side, thread, time) and the label that a page shows for each value. |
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
| `D2RL_WIKI_TOKEN` | A personal access token with the scopes `pages:read`, `pages:write`, and `navigation:write`. The wiki can show only `pages:write` and `navigation:write`, because a write scope includes the read scope. |

The REST API of the wiki must be on (Administration, API). Use a separate wiki account for the token, not an administrator. The account needs one page rule of its group that allows these permissions for paths that start with `sdk/api`:

`read:pages`, `read:source`, `write:pages`, `manage:pages`, `delete:pages`, `write:styles`, `write:tags`, `manage:navigation`

`manage:pages` is for the edit lock, `write:styles` for the page CSS, `write:tags` for the tag of the generated pages, and `manage:navigation` for the sidebar menu. With this rule, the token cannot change a page outside `sdk/api`.

A publish run does these steps:

1. It creates each page that is missing and updates each page that differs. A page that is equal stays as it is.
2. It deletes a generated page that has no function or type any more.
3. It locks each page against edits. To update a page, it unlocks the page, writes it, and locks it again.
4. It writes the sidebar menu of `sdk/api`, and makes each folder below show that menu.

The last line of the output gives the numbers, for example `0 created, 2 updated, 26 unchanged, 0 deleted`. A page is finished HTML, so the wiki does not render it, and a change shows at once. The wiki still cleans the HTML: it removes scripts and adds the heading anchors, the table of contents, and the search text.

Each generated page has the tag `sdk-generated`. The command replaces and deletes only pages with this tag. If a page without the tag is at a path that the reference needs, the command stops and names the page. Do not remove the tag in the wiki.

## Automatic publish

The GitHub Actions job `.github/workflows/reference.yml` runs the generator, so nobody has to publish by hand. It runs when a change touches `include/`, `docs/generator/`, `docs/examples/`, or the job file.

| Event | What the job does |
|-|-|
| Pull request | Checks the comments. A problem fails the job, and the job output names the function or the type. |
| Push to `master` of `D2RLoader/PluginSDK` | Checks the comments and publishes to `https://wiki.d2rloader.net`. |
| Manual start (Actions, SDK reference, Run workflow) | The same as a push, if the selected branch is `master`. A different branch only gets the check. |

The job runs on Linux with Node 22 and with `clang` and `libstdc++-14-dev` from `apt`. The pages are equal to the pages of a Windows build.

The address of the wiki and the id of the site are in the job file. The token is the repository secret `WIKI_SDK_TOKEN` (Settings, Secrets and variables, Actions). A pull request and a fork do not get the secret, and they never publish.

The command repeats a request up to three times after a `5xx` answer or a network error, with waits of 2, 4, and 8 seconds. The job output shows each new attempt. Before the command repeats the creation of a page, it checks if the wiki created the page already, so a page never exists two times.

If the publish step fails:

- `401`: the token ended or was removed. The password of the generator account `sdk-generator@d2rloader.net` is random and not stored. So a wiki administrator first resets that password. Then sign in as the generator account, create a new token with the scopes of the section "Publish", and replace the secret.
- `403` or an HTML page as the answer: the wiki or its proxy refused the request. Check the page rule of the generator group, and check that the proxy lets requests to `/_api/` pass.
- A page without the tag `sdk-generated` is at a path of the reference: an administrator of the wiki must move or delete that page.

## Tables and paths

The reference has one page for each function table and one page for each function of the table.

| Table | List in `read.ts` | Path of the table page |
|-|-|-|
| `PluginApi`, the functions that each plugin gets with its context | `coreTables` | `sdk/api/plugin-api` |
| A service, for example `WidgetService` | `services` | `sdk/api/services/widget` |

A function page is one level below its table page, for example `sdk/api/services/widget/set-text`. The index page and the sidebar menu show the core tables first, and then the services by name.

## Types and paths

The types of one header are one group. A header is in the reference when it is in the `typeHeaders` list of `read.ts`.

| Page | Path | Content |
|-|-|-|
| The index of the types | `sdk/api/types` | The headers, and the list of the native types |
| A header | `sdk/api/types/http` | The types of `http.h` by kind. The file name without `.h`, with `-` for `_`. |
| A struct | `sdk/api/types/http/request` | The fields |
| An enum | `sdk/api/types/http/result` | The values with their numbers |
| A callback type | `sdk/api/types/http/response-callback` | The call, as on a function page |

- A callback type is a type alias for a function type that is not a member of a function table. The plugin writes the function, and D2RLoader calls it.
- A handle is a type alias that is not a function type, for example `Http::RequestHandle`. It has no page. The page of its header has its text.
- The title of a type page has the namespace, for example `Http::Request`, because many headers have a type with the same name, such as `Result`.
- The name of a type on a function page or a type page is a link to the page of the type. Each type page has the list "Used by" with the functions and types that name it. The generator makes this list.
- The sidebar menu has the link "Types" with the headers, and the link "Types" below each table whose header is in the list. A type has no menu entry.
- Each type has an origin. A native type is equal to a type of the game. Its page has the tag "Native (D2R)", the page of its header shows the badge "D2R" after its name, and the index of the types lists it below "Native (D2R) types". Each other type has the tag "D2RLoader".
- The fields of an anonymous union in a struct are fields of the struct. Each one has the note "Union field".

## What comes from where

| Part of a page | Source |
|-|-|
| Function name, return type, argument types | The function table and the function type in the header. Clang reads them. |
| Description, argument names and texts, return text | The `///` comment above the table member. |
| Side, thread, time, first release | The four tags in that comment. |
| NEW badge | `@since` equals `D2RL_SDK_VERSION` in `version.h`. |
| Example | The optional file `docs/examples/<table>/<function>.cpp`. |
| Type name, field names and types, enum values and their numbers | The declaration of the type in the header. Clang reads them. |
| Type description, field texts, value texts | The `///` comment above the type and above each member. |
| Origin of a type | The `@origin` tag in the comment above the type. |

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
| `@thread` | `ui`, `game`, `ui-or-game`, `callback`, `owner`, `any` | The thread that must make the call. `ui-or-game`: the UI thread or the game thread, but no other thread. `callback`: only inside the callback that gave the function its handle, on the thread of that callback. `owner`: the thread that owns the data that the function reads or writes, for example a unit or the loaded data tables. Use it when the correct thread depends on the data, and name the thread in the comment text. When the owning thread is always the UI thread or always the game thread, use `ui` or `game`. If the value is `ui`, `game`, or `ui-or-game` and D2RLoader does not check the thread, say so in the comment text. |
| `@when` | `load`, `active`, `any` | `load`: only while the plugin loads. `active`: only after the plugin loaded. `any`: both. |
| `@since` | An SDK release, for example `0.4.0` | The first release that has the function |

The first paragraph is also the description of the wiki page and the text in the function list, so keep it to one or two sentences. It can have at most 255 characters, because Wiki.js refuses a longer page description. The same limit applies to the first paragraph of a type.

A function that returns an enum, such as `Widgets::Result`, lists its results with `@retval`. The page shows them as a table. Each value must be a value of that enum. List each value that the loader code can return, also the general ones such as a call from the wrong thread, so that each page is complete.

The build stops and names the function in these cases:

- A comment or a tag is missing, or a tag has an unknown value.
- The first paragraph has more than 255 characters.
- The number of `@param` lines differs from the number of arguments.
- A function that returns an enum has no `@retval` line, or a `@retval` value is not a value of that enum or occurs two times.
- A function that returns a different type has no `@return` line.

The generator cannot compare the argument names with the names in the function type, so keep them equal by hand. It also cannot see which values the loader returns, so check the `@retval` lines against the loader code.

## Comment format of a type

Put a `///` comment above each struct, enum, callback type, and handle of a header, and above each struct field and each enum value:

```cpp
/// Selects the HTTP method for a request.
/// @origin d2rloader
/// @since 0.2.0
enum class Method : uint32_t {
	/// Sends a GET request.
	Get = 1,
	/// Sends a QUERY request.
	/// @since 0.5.0
	Query = 7,
};

/// Receives the final result of a request. D2RLoader calls it at most once for each accepted request.
///
/// More paragraphs are optional.
/// @param context The context of the plugin that sent the request.
/// @param response The response. It is valid only during the call.
/// @param userData The pointer that the plugin gave to send.
/// @side shared
/// @thread worker
/// @origin d2rloader
/// @since 0.2.0
using ResponseCallback = void(__cdecl*)(const PluginContext* context, const Response* response, void* userData) noexcept;
```

| Where | Rule |
|-|-|
| Type | A description, `@origin`, and `@since`. The first paragraph is also the text in the type list of the header page. |
| `@origin` | `game`: the struct has the memory layout of a structure of the game, the numbers of the enum are the numbers that the game uses, or the value of the handle is a number of the game. `d2rloader`: each other type. A D2RLoader struct that holds a game value in one field is `d2rloader`, and the text of that field names the game value. |
| Struct field, enum value | A text. Add `@since` only when the member is newer than its type. |
| A field with a name that starts with `reserved` | A comment is optional. Without one, the page shows a fixed text. |
| Callback type | Also `@param`, `@retval` or `@return`, and `@side`, as for a function. It has no `@when` tag. |
| `@thread` of a callback type | The thread on which D2RLoader calls the callback: `ui`, `game`, `ui-or-game`, `worker` (a worker thread of D2RLoader, never the UI thread or the game thread), `caller` (the thread of the SDK call that runs the callback, before that call returns), or `owner` (the thread that owns the data of the event or the phase of the plugin, for example the thread of a unit, or the thread that loads the plugin. Use it when that thread depends on the data or on the phase, and name the thread in the comment text). |
| `@retval` of a callback type | One line for each value that the plugin can return, with what D2RLoader then does. |

For a header in the `typeHeaders` list, the build stops and names the type or the member in these cases:

- A type has no comment, no description, or no `@since` tag, or its `@origin` tag is missing or has an unknown value.
- The first paragraph of a type has more than 255 characters.
- A field or an enum value has no text. A reserved field is the exception.
- A callback type has a problem that also stops a function: the number of `@param` lines, a missing `@return` or `@retval` line, or an unknown value of `@side` or `@thread`.

## Add the types of a header

1. Write the comments above each type of the header and above each member. Check each text against the loader code.
2. Check the one header: `node docs/generator/build.ts --types <header>`, for example `--types widgets.h`. This works before the header is in the list.
3. Add the file name of the header to the `typeHeaders` list at the top of `read.ts`, and build.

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
