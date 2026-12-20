---
generator: doxide
---


# BronzeCore

**`struct BronzeCore`**

Composition state for one input stream.

Zero-initialize before use. The fields are engine-owned: copy the whole
object to snapshot it, and zero it to reset composition. Do not access
one state concurrently from multiple threads.


