---
generator: doxide
---


# BronzeCoreUndoLog

**`struct BronzeCoreUndoLog`**

Caller-owned LIFO undo log.

Start with used = 0 and reset used after external state changes.
A forward entry occupies 6 + 2 * changed cells bytes;
a backspace entry occupies sizeof(BronzeCore) + 1 bytes.


## Variables

| Name | Description |
| ---- | ----------- |
| [bytes](#bytes) | Caller-owned storage. |
| [used](#used) | Bytes currently used. |
| [capacity](#capacity) | Capacity of bytes. |

## Variable Details

### bytes<a name="bytes"></a>

> **`BronzeCoreU8* bytes`**
>
> Caller-owned storage.
>

### capacity<a name="capacity"></a>

> **`size_t capacity`**
>
> Capacity of bytes.
>

### used<a name="used"></a>

> **`size_t used`**
>
> Bytes currently used.
>
