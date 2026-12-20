---
generator: doxide
---


# BronzeCoreLexicalEdit

**`struct BronzeCoreLexicalEdit`**

A single edit plan. ASCII delimiters finalize on a normal boundary.
Do not replay a key when consumed is nonzero.
Apply delta before clearing state on a boundary. The caller must own
exactly the suffix shown by bronzecore_render(s, cfg, ..., nfd).
