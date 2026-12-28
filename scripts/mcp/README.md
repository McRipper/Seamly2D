# Seamly2D MCP integration

The `seamly2d-mcp` C++/Qt companion controls a running Seamly2D instance on
**Windows, macOS or Linux**. It uses Qt Core/Network and is included in the Windows
installation and Mac app bundle.
A portable plugin packages its launcher and a pattern-authoring skill. The native
server also serves that skill from compiled resources.

## Approval prompts and reconnecting

The two Codex examples scope approval settings to `[mcp_servers.seamly2d]`.
Use one registration per instance. A plugin and a direct registration can
expose the same app under different server names with different policies.
Use the same server name as your [Codex MCP configuration](https://learn.chatgpt.com/docs/extend/mcp).
After changing it, reconnect the client or start a fresh session.

With `default_tools_approval_mode = "writes"`, inspection is normally automatic.
The examples explicitly allow view, selection and active block changes and
request confirmation for `get_measurements_file`, which accepts an external
file path. Model edits, saves and exports still require approval. Approvals
for shell commands, sandbox access or managed policies are independent.
A batch counts as one write request, even with `dry_run`.

**Enable MCP at startup** in the MCP menu opts in to reusing the endpoint on
the next GUI launch. It is off by default. An explicit `SEAMLY_MCP_SOCKET`
overrides the saved path. The companion reconnects on the next call and
allows about 750 ms for a missing or refused endpoint to start listening.
It never resends a request once connected. Read the current state after any
disconnect, especially before repeating an edit.

## Build and connect

Build the normal qmake app project. On macOS the companion is deployed to
`Seamly2D.app/Contents/MacOS/seamly2d-mcp` and uses the frameworks inside that app.
Distribute the whole `.app`. Linux installs the companion to `PREFIX/bin` with
`make install`; provide the matching Qt libraries as for the GUI.
On Windows, the normal qmake build produces `seamly2d-mcp.exe` and copies it
beside `seamly2d.exe`, where it uses the same deployed Qt DLLs. The installer
includes it on both x64 and ARM64.

### Windows

Install the updated Windows build, open Seamly2D and click **MCP** in the toolbar.
Then register the companion from PowerShell (adjust the installation path):

```powershell
codex mcp add seamly2d -- 'C:\Program Files\Seamly2D\seamly2d-mcp.exe'
```

Alternatively merge [codex.windows.example.toml](codex.windows.example.toml)
into the client configuration. The app and companion automatically use the same
default named pipe, derived from the user's home directory. Access is restricted
to the Windows user running the app with [Qt's `UserAccessOption`](https://doc.qt.io/qt-6/qlocalserver.html#SocketOption-enum); no socket
directory or Unix permissions are needed.

For an explicit endpoint or multiple app instances, use a different pipe per app:

```powershell
$env:SEAMLY_MCP_SOCKET = '\\.\pipe\seamly2d-mcp-custom'
& 'C:\Program Files\Seamly2D\seamly2d.exe'
codex mcp add seamly2d -- 'C:\Program Files\Seamly2D\seamly2d-mcp.exe' --socket '\\.\pipe\seamly2d-mcp-custom'
```

Only local `\\.\pipe\NAME` endpoints are accepted. Names may contain letters,
digits, dots, underscores and hyphens (up to 200 characters, starting with a
letter or digit). A process lock prevents two Seamly2D instances from listening
on the same pipe. Windows releases the pipe when the app exits, including after
a crash. Run app and companion on the same computer and under the same user.

### macOS and Linux

From the repository root, start a development instance explicitly:

```sh
mkdir -p build/mcp-runtime
chmod 700 build/mcp-runtime
SEAMLY_MCP_SOCKET="$PWD/build/mcp-runtime/app.sock" \
  ./build/src/app/seamly2d/bin/Seamly2D.app/Contents/MacOS/Seamly2D
```

Register its companion with a local Codex client:

```sh
codex mcp add seamly2d -- \
  "$PWD/build/src/app/seamly2d/bin/Seamly2D.app/Contents/MacOS/seamly2d-mcp" \
  --socket "$PWD/build/mcp-runtime/app.sock"
```

Alternatively use [codex.example.toml](codex.example.toml). Replace its absolute
paths and reconnect the client. On Linux use `seamly2d-mcp` or the standalone
`build/src/app/seamly2d_mcp/bin/seamly2d-mcp`. Direct development binaries depend
on the installed Qt libraries; the deployed Mac copy uses the bundled ones.

The top toolbar's **MCP** button enables the bridge and checks the bundled MCP
executable, tool discovery and a read-only document request. **Waiting** means
the bridge is active; **Connected** means an MCP client has an open session.
The button's own check does not count as a client. Its menu can disable MCP or
copy the socket path. The path comes from `SEAMLY_MCP_SOCKET`, the last successful
path, or `~/.seamly2d/mcp/app.sock`; a new default directory is created privately.

On macOS/Linux, for startup through `SEAMLY_MCP_SOCKET`, the socket parent must already exist,
belong to the user, and have mode `0700`.
Keep its full path under 100 bytes on macOS. Give separate app instances separate
sockets. Enable the listener via the environment, the MCP button or the
startup preference. Quitting the app stops it. An existing socket is never removed on startup. Remove a stale socket after
a crash only when its app is no longer running. App and companion run as the same
user on the same computer. Discovery works while the GUI is closed; document
calls return a connection error until it is running.

## Plugin and skill

[plugins/seamly2d](../../plugins/seamly2d) contains the portable `plugin.json`,
`mcp.json`, launcher and `skills/seamly2d-pattern`. To use the plugin's default
socket with the installed Mac app:

```sh
mkdir -p "$HOME/.seamly2d/mcp"
chmod 700 "$HOME/.seamly2d/mcp"
SEAMLY_MCP_SOCKET="$HOME/.seamly2d/mcp/app.sock" \
  /Applications/Seamly2D.app/Contents/MacOS/Seamly2D
```

The companion defaults to this socket when neither `--socket` nor
`SEAMLY_MCP_SOCKET` is supplied. The plugin launcher uses the installed Mac app
(or `SEAMLY2D_APP` when set), and `seamly2d-mcp` from PATH on Linux.

For the plugin on Windows, copy `plugins/seamly2d` to a local plugin directory,
replace that copy's `mcp.json` with `mcp.windows.json`, then install the local
plugin using your client's marketplace configuration. The default manifest uses
`/bin/sh` and is for macOS/Linux. The Windows manifest uses the packaged
`scripts/start-mcp.cmd` launcher, which searches `SEAMLY2D_APP` (an installation
directory), Program Files, Program Files (x86), then PATH. It does not require
Python, Node or a Unix shell. Direct registration with the command above avoids
the plugin manifest setup.

Repo-local discovery is configured in `.agents/plugins/marketplace.json` at the
repository root. Its source path is relative to the repo root.
[marketplace.example.json](marketplace.example.json) is also provided for reuse. Restart the desktop client and install Seamly2D
from the local marketplace in a new chat. Use the official
[plugin packaging guidance](https://developers.openai.com/plugins/build/plugins)
for your client/workspace. No account configuration, marketplace installation or
publication is performed automatically. Local plugin availability depends on the host. Codex calls the tools directly
and uses the skill for pattern-authoring workflows.

The same skill is also exposed with `skills/list`, `skills/get` and
`resources/read` for clients supporting Skills over MCP. Its file manifest
contains byte sizes and SHA-256 digests. Legacy clients can use the packaged
filesystem skill or read it as a resource. Reading a skill resource is distinct
from activating it through a host's skill-loading mechanism.

## Tools

The server exposes **50 tools**. `tools/list` is the authoritative catalog with
input schemas and read/write annotations. Codex invokes these tools directly;
results are returned as structured data.

| Area | Tools |
| --- | --- |
| Inspect | `get_pattern_summary`, `get_pattern_snapshot`, `validate_pattern`, `compare_seams`, `list_objects`, `get_object`, `get_selection`, `get_preview`, `list_pieces`, `get_history` |
| Documents | `batch_edit`, `new_pattern`, `open_pattern`, `save_pattern`, `close_pattern`, `get_pattern_xml`, `apply_pattern_xml`, `get_pattern_schema` |
| Draft blocks | `add_draft_block`, `rename_draft_block`, `set_active_draft_block` |
| Measurement files / sizes | `get_measurements_status`, `get_measurements_file`, `write_measurements_file`, `attach_measurements`, `detach_measurements`, `set_gradation` |
| Pieces / seam allowance | `get_piece`, `create_piece`, `update_piece`, `delete_piece`, `set_seam_allowance` |
| Variables | `list_variables`, `evaluate_formula`, `set_variable`, `delete_variable` |
| Drawing | `create_point`, `create_line`, `create_curve`, `create_arc`, `create_tool`, `update_object`, `delete_object` |
| View/history | `set_selection`, `set_view`, `undo`, `redo` |
| Export/layout | `get_export_formats`, `export_pattern`, `export_layout` |

Lengths use the document unit. Coordinates increase right/down; angles are
counterclockwise: `0` points right and `90` up. Formula strings use internal
English variable/function names and decimal dots, regardless of the UI locale.
Custom variables begin with `#`. IDs and names are different; use IDs from reads.
Object listings are paginated, up to 200 per call.

Every mutation requires the latest `state_token` from a read. Read and review
state after a stale-state error. Never retry blindly after a disconnect/timeout:
the operation might already have completed. Undo/redo covers manual operations,
too. Close dialogs/menus and finish active drawing tools before using the bridge.
Drawing edits require Draft mode, a writable document and the history cursor at
the end. Views/selections do not dirty the model.

Replacing unsaved work requires `discard_changes=true`. Saving or exporting over
a different existing destination requires `overwrite=true`. Saves use an absolute
`.sm2d` path. Edits do not implicitly save. The server exposes no arbitrary shell
or script execution tool.

## Coordinated edits and sewing checks

Use `get_pattern_snapshot` to read the unit, token, active block, selection,
custom variables, measurement link and each piece’s bounds, area and internal
path IDs. Areas use squared document units. Use `get_piece` for one piece’s
node IDs or `include_geometry: true` for all outlines and sampled paths.
Construction objects are paged separately through `list_objects`.

`compare_seams` sums each side in the document unit. For example, in a cm
pattern this compares a pair of internal lines to one contour segment with
a 1 mm tolerance. Substitute IDs from the current pattern.

```json
{
  "left": [{"piece_id": 11, "path_id": 21}, {"piece_id": 12, "path_id": 22}],
  "right": [{"piece_id": 13, "from_node_id": 30, "to_node_id": 34}],
  "tolerance": 0.1
}
```

A segment with only `piece_id` measures the closed sewing line. For spans,
use distinct included point nodes in contour order, wrapping at the end.
Pieces with built-in allowances require explicit internal sewing lines.
Results use the app's sampled curves. Positive `delta` means the left side is
longer. Check any intended ease separately. `validate_pattern` also runs the
isolated parser on a private copy and checks for finite, nonzero contour
areas and stale measurements. These checks cannot establish fit.

`batch_edit` takes 1–64 ordered changes in Draft mode and checks the final
XML before publishing it as one undoable change. Allowed tools are
`set_variable`, `delete_variable`, `update_object`, `delete_object`,
`create_tool` and `set_seam_allowance`. Each uses its usual schema without
a nested token. Saving, exporting and nested batches are excluded. Example
arguments for a trial run follow. Replace the token and IDs with live values.

```json
{
  "state_token": "<latest state_token>",
  "label": "Adjust both sleeve allowances",
  "dry_run": true,
  "operations": [
    {"tool": "set_variable", "arguments": {"name": "#sleeveSA", "formula": "1"}},
    {"tool": "set_seam_allowance", "arguments": {"id": 11, "width": "#sleeveSA"}},
    {"tool": "set_seam_allowance", "arguments": {"id": 12, "width": "#sleeveSA"}}
  ]
}
```

Remove `dry_run` to commit after reviewing the trial. A stale token or any
invalid operation leaves the current document and undo history unchanged.

### Blender reference panels

Save the structured content of `get_pattern_snapshot` with `include_geometry`
enabled as a local JSON file. It can contain private pattern and path data.
Use a new output file and an empty background Blender process.

```sh
blender --background --factory-startup --disable-autoexec --python-exit-code 1 \
  --python scripts/mcp/snapshot_to_blender.py -- snapshot.json panels.blend
```

The importer converts cm, mm and inches to metres, reverses the drawing Y axis,
checks panel areas after tessellation and groups panels by draft block.
Allowance and internal curves follow the panel when it moves. The scene
provides flat reference geometry. Cloth simulation still requires meshing,
sewing constraints, material settings and a fitting form.

## Advanced model features

The dedicated geometry and piece tools cover common drafting. `create_tool` accepts a
complete XML element for a calculation/modeling/pieces/groups/images section.
`update_object` edits attributes by ID. `get_pattern_schema` serves the app's
current XSD, and `get_object` includes source XML. Use these for other supported
construction tools, pieces and their nodes, internal paths, seam allowances,
labels, groups or images.

Mirror by line/axis, move (with optional rotation), rotation and true darts are
available through `create_tool` and `update_object`. Generated objects have their
own IDs; `get_object` returns the owning XML tool in `element_id`. Use that ID to
edit the operation rather than one of its generated outputs. See the skill's
advanced reference for the XML types and required output IDs.

`apply_pattern_xml` handles coordinated/nested edits and all persistent pattern
metadata as a single undoable transaction. Read the full current XML, modify it,
and submit it with its state token and a meaningful `label`. Follow dependency
order and assign globally unique IDs. DTD/entity declarations are rejected.
Documents are limited to 4 MiB for transactional edits/opening.

Validation loads a temporary copy in an isolated Seamly2D process, using temporary
settings and logs and absolute measurement references. It checks the format,
references and formulas before replacing the live snapshot. Invalid custom
variable and non-finite construction formulas are errors in this validator;
normal interactive formula-editing behavior is unchanged. Opening old files
uses the normal converter on the temporary copy and does not rewrite the source.
Files that the app itself cannot parse/convert are rejected.

The skill's [advanced reference](../../plugins/seamly2d/skills/seamly2d-pattern/references/advanced.md)
explains the advanced XML workflow.

## Measurement files and gradation

`get_measurements_file` reads individual `.smis` and multisize `.smms` files with
the native SeamlyMe format/converters and returns calculated entries plus a
`file_token`. Old formats are converted on private copies. Reading, attaching and
validating a pattern do not normalize or rewrite the source measurement file.

`write_measurements_file` creates files or updates/removes named entries.
Individual entries use `formula`; multisize entries use `base`, `size_increase`
and `height_increase`. Names use native standard identifiers or an `@` prefix
for custom measurements. A new file requires `type` and `unit`; multisize files
also require `base_size` and `base_height` in file units. Existing files require
both `overwrite=true` and their latest `file_token`. Files locked by SeamlyMe
must be closed there first. Read-only tables and invalid/non-finite formulas are
rejected. An edit to the currently attached file is validated against the pattern
before publication and reloads its geometry after the atomic write.

Measurement-file writes persist immediately and are **not** pattern undo commands.
`attach_measurements`, `detach_measurements` and `set_gradation` are undoable
pattern edits. Attach takes the path and latest file token; detaching refuses to
break formulas. `get_measurements_status` reports the attached table, enabled
sizes/heights and current selection. `set_gradation` selects and persists a size
and height in **centimetres**, independently of the pattern/file units; file-entry
values and optional `get_measurements_file` evaluation dimensions use file units.
Layout exports default to the active selection unless `gsize`/`gheight` are supplied.
The saved selection is also restored by normal app startup in cm/mm patterns.
External table edits set `needs_sync`; read and attach the table again to refresh
the calculation before drawing. MCP file writes reload it directly.

## Pieces and seam allowances

`create_piece` takes an ordered `nodes` array of `{ "object_id": ... }` references
to calculation points or curves in the active draft block, with optional
`reverse`/`excluded` flags. It creates modeling nodes and IDs automatically.
`update_piece` replaces the contour or changes name/layout/flipping/lock flags.
`delete_piece` removes the piece and unshared modeling nodes while retaining
construction geometry. These changes are validated and undoable.

`get_piece` returns source attributes, contour nodes with both source object IDs
and modeling `node_id`s, and calculated outlines/areas in document units (areas
in squared document units). `set_seam_allowance` sets `enabled`, `built_in` and
`width`, plus optional per-node `before`/`after` formulas keyed by those `node_id`s.
Formulas can use `CurrentSeamAllowance` for the current global width. Inspect the
resulting outline before exporting pieces.

## Export and layout

`export_pattern` renders the current scene to SVG, PDF or PNG. `export_layout`
runs the existing layout/export engine on a temporary snapshot, with optional
`pieces_only`. It supports the format IDs returned by `get_export_formats`,
including DXF variants and tiled PDF where available. Inspect `list_pieces` first.

Supply an empty absolute `output_directory`, a plain `basename`, and a numeric
`format`. The `options` object accepts the value/flag option names returned by
`get_export_formats`; values are strings and flags use `"true"`/`"false"`.
For example, `pagew`, `pageh`, `pageunits` configure custom paper; `pageformat`
selects a standard template. Custom page units supply zero margins unless those
margin options are explicitly provided. The app's normal consistency checks still apply.
Worker files are staged privately and published only after successful generation.
The live pattern and its saved file are unchanged by export. Physical printer
jobs and application preference dialogs are not exposed as MCP tools.

## Protocol and skills

The native server supports modern MCP **`2026-07-28`** with `server/discover`,
per-request version/capability metadata, complete results and catalog cache fields.
It also accepts legacy initialization for `2024-11-05`, `2025-03-26`, `2025-06-18`
and `2025-11-25`. Modern requests do not inherit capabilities from previous calls.
Unsupported versions return the supported-version list.

The `io.modelcontextprotocol/skills` extension provides workflow discovery and
verified skill resources. Clients without that extension can use the skill
packaged in the plugin. The tools return structured results directly to Codex.

References: [versioning](https://modelcontextprotocol.io/specification/2026-07-28/basic/versioning),
[discovery](https://modelcontextprotocol.io/specification/2026-07-28/server/discover),
[Skills](https://modelcontextprotocol.io/extensions/skills/overview).

## C++ style

The MCP companion, bridge, helpers and tests use four-space indentation, a
120-character line limit and braces on separate lines. Expand control-flow
blocks, including every `for` and `while` body. Variables, parameters, constants
and data members use `snake_case`; existing public method and protocol names
retain their spelling. Document methods in Doxygen comments on their declarations,
and file-local helpers on their definitions.

[clang-format.yaml](clang-format.yaml) defines the formatting rules, and
[clang-tidy.yaml](clang-tidy.yaml) checks identifier naming and required braces.
For example, from the repository root:

```sh
clang-format --style=file:scripts/mcp/clang-format.yaml --dry-run --Werror \
  src/app/mcp_local.h src/app/seamly2d_mcp/*.cpp src/app/seamly2d_mcp/*.h \
  src/app/seamly2d/core/mcp_*.cpp src/app/seamly2d/core/mcp_*.h \
  src/test/McpTest/tst_mcp.cpp
```

Run clang-tidy with `--config-file=scripts/mcp/clang-tidy.yaml` and a compilation
database matching the app's Qt installation and compiler configuration.

## Verification

The native Qt Test suite is included in normal test builds. Configure it with
the same qmake architecture/configuration options as the app, then run:

```sh
SEAMLY_MCP_TEST_SERVER="$PWD/build/src/app/seamly2d/bin/Seamly2D.app/Contents/MacOS/seamly2d-mcp" \
SEAMLY_MCP_TEST_APP="$PWD/build/src/app/seamly2d/bin/Seamly2D.app/Contents/MacOS/Seamly2D" \
  ./build/src/test/McpTest/bin/McpTest
```

Without `SEAMLY_MCP_TEST_APP`, the GUI integration cases are skipped. Without
`SEAMLY_MCP_TEST_SERVER`, the tests use the standalone development companion.
Tests need permission to bind a local socket. They use temporary documents,
settings and private sockets, and terminate only their own processes. On macOS,
the test's matching Qt installation supplies the offscreen GUI plugin only to
that GUI process; the companion retains its normal deployed framework paths.

Tests cover legacy/modern protocol isolation, schema validation, resource and
skill integrity, framing, geometry, variable errors, stale state, transactional
edits, mixed native/snapshot undo/redo, block changes, file operations and export.
Five additional integration cases verify mirror by line and axis, move/rotation
and true darts against known coordinates, including edits, invalid references,
generated-object reads, subsequent tool IDs, undo/redo and save/reopen. The Linux
CI supplies the app/companion paths so these cases run instead of being skipped.
The Windows x64 CI also builds and runs the MCP suite against the deployed
companion and GUI, exercising named pipes, endpoint exclusivity, crash recovery
and binary stdio. ARM64 is cross-built
and packaged but is not executed on the x64 runner. On Windows the equivalent
manual test command is:

```powershell
$env:SEAMLY_MCP_TEST_APP = (Resolve-Path 'src/app/seamly2d/bin/seamly2d.exe').Path
$env:SEAMLY_MCP_TEST_SERVER = (Resolve-Path 'src/app/seamly2d/bin/seamly2d-mcp.exe').Path
$env:QT_QPA_PLATFORM_PLUGIN_PATH = "$(qmake -query QT_INSTALL_PLUGINS)/platforms"
& './src/test/McpTest/bin/McpTest.exe'
```

Additional integration cases cover individual measurements in cm/mm/inches,
multisize tables in cm/mm, gradation with cm/mm patterns, protected file writes,
active-file recalculation and save/reopen. Piece cases cover point/curve contours,
modeling-node allocation/cleanup, global and per-node seam allowances, undo/redo,
geometry/area checks and SVG piece export in cm/mm.
