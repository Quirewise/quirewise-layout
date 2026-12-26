# Quirewise Layout

Version 0.1.0 / ABI 1 · Apache-2.0 · pure C11 + libm · no external packages, allocation, I/O or global state.

Quirewise Layout places glyphs and composes measured text into a uniform
grid. The caller provides advances, widths and line heights. The library
writes positions and source ranges to caller-owned buffers.

- Resolve vertical metrics with explicit defaults, apply text transforms
  and position individual glyphs or horizontal and vertical runs.
- Wrap words and measure line boxes with explicit spaces, hard breaks and
  continuation markers. Slice lines into pages with fixed leading.
- Use qwl_flow_paragraphs for multi-column flow, indentation, alignment,
  collapsing paragraph spacing, keep constraints and widow/orphan limits.
  Impossible constraints fall back to greedy fill in a fresh column.

The caller handles parsing, font selection, shaping and painting. See
[the API reference](docs/API.md) for the data contract.

```sh
cmake -S . -B build-layout \
  -DQUIREWISE_LAYOUT_WARNINGS_AS_ERRORS=ON
cmake --build build-layout && ctest --test-dir build-layout --output-on-failure
```

## Attribution

Quirewise Layout is licensed under [Apache-2.0](LICENSE). Earlier Quirewise code retains the following notice.

```text
MIT License

Copyright (c) 2026 Quirewise contributors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```
