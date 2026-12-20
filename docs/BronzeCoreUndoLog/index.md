---
generator: doxide
---


# BronzeCoreUndoLog

**`struct BronzeCoreUndoLog`**

Caller-owned LIFO undo log.

Used for one uninterrupted stream of bronzecore_key_log() and
bronzecore_rollback_log(). The caller supplies storage, starts with
used = 0, and clears it on external changes. A forward entry needs
6 + 2 * changed cells bytes; a backspace entry needs
sizeof(BronzeCore) + 1 bytes.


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

