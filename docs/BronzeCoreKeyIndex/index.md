---
generator: doxide
---


# BronzeCoreKeyIndex

**`struct BronzeCoreKeyIndex`**

Optional shared ASCII index over an immutable keymap.

Rules must be sorted, immutable and live as long as the index. Maps with
more than 255 rules must use the unindexed API.


## Variables

| Name | Description |
| ---- | ----------- |
| [rules](#rules) | Rules borrowed from the keymap. |
| [start](#start) | Start offset per ASCII trigger. |

## Variable Details

### rules<a name="rules"></a>

> **`const BronzeCoreRule* rules`**
> 
> Rules borrowed from the keymap.
> 

### start<a name="start"></a>

> **`uint8_t start[129]`**
> 
> Start offset per ASCII trigger.
> 

