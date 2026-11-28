# quirewise-page

`Quirewise::Page` is the generic page-container provider: DjVu, UVZ, CAJ and
CEB. Every format produces **Fixed** pages (image blocks, and text/layout pages
for embedded PDFs); the core layout projection can turn them into Flow for text
targets. Read-only, T2/B.

PDG/PDZ live in the separate private [`quirewise-pdg`](../quirewise-pdg/README.md)
package. Page exposes only the HTML/format-neutral helpers that PDG uses to
build Fixed pages; it contains no PDG/PDZ parser.

## Formats

| Format | ID | Extensions | How it is read | Pages |
|---|---|---|---|---|
| DjVu | `djvu` | `.djvu`, `.djv` | absorbed DjVu page renderer, re-encoded as PNG per page | multi-page, `--pages` |
| UVZ | `uvz` | `.uvz` | absorbed UVZ container, page bytes extracted; pixel size decoded when possible | multi-page, `--pages` |
| CAJ | `caj` | `.caj` | container → embedded classic PDF (or KDH-decrypted PDF) → nested PDF read with R3 → Fixed pages | multi-page, `--pages` |
| CEB | `ceb` | `.ceb` | Founder CEB container → PDF → nested PDF read with R3 → Fixed pages | multi-page, `--pages` |
| Comic | `cbz`/`cbr`/`cb7`/`cbt` | archive | comic reader in `src/comic_provider.c` | multi-page |

## Build dependencies

`Quirewise::Page` links `Quirewise::Core`, `Quirewise::Base` (public),
`Quirewise::Archive` (private) and `Quirewise::Image` (public). No `.tmp` or
`legacy/v0.3` tree is required.

## Fixtures

`tests/fixtures/` contains synthetic, CC0-1.0 fixtures:

- `bitonal.djvu`;
- `sample.uvz`.

CAJ/CEB real-sample checks live outside the committed corpus (`.tmp/audit/`),
because the samples are third-party documents.

## Register

```c
#include "quirewise/page/page.h"

QwError error;
quirewise_page_register(&error);
```
