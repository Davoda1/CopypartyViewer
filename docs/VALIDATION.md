# Copyparty Viewer 3.0.0 validation

## Release build

The Linux amd64 executable was built with GCC 10.2.1 against a Debian 11 compatibility sysroot. The Windows x64 executable was cross-compiled with MinGW GCC 14 using POSIX threads. Both builds used the project's pinned dependency sources. The public defaults are the Copyparty demo root and blank login fields.

## Local checks

| Area | Verification |
| --- | --- |
| Repository | All 46 offline Python tests passed, including damaged archive, missing notice and release validation cases. |
| Core | 301 checks passed. The local authenticated HTTP fixture increased this to 337, including direct item counts, access errors, redirects and cancellation. |
| Sorting | 103 checks cover counters, versions, prereleases, unrelated patterns, padding, 513-digit values, direction, row identity and Size/Modified compatibility. These are included in the core totals. |
| Previews | Image and text previews passed 101 checks, document rendering 504, RTF 65, CSV 66 and text encoding 164. |
| Native GUI | The Retro interaction suite passed 33 checks. The independent layout harness passed 790 checks. The Source harness exercised a 25 MiB plus one byte line, selection, scrolling, UTF-8 and composed characters. |
| Windows package | The GUI executable has x64 PE headers, application icons, a manifest and 3.0.0.0 version resources. The package checks inspect DLL imports and the executable at the ZIP root. |

### Upgrading from 2.1.0

A released 2.1.0 Linux executable saved a test account and window settings against a local HTTP server. The 3.0.0 viewer loaded the same profile, authenticated with the stored account and restored the previous server, path, theme, view, sizes and geometry. Counts started Off. Enabling them in Settings, closing and reopening the application retained the new preference. Credential checks verified the authenticated requests because normal saves randomize the encoded credential bytes.

### Directory views

Modern was exercised under Xvfb with native input events. Tests toggled Name, Size and Modified in both directions, filtered the list, opened a matching result and returned through history. Selecting the Items cell and reversing the Name sort during count requests preserved the selected path. Enter opened that folder.

Two files and two folders produced four items. A folder with three files showed three, an empty folder showed zero and a denied listing showed an unavailable marker. The fixture recorded requests to direct children and verified that the viewer stopped requesting counts when disabled. Retro was also checked with directory sizes hidden and item counts enabled. A separate 10,000-folder exercise covered deep scrolling, cancellation and the two-request limit.

### Linux display backends

The compatibility build includes FLTK's native Wayland and X11 backends. Wayland checks ran under a headless Weston compositor with X11 display access removed. Protocol events confirmed the application ID, configured surfaces and native window commits. Tests covered automatic selection, the forced Wayland backend, Settings, Save As cancellation, close handling and preservation of previous X11 coordinates. X11 checks covered sorting, keyboard navigation, both appearance modes, preview layout and long Source lines.

### Windows build and font coverage

A clean Ninja build compiled the seven pinned Windows dependencies with MinGW, followed by the application and test executables. Repeating the dependency command found no work to do. The portable executable reported 3.0.0 under Wine 10. The core, Retro, preview, document, RTF, CSV and text encoding suites passed 1,232 checks in total. The Retro suite also passed with two different substitute fonts measuring 13 and 23 pixels per capital M. The click test measures the folder prefix and spaces with the active font to distinguish the item count from the linked name.

## Hosted checks and release verification

The [CI workflow](https://github.com/Davoda1/CopypartyViewer/actions/workflows/ci.yml) records native Windows and Ubuntu builds, the eight registered test suites, package verification and Linux CodeQL results for each candidate. The two optional preview harnesses run separately from CTest. The hosted Windows runner also exercises the authenticated HTTP fixture on native Windows.

The [publication workflow](https://github.com/Davoda1/CopypartyViewer/actions/workflows/publish.yml) checks the selected master commit, release tag, completed CI run, CodeQL analysis and all three binary assets. It verifies the hashes, packaged documentation, notices, executable imports and matching Linux binaries twice before publishing. See the [release](https://github.com/Davoda1/CopypartyViewer/releases/tag/v3.0.0) for the published packages.
