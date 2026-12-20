---
generator: doxide
---


# BronzeCoreHistory

**`struct BronzeCoreHistory`**

Caller-owned optional undo stack.

Storage is supplied by the caller; the engine never allocates heap or
keeps hidden persistent memory.


## Variables

| Name | Description |
| ---- | ----------- |
| [items](#items) | Caller-owned state storage. |
| [count](#count) | Number of stored states. |
| [capacity](#capacity) | Capacity of items. |

## Variable Details

### capacity<a name="capacity"></a>

> **`size_t capacity`**
> 
> Capacity of items.
> 

### count<a name="count"></a>

> **`size_t count`**
> 
> Number of stored states.
> 

### items<a name="items"></a>

> **`BronzeCore* items`**
> 
> Caller-owned state storage.
> 

